"""Puts the demo's emoji into one sprite, spr_ti_emoji, and their list into scr_ti_emoji.gml: GameMaker's fonts end at letter 65535 and have
one colour. Pictures: Google's Noto Emoji v2.047 (Apache License 2.0), which it downloads. Needs Pillow.

    python tools/make_emoji.py <folder for the downloads>        then: python tools/gen_demo_yy.py
"""
import os, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMOJI = '😀😁😂😃😄😅😆😉😊😋😎😍😘🙂🤔😐😏😴😮😢😭😡😱👍👎👋👏🙏💪👀💔🔥🎉🎮🎲🏆🐱🐶🐧🍕🍎🚀🌙🌍💡🎵👨👩👧👦🤣🥰🤩😜🙄🤯🥳💯💀👻🤖🎁🌈🍀'
CELL, COLUMNS = 48, 8
G = os.path.join(ROOT, 'source', 'GMTextInput_gml')
FRAME, LAYER, KEY = 'd1a0c3d2-5b1e-4c7a-9a55-6d0c1e2f3a51', 'd2e1d4c3-6c2f-4d8b-8b66-7e1d2f3a4b61', 'd3d2e5f4-7d30-4e9c-9c77-8f2e3a4b5c71'


def get(c):
    path = os.path.join(sys.argv[1], f'emoji_u{ord(c):x}.png')
    if not os.path.exists(path):
        urllib.request.urlretrieve(f'https://raw.githubusercontent.com/googlefonts/noto-emoji/v2.047/png/72/emoji_u{ord(c):x}.png', path)
    return Image.open(path).convert('RGBA').resize((CELL - 2, CELL - 2), Image.LANCZOS)


assert len(set(EMOJI)) == len(EMOJI) == 64
sheet = Image.new('RGBA', (CELL * COLUMNS, CELL * COLUMNS), (0, 0, 0, 0))
with ThreadPoolExecutor(8) as pool:
    for i, im in enumerate(pool.map(get, EMOJI)):
        sheet.paste(im, (i % COLUMNS * CELL + 1, i // COLUMNS * CELL + 1))
folder = os.path.join(G, 'sprites', 'spr_ti_emoji')
os.makedirs(os.path.join(folder, 'layers', FRAME), exist_ok=True)
sheet.save(os.path.join(folder, FRAME + '.png'), optimize=True)
sheet.save(os.path.join(folder, 'layers', FRAME, LAYER + '.png'), optimize=True)
text = open(os.path.join(ROOT, 'tools', 'assets', 'sprite.yy.txt'), encoding='utf-8').read()
open(os.path.join(folder, 'spr_ti_emoji.yy'), 'w', encoding='utf-8', newline='\n').write(
    text.replace('@NAME', 'spr_ti_emoji').replace('@FRAME', FRAME).replace('@LAYER', LAYER).replace('@KEY', KEY).replace('@SIZE', str(CELL * COLUMNS)).replace('@LAST', str(CELL * COLUMNS - 1)))
os.makedirs(os.path.join(G, 'scripts', 'scr_ti_emoji'), exist_ok=True)
open(os.path.join(G, 'scripts', 'scr_ti_emoji', 'scr_ti_emoji.gml'), 'w', encoding='utf-8', newline='\n').write(f'''// Made by tools/make_emoji.py: the demo's emoji, in the order in which spr_ti_emoji shows them
function demo_emoji()
{{
    static _all = "{EMOJI}";
    return _all;
}}

/// Draws one of them
function demo_draw_emoji(_index, _x, _y, _size)
{{
    draw_sprite_part_ext(spr_ti_emoji, 0, (_index mod {COLUMNS}) * {CELL}, (_index div {COLUMNS}) * {CELL}, {CELL}, {CELL}, _x, _y, _size / {CELL}, _size / {CELL}, c_white, draw_get_alpha());
}}
''')
print('ok')
