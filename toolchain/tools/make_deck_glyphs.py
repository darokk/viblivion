"""Steam Deck prompt glyphs (toolchain/glyphs/steamdeck) from a dark Steam Deck glyph set: dark grey shapes with
white symbols, which read on the menus' parchment, plus a thin warm rim that keeps them apart from a dark scene.
Needs Pillow 11.2 or later (DXT5 encoding).

usage: python -I toolchain/tools/make_deck_glyphs.py <folder of the dark set's 256 px PNGs>
  (the Fable 2 Deck build's assets/deck_prompts/dark: shared_button_a.png, sd_l1.png, shared_lstick.png, ...)

Writes the game's names: icon_xbox_<button>.dds (32 px) and _large (64 px), the all_xbox_buttons.dds strip
(1024 x 64, twelve 64 px cells), and hud_xbox_<button>.dds (64 px, the art in the 42 x 35 corner the HUD and the
container menu show). Also writes the hud_xbox files for the other families from their 64 px icons, since the game
looks for every family's hud_xbox art once it is replaced. Each button keeps the retail Xbox art's size (BOX).
"""
import os, sys
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'toolchain', 'glyphs')

SOURCES = {'a': 'shared_button_a', 'b': 'shared_button_b', 'x': 'shared_button_x', 'y': 'shared_button_y',
           'lb': 'sd_l1', 'rb': 'sd_r1', 'lt': 'sd_l2', 'rt': 'sd_r2', 'ls': 'shared_lstick', 'rs': 'shared_rstick',
           'back': 'sd_button_view', 'forward': 'sd_button_menu'}
# all_xbox_buttons.dds cells, left to right (button_long.xml's _cropx_ and the HUD read them by index).
STRIP = ['x', 'y', 'a', 'b', 'rt', 'lt', 'lb', 'rb', 'ls', 'rs', 'back', 'forward']
# hud_xbox_<name> -> button; the HUD frames and the container's tab switch show lt and rt.
HUD = {'l': 'ls', 'r': 'rs', 'lb': 'lb', 'rb': 'rb', 'lt': 'lt', 'rt': 'rt'}
HUD_BOX = (42, 35)
# The box each button's art fits in a 64 px cell (atlas and _large icons): the retail Xbox art's sizes, the face buttons
# at 42 so stacked hints (44 px apart, xbox_floating_hint.xml) keep a gap, nothing taller than a hint row.
BOX = {'a': (42, 42), 'b': (42, 42), 'x': (42, 42), 'y': (42, 42), 'lt': (46, 44), 'rt': (46, 44),
       'lb': (54, 40), 'rb': (54, 40), 'ls': (58, 44), 'rs': (58, 44), 'back': (42, 34), 'forward': (42, 34)}
# The 32 px icons (button prefabs that show one glyph at a time): a little fuller, as the retail ones are.
SMALL_BOX = {'a': (28, 28), 'b': (28, 28), 'x': (28, 28), 'y': (28, 28), 'lt': (27, 30), 'rt': (27, 30),
             'lb': (31, 24), 'rb': (31, 24), 'ls': (31, 26), 'rs': (31, 26), 'back': (25, 21), 'forward': (25, 21)}
RIM_COLOUR = (236, 226, 200)
RIM_ALPHA = 200
RIM_WIDTH = 7   # px at the 256 px source size: about one pixel in a 32 px icon


def load(folder, button):
    im = Image.open(os.path.join(folder, SOURCES[button] + '.png')).convert('RGBA')
    pad = RIM_WIDTH * 2
    canvas = Image.new('RGBA', (im.width + 2 * pad, im.height + 2 * pad), (0, 0, 0, 0))
    canvas.alpha_composite(im, (pad, pad))
    # rim: the shape's alpha grown outwards, under the shape
    grown = canvas.getchannel('A').filter(ImageFilter.MaxFilter(RIM_WIDTH * 2 + 1)).filter(ImageFilter.GaussianBlur(1.2))
    rim = Image.new('RGBA', canvas.size, RIM_COLOUR + (0,))
    rim.putalpha(grown.point(lambda v: v * RIM_ALPHA // 255))
    rim.alpha_composite(canvas)
    return rim.crop(rim.getbbox())


def fit(art, box_w, box_h):
    """The art scaled to fit box_w x box_h (aspect kept), sharpened a touch when small."""
    scale = min(box_w / art.width, box_h / art.height)
    w, h = max(1, round(art.width * scale)), max(1, round(art.height * scale))
    out = art.resize((w, h), Image.LANCZOS)
    if max(box_w, box_h) <= 40:
        out = out.filter(ImageFilter.UnsharpMask(radius=0.8, percent=60, threshold=0))
    return out


def cell(art, size, box):
    img = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    g = fit(art, box[0], box[1])
    img.alpha_composite(g, ((size - g.width) // 2, (size - g.height) // 2))
    return img


def hud(art):
    img = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    w, h = HUD_BOX
    g = fit(art, w - 2, h - 2)
    img.alpha_composite(g, ((w - g.width) // 2, (h - g.height) // 2))
    return img


def save(img, path):
    img.save(path, pixel_format='DXT5')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = sys.argv[1]
    out = os.path.join(OUT, 'steamdeck')
    os.makedirs(out, exist_ok=True)
    arts = {b: load(folder, b) for b in SOURCES}
    for b, art in arts.items():
        save(cell(art, 32, SMALL_BOX[b]), os.path.join(out, f'icon_xbox_{b}.dds'))
        save(cell(art, 64, BOX[b]), os.path.join(out, f'icon_xbox_{b}_large.dds'))
    strip = Image.new('RGBA', (1024, 64), (0, 0, 0, 0))
    for i, b in enumerate(STRIP):
        strip.alpha_composite(cell(arts[b], 64, BOX[b]), (i * 64, 0))
    save(strip, os.path.join(out, 'all_xbox_buttons.dds'))
    for name, b in HUD.items():
        save(hud(arts[b]), os.path.join(out, f'hud_xbox_{name}.dds'))
    # the other families' hud_xbox art from their own 64 px icons
    for family in sorted(os.listdir(OUT)):
        fdir = os.path.join(OUT, family)
        if family == 'steamdeck' or not os.path.isdir(fdir):
            continue
        for name, b in HUD.items():
            src = os.path.join(fdir, f'icon_xbox_{b}_large.dds')
            if os.path.isfile(src):
                art = Image.open(src).convert('RGBA')
                save(hud(art.crop(art.getbbox())), os.path.join(fdir, f'hud_xbox_{name}.dds'))
    print('steamdeck:', len(arts), 'glyphs, strip and', len(HUD), 'HUD icons')


if __name__ == '__main__':
    main()
