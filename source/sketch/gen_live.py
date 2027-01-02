#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""app/sprites.h: the car and the moon of ROXDRUM's LIVE page, drawn here and nowhere else: flat colours and outlines, no dots.
A sprite is up to 15 colours and runs: a byte is the colour (0: see through) and how many, less one. usage: gen_live.py OUT.h (needs Pillow)"""
import sys
from PIL import Image, ImageDraw
KEY = (1, 2, 3)
mix = lambda a, b, t: tuple(int(x+(y-x)*t) for x, y in zip(a, b))
out=[]
def put(name, im, keep=()):
    w, hh = im.size; px = im.load(); pal = list(keep); D = []
    for y in range(hh):
        x = 0
        while x < w:
            c = px[x, y]; n = 1
            while x+n < w and n < 16 and px[x+n, y] == c: n += 1
            if c == KEY: i = 0
            else:
                if c not in pal: pal.append(c)
                i = pal.index(c)+1
            D.append(i << 4 | n-1); x += n
    assert len(pal) <= 15, (name, len(pal))
    out.append("static const uint8_t %s_D[%d] = {%s};" % (name, len(D), ",".join(map(str, D))))
    out.append("static const uint16_t %s_P[%d] = {%s};" % (name, len(pal), ",".join("RAW(%d, %d, %d)" % c for c in pal)))
    out.append("static const sprite_t %s = {%s_D, %s_P, %d, %d, %d};" % (name, name, name, w, hh, len(pal)))
def done():
    open(sys.argv[1], "w").write("/* made by sketch/gen_live.py, which draws them. SPDX-License-Identifier: MPL-2.0 */\ntypedef struct { const uint8_t *d; const uint16_t *p; uint8_t w, h, n; } sprite_t;\n"+"\n".join(out)+"\n")
    print(sum(l.count(",")+1 for l in out if "_D[" in l.split("=")[0]), "bytes of runs")
N, B0, B1, B2, B3, B4, B5, B6 = (2, 5, 20), (5, 14, 42), (10, 28, 78), (18, 54, 136), (26, 96, 214), (46, 156, 255), (120, 216, 255), (228, 246, 255)
im = Image.new("RGB", (75, 38), KEY); d = ImageDraw.Draw(im); cx, y = 37, 37      # the car from behind; its wheels stand on the last row
for s in (-1, 1):
    d.rounded_rectangle((cx+s*27-7, y-13, cx+s*27+7, y), 2, fill=N, outline=B2); [d.line((cx+s*27-5, y-q, cx+s*27+5, y-q), fill=B1) for q in (3, 6, 9)]
d.polygon(((cx-21, y-22), (cx-14, y-35), (cx+14, y-35), (cx+21, y-22)), fill=B3, outline=N); d.polygon(((cx-16, y-23), (cx-11, y-33), (cx+11, y-33), (cx+16, y-23)), fill=B1, outline=N)
d.line((cx-10, y-25, cx-6, y-32), fill=B5); d.line((cx-7, y-25, cx-3, y-32), fill=B5)
d.polygon(((cx-32, y-8), (cx-34, y-18), (cx-27, y-23), (cx+27, y-23), (cx+34, y-18), (cx+32, y-8)), fill=B4, outline=N)
d.line((cx-26, y-22, cx+26, y-22), fill=B6); d.rectangle((cx-32, y-12, cx+32, y-8), fill=B3); d.rectangle((cx-20, y-8, cx+20, y-3), fill=B1, outline=N)
for q in range(-16, 17, 8): d.line((cx+q, y-7, cx+q, y-4), fill=B3)
d.rectangle((cx-4, y-22, cx-2, y-13), fill=B6); d.rectangle((cx+2, y-22, cx+4, y-13), fill=B6)      # two stripes
for s in (-1, 1):
    a, b = sorted((cx+s*30, cx+s*14)); d.rectangle((a, y-19, b, y-15), fill=B5, outline=N)            # the lights; lit, they are drawn over
    d.rectangle((cx+s*12-2, y-5, cx+s*12+2, y-2), fill=N, outline=B5)
d.rectangle((cx-7, y-13, cx+7, y-9), fill=B6, outline=N); d.line((cx-4, y-11, cx+4, y-11), fill=B2)
for s in (-1, 1): d.rectangle((cx+s*20-1, y-31, cx+s*20+1, y-23), fill=B2)
d.rectangle((cx-34, y-34, cx+34, y-30), fill=B4, outline=N); d.line((cx-33, y-33, cx+33, y-33), fill=B6)                     # the wing
for s in (-1, 1): d.rectangle((cx+s*35-1, y-37, cx+s*35+1, y-27), fill=B3, outline=N)
put("SP_CAR", im)
im = Image.new("RGB", (19, 19), KEY); d = ImageDraw.Draw(im); d.ellipse((0, 0, 18, 18), fill=B5); d.ellipse((-5, -2, 12, 15), fill=KEY)
put("SP_MOON", im)
done()
