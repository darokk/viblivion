"""Art for the pad's quick key wheel (QuickWheelMenu): toolchain/glyphs/ui/vib_wheel_*.dds, shipped with the glyphs.
In the game's own menu style: eight parchment slices on a dark leather ring with brass rims, a parchment hub, and per
slot a lit, popped-out slice with a gilt edge for the selection. Everything is drawn procedurally (no game art copied).
Needs Pillow 11.2 or later (DXT5) and numpy.

usage: python -I toolchain/tools/make_wheel_art.py

The geometry is in wheel units, 512 across; QuickWheelMenu.cpp uses the same numbers (kfRing, kfPop, kfSelCentre, ...).
  vib_wheel_bg.dds        1024 px, the whole wheel (512 units)
  vib_wheel_sel_<i>.dds   512 px, slot i selected (256 units centred SEL_CENTRE out along the slot's direction)
  vib_wheel_badge.dds     64 px, the item count's badge
  vib_wheel_vignette.dds  256 px, darkens the scene around the wheel
"""
import math, os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'toolchain', 'glyphs', 'ui')

SLOTS = 8
R_LEATHER = 245      # the leather ring under the slices, brass rimmed at its edge
R_BRASS_OUT = (238.5, 245.5)
R_HUB = 96           # the parchment hub, brass rimmed
R_HUB_BRASS = (96, 102.5)
R_IN, R_OUT = 111, 232   # the slices
GAP = 7              # between slices (a constant width, not an angle)
POP = 9              # the selected slice moves out by this much
SEL_IN, SEL_OUT, SEL_GAP = 108, 236, 4
SEL_CENTRE = 182     # the selection texture's centre, out from the wheel's
SEL_SPAN = 256       # and its size

PAPER_LIGHT = np.array([243, 231, 203], np.float32)
PAPER_MID = np.array([224, 201, 160], np.float32)
PAPER_STAIN = np.array([196, 160, 108], np.float32)
PAPER_BURN = np.array([132, 88, 48], np.float32)
INK = np.array([96, 50, 28], np.float32)          # the menus' text brown (117 59 33), a shade darker
LEATHER = np.array([62, 40, 25], np.float32)
LEATHER_DARK = np.array([30, 19, 12], np.float32)
BRASS_DARK = np.array([104, 74, 34], np.float32)
BRASS_LIGHT = np.array([232, 199, 120], np.float32)
GILT = np.array([246, 206, 112], np.float32)


def noise(n, cells, seed):
    """Smooth value noise, n x n, about `cells` features across, 0..1."""
    rng = np.random.default_rng(seed)
    g = rng.random((cells + 3, cells + 3)).astype(np.float32)
    im = Image.fromarray(g, 'F').resize((n * (cells + 3) // cells,) * 2, Image.BICUBIC)
    a = np.asarray(im)[:n, :n]
    return np.clip(a, 0, 1)


def fbm(n, seed, base=4, octaves=5):
    out = np.zeros((n, n), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        out += noise(n, base * 2 ** o, seed + o) * amp
        tot += amp
        amp *= 0.5
    return out / tot


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def grid(n, span, cx, cy):
    """Wheel-unit coordinates of an n x n texture covering `span` units centred on (cx, cy); y down."""
    px = span / n
    c = (np.arange(n, dtype=np.float32) + 0.5) * px - span / 2
    x, y = np.meshgrid(c + cx, c + cy)
    return x, y, px


def slice_sd(x, y, mid, r_in, r_out, gap, ox=0.0, oy=0.0):
    """Signed distance (units, + inside) to the annular slice centred on angle `mid` (clockwise from up), from origin
    (ox, oy)."""
    dx, dy = x - ox, y - oy
    r = np.hypot(dx, dy)
    ang = np.arctan2(dx, -dy)
    d = (ang - mid + math.pi) % (2 * math.pi) - math.pi
    half = math.pi / SLOTS
    side = r * np.sin(half - np.abs(d)) - gap / 2
    side = np.where(np.abs(d) > half + 0.3, -1e3, side)
    return np.minimum(np.minimum(r - r_in, r_out - r), side)


def paper(n, seed, sd, px, bright=1.0):
    """Parchment colour for distance-to-edge sd: mottled, stained, burnt towards the torn edge."""
    lo = fbm(n, seed, 3, 4)
    st = fbm(n, seed + 20, 6, 4)
    fib = noise(n, max(8, n // 6), seed + 40)
    col = PAPER_LIGHT + (PAPER_MID - PAPER_LIGHT) * smooth(0.35, 0.75, lo)[..., None]
    col = col + (PAPER_STAIN - col) * (smooth(0.55, 0.8, st) * 0.45)[..., None]
    burn = np.exp(-np.maximum(sd, 0) / 7.0) * 0.85 + np.exp(-np.maximum(sd, 0) / 22.0) * 0.25
    col = col + (PAPER_BURN - col) * np.clip(burn, 0, 1)[..., None]
    col = col + ((fib - 0.5) * 10)[..., None]
    return col * bright


def edge_noise(n, seed, amp):
    return (fbm(n, seed, 24, 3) - 0.5) * 2 * amp


def brass(x, y, ox, oy, r0, r1, alpha_out):
    """A brass ring between radii r0 and r1, lit from the top left."""
    r = np.hypot(x - ox, y - oy)
    ang = np.arctan2(x - ox, -(y - oy))
    w = r1 - r0
    t = np.clip((r - r0) / w, 0, 1)
    bevel = 1 - np.abs(t - 0.4) * 1.6                       # light along the ring's crown
    sheen = 0.5 + 0.5 * np.cos(ang + 0.8)                   # brighter towards the top left
    k = np.clip(0.25 + 0.45 * bevel + 0.35 * sheen, 0, 1)
    col = BRASS_DARK + (BRASS_LIGHT - BRASS_DARK) * k[..., None]
    a = smooth(r0 - 0.7, r0 + 0.7, r) * (1 - smooth(r1 - 0.7, r1 + 0.7, r))
    return col, a * alpha_out


def over(dst, col, a):
    """Composite colour col with alpha a (0..1) over dst (premultiplied-free RGBA float, alpha 0..1)."""
    da = dst[..., 3]
    oa = a + da * (1 - a)
    safe = np.where(oa > 1e-6, oa, 1)
    dst[..., :3] = (col * a[..., None] + dst[..., :3] * (da * (1 - a))[..., None]) / safe[..., None]
    dst[..., 3] = oa


def save(rgba, path, size=None):
    img = Image.fromarray(np.clip(np.dstack([rgba[..., :3], rgba[..., 3:] * 255]), 0, 255).astype(np.uint8), 'RGBA')
    if size and img.width != size:
        img = img.resize((size, size), Image.LANCZOS)
    img.save(path, pixel_format='DXT5')


def blur_alpha(a, radius):
    im = Image.fromarray((a * 255).astype(np.uint8), 'L')
    from PIL import ImageFilter
    return np.asarray(im.filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255


def background():
    n = 1024
    x, y, px = grid(n, 512, 0, 0)
    r = np.hypot(x, y)
    img = np.zeros((n, n, 4), np.float32)
    # shadow under the ring
    disc = (r < R_LEATHER).astype(np.float32)
    sh = blur_alpha(np.roll(disc, int(5 / px), axis=0), 7 / px)
    over(img, np.zeros((n, n, 3), np.float32), sh * 0.55)
    # leather
    grain = fbm(n, 7, 20, 4)
    crack = np.abs(fbm(n, 9, 10, 3) - 0.5)
    k = 0.75 + 0.45 * (grain - 0.5) - 0.35 * (1 - smooth(0.0, 0.035, crack))
    k = k * (0.85 + 0.25 * np.clip((y + 300) / 600, 0, 1)[::-1])  # a touch lighter at the top
    col = LEATHER_DARK + (LEATHER - LEATHER_DARK) * np.clip(k, 0, 1.4)[..., None]
    over(img, col, smooth(R_LEATHER + 0.7, R_LEATHER - 0.7, r))
    col, a = brass(x, y, 0, 0, *R_BRASS_OUT, 1.0)
    over(img, col, a)
    # slices: aged parchment, a hand-ruled ink line inside the edge
    rough = edge_noise(n, 30, 1.6)
    for i in range(SLOTS):
        sd = slice_sd(x, y, i * 2 * math.pi / SLOTS, R_IN, R_OUT, GAP) + rough
        inside = smooth(-0.6, 0.6, sd)
        if not inside.any():
            continue
        col = paper(n, 100 + i * 7, sd, px, bright=0.8)
        line = smooth(5.2, 5.9, sd) * (1 - smooth(6.4, 7.1, sd)) * 0.5
        col = col + (INK - col) * line[..., None]
        # inner shadow where it meets the leather
        over(img, col, inside)
    # hub
    hsd = R_HUB - r + rough * 0.6
    col = paper(n, 300, hsd, px, bright=0.96)
    line = smooth(7.0, 7.7, hsd) * (1 - smooth(8.2, 8.9, hsd)) * 0.55
    col = col + (INK - col) * line[..., None]
    over(img, col, smooth(-0.6, 0.6, hsd))
    col, a = brass(x, y, 0, 0, *R_HUB_BRASS, 1.0)
    over(img, col, a)
    save(img, os.path.join(OUT, 'vib_wheel_bg.dds'))


def selection(i):
    n = 512
    mid = i * 2 * math.pi / SLOTS
    ux, uy = math.sin(mid), -math.cos(mid)
    x, y, px = grid(n, SEL_SPAN, ux * SEL_CENTRE, uy * SEL_CENTRE)
    ox, oy = ux * POP, uy * POP
    img = np.zeros((n, n, 4), np.float32)
    rough = edge_noise(n, 500 + i, 1.4)
    sd = slice_sd(x, y, mid, SEL_IN, SEL_OUT, SEL_GAP, ox, oy) + rough
    # warm glow round it
    glow = np.exp(-np.maximum(-sd, 0) / 6.0) * (sd < 0.5)
    over(img, np.broadcast_to(GILT, (n, n, 3)).copy(), glow * 0.85)
    shadow = blur_alpha(smooth(-0.6, 0.6, sd), 4 / px)
    over(img, np.zeros((n, n, 3), np.float32), shadow * 0.35)
    col = paper(n, 600 + i * 3, np.maximum(sd - 4.5, 0) * 1.6, px, bright=1.06)
    # the gilt edge: a bevelled band 4.5 units wide
    t = np.clip(sd / 4.5, 0, 1)
    gilt = 1 - smooth(4.2, 5.0, sd)
    sheen = 0.55 + 0.45 * np.cos(np.arctan2(x - ox, -(y - oy)) + 0.8)
    gcol = BRASS_DARK + (GILT - BRASS_DARK) * np.clip(0.35 + 0.5 * (1 - np.abs(t - 0.45) * 2) + 0.3 * sheen, 0, 1)[..., None]
    col = col + (gcol - col) * gilt[..., None]
    line = smooth(8.2, 8.9, sd) * (1 - smooth(9.4, 10.1, sd)) * 0.45
    col = col + (INK - col) * line[..., None]
    over(img, col, smooth(-0.6, 0.6, sd))
    border = np.concatenate([img[0, :, 3], img[-1, :, 3], img[:, 0, 3], img[:, -1, 3]])
    assert border.max() < 0.02, f'slot {i}: the selection art runs off its texture ({border.max():.3f})'
    save(img, os.path.join(OUT, f'vib_wheel_sel_{i}.dds'))


def badge():
    n = 256
    x, y, px = grid(n, 64, 0, 0)
    r = np.hypot(x, y)
    img = np.zeros((n, n, 4), np.float32)
    over(img, np.zeros((n, n, 3), np.float32), blur_alpha((np.hypot(x, y - 2) < 28).astype(np.float32), 2 / px) * 0.5)
    k = 0.8 + 0.4 * (fbm(n, 77, 8, 3) - 0.5)
    over(img, LEATHER_DARK + (LEATHER - LEATHER_DARK) * k[..., None], smooth(27.5, 26.5, r))
    col, a = brass(x, y, 0, 0, 24.5, 28, 1.0)
    over(img, col, a)
    save(img, os.path.join(OUT, 'vib_wheel_badge.dds'), 64)


def vignette():
    n = 256
    x, y, px = grid(n, 2, 0, 0)
    r = np.hypot(x, y)
    a = 0.22 + 0.5 * smooth(0.25, 1.05, r)
    img = np.zeros((n, n, 4), np.float32)
    img[..., 3] = a
    save(img, os.path.join(OUT, 'vib_wheel_vignette.dds'))


def main():
    os.makedirs(OUT, exist_ok=True)
    for old in ('vib_wheel_slot.dds', 'vib_wheel_slot_sel.dds'):
        if os.path.isfile(os.path.join(OUT, old)):
            os.remove(os.path.join(OUT, old))
    background()
    for i in range(SLOTS):
        selection(i)
    badge()
    vignette()
    print('wheel art in', OUT)


if __name__ == '__main__':
    main()
