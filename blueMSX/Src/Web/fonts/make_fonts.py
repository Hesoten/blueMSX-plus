#!/usr/bin/env python3
"""Make the subset fonts of the tool windows in the web build. They replace Segoe UI, Cascadia Mono and
Segoe Fluent Icons. Run this again after a change of LanguageToolStrings.h or of the icons used.

    make_fonts.py <folder with the full fonts>

The folder must contain these files of github.com/google/fonts (ofl/): Inter[opsz,wght].ttf,
JetBrainsMono[wght].ttf, BIZUDPGothic-Regular.ttf and BIZUDPGothic-Bold.ttf.
Copyright (C) 2026 Hesoten
SPDX-License-Identifier: BSD-3-Clause"""
import os, sys
from fontTools import subset
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

here = os.path.dirname(os.path.abspath(__file__))
source = sys.argv[1]
with open(os.path.join(here, '../../Language/LanguageToolStrings.h'), encoding='utf-8') as f:
    used = {ord(c) for c in f.read() if ord(c) > 0x7e}
latin = set(range(0x20, 0x7f)) | set(range(0xa0, 0x100)) | {0x2013, 0x2014, 0x2026, 0x2212, 0x266d, 0x266f} | used


def cut(font, chars, out):
    options = subset.Options(layout_features=[], hinting=False, notdef_outline=True, name_IDs=[0, 1, 2, 13, 14])
    s = subset.Subsetter(options)
    s.populate(unicodes=chars)
    s.subset(font)
    font.save(os.path.join(here, out))


for name, axes, out in [('Inter[opsz,wght].ttf', dict(opsz=14, wght=400), 'body.ttf'),
                        ('Inter[opsz,wght].ttf', dict(opsz=14, wght=700), 'strong.ttf'),
                        ('JetBrainsMono[wght].ttf', dict(wght=400), 'mono.ttf')]:
    cut(instancer.instantiateVariableFont(TTFont(os.path.join(source, name)), axes), latin, out)
japanese = {c for c in used if c >= 0x2000}
cut(TTFont(os.path.join(source, 'BIZUDPGothic-Regular.ttf')), japanese, 'body-ja.ttf')
cut(TTFont(os.path.join(source, 'BIZUDPGothic-Bold.ttf')), japanese, 'strong-ja.ttf')

# Icons of the sound windows, drawn on a 16 x 16 grid with y pointing down.
T = 0.5     # half the line width


def box(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def line(x0, y0, x1, y1):
    d = ((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5
    u, v = (x1 - x0) / d * T, (y1 - y0) / d * T
    return [(x0 - u + v, y0 - v - u), (x1 + u + v, y1 + v - u), (x1 + u - v, y1 + v + u), (x0 - u - v, y0 - v + u)]


def path(*p):
    return [line(*a, *b) for a, b in zip(p, p[1:])]


ICONS = {
    0xe70d: path((3, 6), (8, 11), (13, 6)),
    0xe70e: path((3, 10), (8, 5), (13, 10)),
    0xe710: [box(7.5, 2, 8.5, 14), box(2, 7.5, 14, 8.5)],
    0xe738: [box(2, 7.5, 14, 8.5)],
    0xe73e: path((2.5, 8.5), (6, 12), (13.5, 4.5)),
    0xe76b: path((10, 3), (5, 8), (10, 13)),
    0xe76c: path((6, 3), (11, 8), (6, 13)),
    0xe8ab: path((2, 5), (14, 5)) + path((11, 2), (14, 5)) + path((14, 11), (2, 11)) + path((5, 14), (2, 11)),
    0xe9a6: path((2, 6), (2, 2), (6, 2)) + path((10, 2), (14, 2), (14, 6)) + path((14, 10), (14, 14), (10, 14))
            + path((6, 14), (2, 14), (2, 10)),
    0xe9d5: path((1.5, 4), (3, 5.5), (5.5, 3)) + path((1.5, 11), (3, 12.5), (5.5, 10))
            + [box(8, 4, 15, 5), box(8, 11, 15, 12)],
    0xe9e9: [box(1, 3.5, 15, 4.5), box(1, 7.5, 15, 8.5), box(1, 11.5, 15, 12.5),
             box(9.5, 2, 11.5, 6), box(3.5, 6, 5.5, 10), box(7.5, 10, 9.5, 14)],
}
EM = 1024


def glyph(shapes):
    pen = TTGlyphPen(None)
    for s in shapes:
        pts = [(round(x * EM / 16), round((16 - y) * EM / 16)) for x, y in s]
        area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(pts, pts[1:] + pts[:1]))
        if area > 0:
            pts.reverse()       # one winding direction, so that overlaps stay filled
        pen.moveTo(pts[0])
        for p in pts[1:]:
            pen.lineTo(p)
        pen.closePath()
    return pen.glyph()


names = {c: f'uni{c:04X}' for c in ICONS}
order = ['.notdef', *names.values()]
fb = FontBuilder(EM, isTTF=True)
fb.setupGlyphOrder(order)
fb.setupCharacterMap(names)
fb.setupGlyf({'.notdef': glyph([]), **{names[c]: glyph(s) for c, s in ICONS.items()}})
fb.setupHorizontalMetrics({n: (EM, 0) for n in order})
fb.setupHorizontalHeader(ascent=EM, descent=0)
fb.setupNameTable({'familyName': 'blueMSX web icons', 'styleName': 'Regular'})
fb.setupOS2(sTypoAscender=EM, usWinAscent=EM, usWinDescent=0)
fb.setupPost()
fb.save(os.path.join(here, 'icons.ttf'))
