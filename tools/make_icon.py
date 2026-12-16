#!/usr/bin/env python3
"""Programmsymbol von GeoDrum: rotes Schlagzeug auf durchsichtigem
Grund - Bass Drum in der Mitte, zwei gelbe Becken, Snare und
Standtom an den Seiten, zwei Toms darueber. Gezeichnet Punkt
fuer Punkt in den 16 GEOS-Farben.

Erzeugt GeoDrum/gicon.goh (gross 64x40, normal 48x30, klein
32x20, Werkzeug/Mini 15x15 - alle 4 Bit mit Maske),
icon/geodrum-64x40.pcx zum Nachbearbeiten im Icon-Editor und
icon/vorschau.png.
Aufruf:  python3 make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
T = -1
BLACK, RED, BROWN, LGRAY, DGRAY, YELLOW, WHITE = 0, 4, 6, 7, 8, 14, 15


def ellipse(img, cx, cy, rx, ry, c):
    H, W = len(img), len(img[0])
    for y in range(int(cy - ry), int(cy + ry) + 1):
        for x in range(int(cx - rx), int(cx + rx) + 1):
            if 0 <= x < W and 0 <= y < H and rx > 0 and ry > 0:
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                    img[y][x] = c


def ring(img, cx, cy, rx, ry, c, inner=0.82):
    H, W = len(img), len(img[0])
    for y in range(int(cy - ry), int(cy + ry) + 1):
        for x in range(int(cx - rx), int(cx + rx) + 1):
            if 0 <= x < W and 0 <= y < H and rx > 0 and ry > 0:
                d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
                if inner * inner < d <= 1.0:
                    img[y][x] = c


def line(img, x0, y0, x1, y1, c):
    H, W = len(img), len(img[0])
    n = max(abs(int(x1 - x0)), abs(int(y1 - y0)), 1)
    for i in range(n + 1):
        x = round(x0 + (x1 - x0) * i / n)
        y = round(y0 + (y1 - y0) * i / n)
        if 0 <= x < W and 0 <= y < H:
            img[y][x] = c


def drum(img, cx, cy, rx, ry, shell=RED):
    """Kessel von vorn: roter Koerper, weisses Fell, dunkler Rand."""
    ellipse(img, cx, cy, rx, ry, shell)
    ellipse(img, cx, cy, rx * 0.82, ry * 0.82, WHITE)
    ring(img, cx, cy, rx, ry, BLACK, 0.90)


def cymbal(img, cx, cy, rx, ry):
    """Becken: gelbe Ellipse mit dunklem Rand und Kuppe in der Mitte."""
    ellipse(img, cx, cy, rx, ry, YELLOW)
    ring(img, cx, cy, rx, ry, BROWN, 0.88)
    ellipse(img, cx, cy, rx * 0.28, ry * 0.55, BROWN)


def icon(W, H):
    img = [[T] * W for _ in range(H)]
    # Masse als Anteile der Symbolgroesse, damit alle vier
    # Groessen dasselbe Set zeigen
    def X(f): return f * (W - 1)
    def Y(f): return f * (H - 1)
    big = W >= 32
    if W < 20:
        # Mini-Symbol fuer die Listenansicht: nur Becken und
        # Bass Drum, dafuer gross und klar erkennbar
        cymbal(img, X(0.18), Y(0.22), W * 0.20, H * 0.13)
        cymbal(img, X(0.82), Y(0.22), W * 0.20, H * 0.13)
        drum(img, X(0.50), Y(0.66), W * 0.30, H * 0.30)
        ellipse(img, X(0.50), Y(0.66), W * 0.09, H * 0.09, RED)
        return img
    # Staender zuerst (liegen hinten)
    if big:
        line(img, X(0.16), Y(0.30), X(0.16), Y(0.92), DGRAY)   # Crash
        line(img, X(0.86), Y(0.32), X(0.86), Y(0.92), DGRAY)   # Ride
        line(img, X(0.10), Y(0.55), X(0.10), Y(0.92), DGRAY)   # Hi-Hat
        line(img, X(0.24), Y(0.72), X(0.20), Y(0.94), DGRAY)   # Snare
        line(img, X(0.24), Y(0.72), X(0.29), Y(0.94), DGRAY)
    # Becken
    cymbal(img, X(0.17), Y(0.24), W * 0.17, H * 0.11)
    cymbal(img, X(0.84), Y(0.27), W * 0.16, H * 0.11)
    if big:
        cymbal(img, X(0.11), Y(0.50), W * 0.12, H * 0.08)       # Hi-Hat
    # Toms ueber der Bass Drum
    drum(img, X(0.40), Y(0.40), W * 0.115, H * 0.17)
    drum(img, X(0.60), Y(0.40), W * 0.125, H * 0.18)
    # Bass Drum gross in der Mitte unten
    drum(img, X(0.50), Y(0.70), W * 0.20, H * 0.27)
    ellipse(img, X(0.50), Y(0.70), W * 0.055, H * 0.075, RED)
    # Snare links, Standtom rechts
    drum(img, X(0.23), Y(0.66), W * 0.135, H * 0.15, shell=LGRAY)
    drum(img, X(0.79), Y(0.64), W * 0.125, H * 0.20)
    return img


SIZES = [
    ('GLargeIconMoniker', 'large', 'icon', 64, 40),
    ('GSmallIconMoniker', 'standard', 'icon', 48, 30),
    ('GTinyIconMoniker', 'tiny', 'icon', 32, 20),
    ('GMiniIconMoniker', 'tiny', 'tool', 15, 15),
]


def bitmap(img):
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - GeoDrum-Symbol (Schlagzeug, durchsichtig) */\n\n']
imgs = []
for name, size, style, W, H in SIZES:
    img = icon(W, H)
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'GeoDrum', 'gicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([15 if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'geodrum-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('gicon.goh, geodrum-64x40.pcx und vorschau.png geschrieben')
