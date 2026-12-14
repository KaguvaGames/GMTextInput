"""Bakes the demo's font resource, fnt_ti_demo: Latin, Greek, Cyrillic, Hebrew, Arabic (also its joined forms), kana, the 2965 most
used kanji, the 3755 most used simplified characters, the 2350 most used Korean syllables and a few signs. From Google's Noto fonts
(SIL Open Font License, tools/assets/OFL.txt), which it downloads. A font resource, because an HTML5 game can't draw a font that
font_add made. Needs Pillow and fontTools.

    python tools/make_font.py <folder for the downloads>        then: python tools/gen_demo_yy.py
"""
import os, sys, urllib.request
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME, PIXELS, ASCENT, HEIGHT, SIDE = 'fnt_ti_demo', 18, 18, 24, 2040
G = 'https://raw.githubusercontent.com/google/fonts/main/ofl/'
SOURCES = [  # in this order: the first that has a letter draws it
    ('latin.ttf', G + 'notosans/NotoSans%5Bwdth,wght%5D.ttf'), ('hebrew.ttf', G + 'notosanshebrew/NotoSansHebrew%5Bwdth,wght%5D.ttf'),
    ('arabic.ttf', G + 'notosansarabic/NotoSansArabic%5Bwdth,wght%5D.ttf'),
    ('cjk.otf', 'https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/OTF/Japanese/NotoSansCJKjp-Regular.otf'),
    ('emoji.ttf', G + 'notoemoji/NotoEmoji%5Bwght%5D.ttf')]


def pairs(codec, rows):
    for a in rows:
        for b in range(0xa1, 0xff):
            try:
                yield ord(bytes([a, b]).decode(codec))
            except (UnicodeDecodeError, TypeError):
                pass


want = set(range(0x20, 0x7f)) | set(range(0xa0, 0x180)) | set(range(0x300, 0x370)) | set(range(0x370, 0x460)) | set(range(0x5d0, 0x5eb)) | set(range(0x591, 0x5c8))
want |= set(range(0x600, 0x6ff)) | set(range(0x1ea0, 0x1f00)) | set(range(0x2010, 0x2028)) | set(range(0x2030, 0x2040)) | {0x20ac, 0x2122, 0x2190, 0x2191, 0x2192, 0x2193, 0x25a1, 0x25cf, 0x2026}
want |= set(range(0xfe70, 0xfefd)) | set(range(0xff01, 0xff61)) | set(range(0x3000, 0x3100)) | set(range(0x3131, 0x3190))
want |= set(pairs('euc_jp', range(0xb0, 0xd0))) | set(pairs('gb2312', range(0xb0, 0xd8))) | set(pairs('euc_kr', range(0xb0, 0xc9)))
want |= {ord(c) for c in '☺❤⭐⚡☀☂☕✅❌❗❓'}

folder = sys.argv[1]
fonts = []
for name, url in SOURCES:
    path = os.path.join(folder, name)
    if not os.path.exists(path):
        urllib.request.urlretrieve(url, path)
    size = 15 if name == 'emoji.ttf' else 17 if name == 'cjk.otf' else PIXELS
    font = ImageFont.truetype(path, size)
    if name != 'cjk.otf':
        font.set_variation_by_axes([400 if a['name'] in (b'Weight', 'Weight') else a['default'] for a in font.get_variation_axes()])
    fonts.append((TTFont(path).getBestCmap(), font, name))

im = Image.new('L', (SIDE, SIDE), 0)
draw = ImageDraw.Draw(im)
x = y = 1
rows = []
for c in sorted(want):
    found = next((f for f in fonts if c in f[0] and not (f[2] == 'latin.ttf' and 0xfe70 <= c)), None)
    if not found:
        continue
    font, ch = found[1], chr(c)
    left, _t, right, _b = font.getbbox(ch, anchor='ls')
    w = max(1, right - left)
    if x + w + 2 > SIDE:
        x, y = 1, y + HEIGHT + 1
    assert y + HEIGHT < SIDE, 'too many letters for one page'
    cell = Image.new('L', (w, HEIGHT), 0)
    ImageDraw.Draw(cell).text((-left, ASCENT), ch, font=font, fill=255, anchor='ls')
    im.paste(cell, (x, y))
    # only as high as its ink: below it, a scaled picture would show the next row's accents. The line's height is the highest letter's
    ink = cell.getbbox()
    high = HEIGHT if c == 0x300 else min(HEIGHT, ink[3] + 1) if ink else 1
    rows.append('    "%d":{"character":%d,"h":%d,"offset":%d,"shift":%d,"w":%d,"x":%d,"y":%d,},' % (c, c, high, left, round(font.getlength(ch)), w, x, y))
    x += w + 2  # a game that scales its picture would show the neighbour's edge
im = im.crop((0, 0, SIDE, min(SIDE, y + HEIGHT + 2)))
out = Image.new('LA', im.size, (255, 0))
out.putalpha(im)
out = out.convert('RGBA')
folder = os.path.join(ROOT, 'source', 'GMTextInput_gml', 'fonts', NAME)
os.makedirs(folder, exist_ok=True)
out.save(os.path.join(folder, NAME + '.png'), optimize=True)
with open(os.path.join(folder, NAME + '.yy'), 'w', newline='\n', encoding='utf-8') as f:
    f.write('''{
  "$GMFont":"",
  "%%Name":"%(name)s",
  "AntiAlias":1,
  "applyKerning":0,
  "ascender":%(asc)d,
  "ascenderOffset":0,
  "bold":false,
  "canGenerateBitmap":false,
  "charset":0,
  "first":0,
  "fontName":"Noto Sans",
  "glyphOperations":0,
  "glyphs":{
%(rows)s
  },
  "hinting":0,
  "includeTTF":false,
  "interpreter":0,
  "italic":false,
  "kerningPairs":[],
  "last":0,
  "lineHeight":%(line)d,
  "maintainGms1Font":false,
  "name":"%(name)s",
  "parent":{
    "name":"Demo",
    "path":"folders/Demo.yy",
  },
  "pointRounding":0,
  "ranges":[
    {"lower":32,"upper":131071,},
  ],
  "regenerateBitmap":false,
  "resourceType":"GMFont",
  "resourceVersion":"2.0",
  "sampleText":"abcdef ABCDEF 0123456789",
  "sdfSpread":8,
  "size":%(points).1f,
  "styleName":"Regular",
  "textureGroupId":{
    "name":"Default",
    "path":"texturegroups/Default",
  },
  "TTFName":"",
  "usesSDF":false,
}''' % dict(name=NAME, asc=ASCENT, rows='\n'.join(rows), line=HEIGHT, points=PIXELS * 0.75))
print(len(rows), 'letters,', im.size, os.path.getsize(os.path.join(folder, NAME + '.png')) // 1024, 'KB')
