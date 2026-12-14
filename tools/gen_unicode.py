"""Writes src/core/ti_unicode_data.h from the Unicode character database, and third_party's name list.
    python tools/gen_unicode.py <folder with GraphemeBreakProperty.txt emoji-data.txt DerivedCoreProperties.txt EastAsianWidth.txt>
The files come from https://www.unicode.org/Public/16.0.0/ucd/ (Unicode License v3). Python's unicodedata gives the categories."""
import pathlib, re, sys, unicodedata

UCD = pathlib.Path(sys.argv[1])
SRC = pathlib.Path(__file__).resolve().parents[1] / 'source/GMTextInput_gml/extensions/GMTextInput/source'
N = 0x110000


def prop(name, want=None, column=1):
    out = {}
    for line in (UCD / name).read_text(encoding='utf-8').splitlines():
        line = line.split('#')[0].strip()
        if not line:
            continue
        f = [x.strip() for x in line.split(';')]
        if want and f[1] != want:
            continue
        a, _, b = f[0].partition('..')
        for c in range(int(a, 16), int(b or a, 16) + 1):
            out[c] = f[column] if len(f) > column else True
    return out


GCB = ['Other', 'CR', 'LF', 'Control', 'Extend', 'ZWJ', 'Regional_Indicator', 'Prepend', 'SpacingMark', 'L', 'V', 'T', 'LV', 'LVT']
gcb, pict = prop('GraphemeBreakProperty.txt'), prop('emoji-data.txt', 'Extended_Pictographic')
incb, width = prop('DerivedCoreProperties.txt', 'InCB', 2), prop('EastAsianWidth.txt')
INCB = {'Linker': 1, 'Consonant': 2, 'Extend': 3}
# word classes: 0 punctuation and symbols, 1 space, 2 letters and digits, 3 Han, 4 Hiragana, 5 Katakana, 6 mark
han = lambda c: 0x2E80 <= c <= 0x2FDF or c in (0x3005, 0x3007) or 0x3021 <= c <= 0x3029 or 0x3400 <= c <= 0x4DBF or 0x4E00 <= c <= 0x9FFF or 0xF900 <= c <= 0xFAFF or 0x20000 <= c <= 0x3FFFF


def word(c):
    k = unicodedata.category(chr(c))
    if c in (9, 10, 13, 0x0B, 0x0C) or k[0] == 'Z':
        return 1
    if han(c):
        return 3
    if 0x3041 <= c <= 0x309F:
        return 4
    if 0x30A1 <= c <= 0x30FF and c != 0x30FB or 0x31F0 <= c <= 0x31FF or 0xFF66 <= c <= 0xFF9F:
        return 5
    if k[0] == 'M':
        return 6
    return 2 if k[0] in 'LN' or k == 'Pc' else 0


ranges, last = [], None
for c in range(N):
    w = width.get(c) in ('W', 'F') or 0xFF66 <= c <= 0xFF9F
    v = GCB.index(gcb.get(c, 'Other')) | (16 if c in pict else 0) | INCB.get(incb.get(c), 0) << 5 | word(c) << 7 | (1024 if w else 0)
    if v != last:
        ranges.append((c, v))
        last = v

# Arabic: the joined forms, from their compatibility decompositions
KIND = {'<isolated>': 0, '<final>': 1, '<initial>': 2, '<medial>': 3}
forms, lam = {}, {}
for c in list(range(0xFB50, 0xFC00)) + list(range(0xFE70, 0xFEFD)):
    d = unicodedata.decomposition(chr(c)).split()
    if not d or d[0] not in KIND:
        continue
    base = [int(x, 16) for x in d[1:]]
    if len(base) == 1 and base[0] >= 0x620:
        forms.setdefault(base[0], [0] * 4)[KIND[d[0]]] = c
    elif len(base) == 2 and base[0] == 0x644 and base[1] in (0x622, 0x623, 0x625, 0x627):
        lam.setdefault(base[1], [0, 0])[KIND[d[0]]] = c

o = ['// Made by tools/gen_unicode.py from the Unicode 16.0 character database. Don\'t edit.',
     '// Copyright 1991-2024 Unicode, Inc., Unicode License v3 (https://www.unicode.org/license.txt)', '#pragma once', '',
     '// first character, properties: 0-3 grapheme break, 4 pictograph, 5-6 Indic conjunct break, 7-9 word class, 10 wide', 'static const struct { unsigned c, v; } kRanges[] = {']
line = ''
for c, v in ranges:
    line += f'{{{c},{v}}},'
    if len(line) > 130:
        o.append(line)
        line = ''
o += [line, '};', '', '// Arabic letters: isolated, final, initial, medial form. No initial form: the letter doesn\'t join to the next one',
      'static const unsigned short kArabic[][5] = {'] + [f'{{{c},{f[0]},{f[1]},{f[2]},{f[3]}}},' for c, f in sorted(forms.items())]
o += ['};', '// lam + alef: the alef, isolated, final form', 'static const unsigned short kLamAlef[][3] = {'] + [f'{{{c},{f[0]},{f[1]}}},' for c, f in sorted(lam.items())] + ['};', '']
(SRC / 'src/core/ti_unicode_data.h').write_text('\n'.join(o), encoding='utf-8', newline='\n')
print(len(ranges), 'ranges', len(forms), 'Arabic letters', len(lam), 'ligatures')

names = set()
for h in sorted((SRC / 'third_party/sheenbidi').rglob('*.h')):
    names |= set(re.findall(r'SB_(?:PUBLIC|INTERNAL)\s+[^;(]*?\b(\w+)\(', h.read_text(encoding='utf-8')))
n = ['// SheenBidi 2.9.0 (Apache License 2.0) as one file. Its names get a prefix, so another extension\'s copy can\'t clash on iOS.',
     '// Made by tools/gen_unicode.py. Don\'t edit.', '#pragma once'] + [f'#define {x} gmti_{x}' for x in sorted(names - {'defined', '__declspec'})] + ['#include <SheenBidi/SheenBidi.h>', '']
(SRC / 'third_party/gmtextinput_sheenbidi.h').write_text('\n'.join(n), encoding='utf-8', newline='\n')
(SRC / 'third_party/gmtextinput_sheenbidi.c').write_text('#define SB_CONFIG_UNITY\n#include "gmtextinput_sheenbidi.h"\n#include "sheenbidi/Source/SheenBidi.c"\n', encoding='utf-8', newline='\n')
print(len(names), 'names')
