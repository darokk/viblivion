"""Art for the pad's quick key wheel (QuickWheelMenu): toolchain/glyphs/ui/vib_wheel_*.dds, shipped with the glyphs.
Translucent dark glass with thin light rings, drawn at 4x and scaled down. Needs Pillow 11.2 or later (DXT5).

usage: python -I toolchain/tools/make_wheel_art.py
"""
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'toolchain', 'glyphs', 'ui')
SS = 4
GLASS = (16, 18, 22)
LIGHT = (242, 234, 214)


def canvas(size):
    return Image.new('RGBA', (size * SS, size * SS), (0, 0, 0, 0))


def disc(img, cx, cy, r, fill=None, ring=None, width=0):
    d = ImageDraw.Draw(img)
    box = [(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS]
    d.ellipse(box, fill=fill, outline=ring, width=int(width * SS) if ring else 0)


def radial(size, r, inner, outer):
    """A disc whose colour goes from inner (centre) to outer (rim)."""
    img = canvas(size)
    steps = 48
    for i in range(steps, 0, -1):
        t = i / steps
        c = tuple(round(inner[k] + (outer[k] - inner[k]) * t) for k in range(4))
        disc(img, size / 2, size / 2, r * t, fill=c)
    return img


def finish(img, size, name):
    out = img.resize((size, size), Image.LANCZOS)
    out.save(os.path.join(OUT, name), pixel_format='DXT5')


def background():
    size, r = 512, 246
    shadow = canvas(size)
    disc(shadow, size / 2, size / 2, r + 4, fill=(0, 0, 0, 90))
    shadow = shadow.filter(ImageFilter.GaussianBlur(10 * SS))
    img = shadow
    img.alpha_composite(radial(size, r, GLASS + (165,), GLASS + (215,)))
    disc(img, size / 2, size / 2, r, ring=LIGHT + (110,), width=2)
    disc(img, size / 2, size / 2, r - 7, ring=LIGHT + (40,), width=1)
    # the hub the name and hints sit on
    disc(img, size / 2, size / 2, 104, fill=(8, 9, 11, 185), ring=LIGHT + (70,), width=1.5)
    finish(img, size, 'vib_wheel_bg.dds')


def slot():
    size = 128
    img = canvas(size)
    disc(img, 64, 64, 54, fill=(30, 33, 38, 215), ring=LIGHT + (75,), width=2)
    finish(img, size, 'vib_wheel_slot.dds')


def selected():
    size = 128
    glow = canvas(size)
    disc(glow, 64, 64, 56, ring=LIGHT + (200,), width=6)
    glow = glow.filter(ImageFilter.GaussianBlur(4 * SS))
    img = glow
    disc(img, 64, 64, 55, fill=LIGHT + (46,), ring=LIGHT + (245,), width=3.5)
    finish(img, size, 'vib_wheel_slot_sel.dds')


def main():
    os.makedirs(OUT, exist_ok=True)
    background()
    slot()
    selected()
    print('wheel art in', OUT)


if __name__ == '__main__':
    main()
