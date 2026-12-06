"""Controller prompt glyphs (toolchain/glyphs) from Kenney's Input Prompts pack (CC0); needs ImageMagick 7.

usage: python -I toolchain/tools/make_glyphs.py <pack folder holding "Nintendo Switch", "PlayStation Series" and "Steam Deck">
"""
import os, shutil, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'toolchain', 'glyphs')

# The game's button names (the Xbox file suffixes): Kenney file per family; restyled, or the art as is.
FAMILIES = {
    'nintendo': ('Nintendo Switch', True, {
        'a': 'switch_button_a', 'b': 'switch_button_b', 'x': 'switch_button_x', 'y': 'switch_button_y',
        'lb': 'switch_button_l', 'rb': 'switch_button_r', 'lt': 'switch_button_zl', 'rt': 'switch_button_zr',
        'ls': 'switch_stick_l_press', 'rs': 'switch_stick_r_press', 'back': 'switch_button_minus',
        'forward': 'switch_button_plus'}),
    'playstation': ('PlayStation Series', True, {
        'a': 'playstation_button_color_cross', 'b': 'playstation_button_color_circle',
        'x': 'playstation_button_color_square', 'y': 'playstation_button_color_triangle',
        'lb': 'playstation_trigger_l1', 'rb': 'playstation_trigger_r1', 'lt': 'playstation_trigger_l2',
        'rt': 'playstation_trigger_r2', 'ls': 'playstation_button_l3', 'rs': 'playstation_button_r3',
        'back': 'playstation5_button_create', 'forward': 'playstation5_button_options'}),
    'steamdeck': ('Steam Deck', True, {
        'a': 'steamdeck_button_a', 'b': 'steamdeck_button_b', 'x': 'steamdeck_button_x', 'y': 'steamdeck_button_y',
        'lb': 'steamdeck_button_l1', 'rb': 'steamdeck_button_r1', 'lt': 'steamdeck_button_l2',
        'rt': 'steamdeck_button_r2', 'ls': 'steamdeck_stick_l_press', 'rs': 'steamdeck_stick_r_press',
        'back': 'steamdeck_button_view', 'forward': 'steamdeck_button_options'}),
}
# all_xbox_buttons.dds cells, left to right (button_long.xml's _cropx_ and the HUD read them by index).
STRIP = ['x', 'y', 'a', 'b', 'rt', 'lt', 'lb', 'rb', 'ls', 'rs', 'back', 'forward']

RIM = '#24170b'
PLATE = 'gradient:#f1e5c2-#a9894d'


def magick(*args):
    subprocess.run(['magick'] + [str(a) for a in args], check=True)


def style(src, dst, tmp):
    """Kenney glyph -> styled PNG, the art centred at 40/64 of the cell like the retail strip."""
    a, s, l, p, o = (os.path.join(tmp, n + '.png') for n in 'aslpo')
    magick(src, '-alpha', 'extract', '-threshold', '50%', a)
    # solid silhouette: everything the outside flood does not reach
    magick(a, '-fill', 'gray50', '-draw', 'color 0,0 floodfill', '-fill', 'white', '+opaque', 'gray50',
           '-fill', 'black', '-opaque', 'gray50', s)
    magick(s, '(', a, '-negate', ')', '-compose', 'multiply', '-composite', l)   # the symbol is cut out of the shape
    magick(s, '(', l, '-negate', ')', '-compose', 'multiply', '-composite', p)
    magick(s, '-morphology', 'dilate', 'disk:4', o)
    w, h = size_of(src)
    magick('(', '-size', f'{w}x{h}', f'xc:{RIM}', o, '-alpha', 'off', '-compose', 'copy_opacity', '-composite', ')',
           '(', '-size', f'{w}x{h}', PLATE, p, '-alpha', 'off', '-compose', 'copy_opacity', '-composite', ')',
           '-compose', 'over', '-composite', '-trim', '+repage', dst)
    tw, th = size_of(dst)
    side = int(max(tw, th) * 64 / 40)
    magick(dst, '-background', 'none', '-gravity', 'center', '-extent', f'{side}x{side}', dst)


def size_of(path):
    out = subprocess.run(['magick', 'identify', '-format', '%w %h', path], check=True, capture_output=True, text=True)
    return tuple(int(v) for v in out.stdout.split())


def plain(src, dst):
    """The art as is: trimmed, about 40 px in a 64 px cell like the retail strip."""
    magick(src, '-trim', '+repage', '-resize', '40x40', '-background', 'none', '-gravity', 'center',
           '-extent', '64x64', dst)


def dds(src, dst, size):
    magick(src, '-resize', f'{size}x{size}', '-define', 'dds:compression=dxt5', '-define', 'dds:mipmaps=0', dst)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    pack = sys.argv[1]
    tmp = tempfile.mkdtemp()
    try:
        for family, (folder, restyle, names) in FAMILIES.items():
            out = os.path.join(OUT, family)
            os.makedirs(out, exist_ok=True)
            styled = {}
            for button, name in names.items():
                src = os.path.join(pack, folder, name + '.png')
                if not os.path.isfile(src):
                    sys.exit(f'missing {src}')
                styled[button] = os.path.join(tmp, f'{family}_{button}.png')
                if restyle:
                    style(src, styled[button], tmp)
                else:
                    plain(src, styled[button])
                dds(styled[button], os.path.join(out, f'icon_xbox_{button}.dds'), 32)
                dds(styled[button], os.path.join(out, f'icon_xbox_{button}_large.dds'), 64)
            cells = []
            for i, b in enumerate(STRIP):
                cells += ['(', styled[b], '-resize', '64x64', ')', '-geometry', f'+{i * 64}+0', '-composite']
            magick('-size', '1024x64', 'xc:none', *cells, '-define', 'dds:compression=dxt5',
                   '-define', 'dds:mipmaps=0', os.path.join(out, 'all_xbox_buttons.dds'))
            print(family, len(names), 'glyphs')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
