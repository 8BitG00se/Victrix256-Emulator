# VICTRIX256 TEST CARD - art kit. (c) 2026 Mong00se
# Draws a 1970s-style CRT test card as a 320x200 map of "keys" (each key is one recolourable part:
# one colour bar, the ring, the grid ...), then writes
#   carddata.inc  the bitmap, the screen colours and the sprite data, ready for ACME (!byte lines)
#   card.js       the same card for the website (key table, map, sprite shapes)
# Stock C64 only: hires bitmap, two colours per 8x8 cell, two hardware sprites. No OctoVIC.
import math, base64, os, sys
import numpy as np

OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
W, H = 320, 200
CX, CY = 160, 100

# ---- (old hand-drawn letters, no longer used; the card now uses the real C64 character ROM) ----
G = {}
def g(ch, *rows):
    assert len(rows) == 7 and all(len(r) == 6 for r in rows), ch
    G[ch] = rows
g('A','.####.','##..##','##..##','######','##..##','##..##','##..##')
g('C','.####.','##..##','##....','##....','##....','##..##','.####.')
g('D','####..','##.##.','##..##','##..##','##..##','##.##.','####..')
g('E','######','##....','##....','#####.','##....','##....','######')
g('I','.####.','..##..','..##..','..##..','..##..','..##..','.####.')
g('R','#####.','##..##','##..##','#####.','####..','##.##.','##..##')
g('S','.####.','##..##','##....','.####.','....##','##..##','.####.')
g('T','######','..##..','..##..','..##..','..##..','..##..','..##..')
g('V','##..##','##..##','##..##','##..##','##..##','.####.','..##..')
g('X','##..##','##..##','.####.','..##..','.####.','##..##','##..##')
g('2','.####.','##..##','....##','...##.','..##..','.##...','######')
g('5','######','##....','#####.','....##','....##','##..##','.####.')
g('6','.####.','##....','#####.','##..##','##..##','##..##','.####.')
g(' ','......','......','......','......','......','......','......')

# ---- keys: [part name, number in the part, original C64 colour] ----
KEYS = []
def key(name, n, col):
    KEYS.append([name, n, col]); return len(KEYS) - 1

BG    = key('BACKGROUND', 1, 6)
GRID  = key('GRID', 1, 15)
FIELD = key('CIRCLE', 1, 11)
RING  = key('RING', 1, 1)
BAR   = [key('COLOUR BARS', i + 1, c) for i, c in enumerate([1, 7, 3, 5, 4, 2, 6, 0])]
RAMP  = [key('GREY STEPS', i + 1, c) for i, c in enumerate([0, 11, 12, 15, 1, 15, 12, 11])]
GRW   = key('GRATINGS', 1, 1)
GRB   = key('GRATINGS', 2, 0)
TXT1  = key('TEXT', 1, 7)
TXT2  = key('TEXT', 2, 3)
EDW   = key('EDGE', 1, 1)
EDB   = key('EDGE', 2, 0)
CORN  = [key('CORNERS', i + 1, c) for i, c in enumerate([2, 5, 14, 7])]
CHIP  = [key('CHIPS', i + 1, c) for i, c in enumerate([8, 13, 10, 4, 3])]
SPR0  = key('SPRITE 0', 1, 10)
SPR1  = key('SPRITE 1', 1, 13)
NPIX = len(KEYS) - 2            # keys 0..NPIX-1 are drawn in the bitmap; the last two are sprites

m = np.full((H, W), BG, np.uint8)
yy, xx = np.mgrid[0:H, 0:W]
def rect(x, y, w, h, k): m[y:y + h, x:x + w] = k
ROM = open(os.environ.get('C64_CHARGEN', 'chargen.bin'), 'rb').read()   # the stock C64 character ROM (as shipped with VICE)
def scode(ch):
    c = ord(ch)
    return c - 64 if 65 <= c <= 90 else c
def text(s, x, y, k):
    for i, ch in enumerate(s):
        for r in range(8):
            byte = ROM[scode(ch) * 8 + r]
            for c in range(8):
                if byte & (128 >> c): m[y + r, x + i * 8 + c] = k
# convergence grid, every 16 px
m[(xx % 16 == 0) | (yy % 16 == 0)] = GRID
# the circle
# the circle is built from whole 8x8 cells, like a character-block circle on a stock C64: a solid
# disc and a one-cell ring round it. Whole cells keep it chunky and square-edged, never ragged.
disc = [[math.hypot(cx * 8 + 4 - CX, cy * 8 + 4 - CY) < 80 for cx in range(40)] for cy in range(25)]
for cy in range(25):
    for cx in range(40):
        if disc[cy][cx]: rect(cx * 8, cy * 8, 8, 8, FIELD)
        elif any(disc[y][x] for y in range(max(0, cy - 1), min(25, cy + 2)) for x in range(max(0, cx - 1), min(40, cx + 2))):
            rect(cx * 8, cy * 8, 8, 8, RING)
# colour bars, grey steps, resolution gratings inside the circle
for i in range(8): rect(96 + i * 16, 56, 16, 40, BAR[i])
for i in range(8): rect(96 + i * 16, 104, 16, 24, RAMP[i])
for gi, w in enumerate([1, 2, 3, 4]):
    for x in range(32):
        rect(96 + gi * 32 + x, 136, 1, 16, GRW if (x // w) % 2 == 0 else GRB)
text('VICTRIX256', 120, 40, TXT1)
text('TEST CARD', 124, 160, TXT2)
# resolution blocks in the side margins: vertical stripes left, horizontal stripes right
for gi, w in enumerate([1, 2, 3, 4]):
    for x in range(12):
        rect(16 + gi * 12 + x, 56, 1, 32, GRW if (x // w) % 2 == 0 else GRB)
    for y in range(32):
        rect(256 + gi * 12, 56 + y, 12, 1, GRW if (y // w) % 2 == 0 else GRB)
# corner squares and colour chips
for i, (x, y) in enumerate([(16, 16), (288, 16), (16, 168), (288, 168)]): rect(x, y, 16, 16, CORN[i])
for i, (x, y) in enumerate([(24, 112), (24, 128), (24, 144), (280, 112), (280, 144)]): rect(x, y, 16, 16, CHIP[i])
# the castellated edge: one 8x8 cell wide, alternating white and black
for cy in range(25):
    for cx in range(40):
        if cx in (0, 39) or cy in (0, 24):
            rect(cx * 8, cy * 8, 8, 8, EDW if (cx + cy) % 2 == 0 else EDB)

# ---- a hires cell holds two colours: where a cell has more, the rarest colour gives way ----
orig = np.array([k[2] for k in KEYS], np.uint8)
changed = 0
for cy in range(25):
    for cx in range(40):
        cell = m[cy * 8:cy * 8 + 8, cx * 8:cx * 8 + 8]
        cols = {}
        for k in np.unique(cell):
            cols.setdefault(int(orig[k]), []).append(int(k))
        if len(cols) > 2:
            cnt = sorted(cols, key=lambda c: -sum(int((cell == k).sum()) for k in cols[c]))
            keep = cnt[:2]
            top = max((k for c in keep for k in cols[c]), key=lambda k: int((cell == k).sum()))
            for c in cnt[2:]:
                for k in cols[c]:
                    changed += int((cell == k).sum()); cell[cell == k] = top
print('cells trimmed to two colours:', changed, 'pixels')

# ---- bitmap + colour matrix ----
bitmap = bytearray(8000); screen = bytearray(1000)
for cy in range(25):
    for cx in range(40):
        cell = m[cy * 8:cy * 8 + 8, cx * 8:cx * 8 + 8]
        cs = sorted({int(orig[k]) for k in np.unique(cell)}, key=lambda c: -int(sum((cell == k).sum() for k in range(len(KEYS)) if orig[k] == c)))
        bg = cs[-1] if len(cs) > 1 else cs[0]
        fg = cs[0] if len(cs) > 1 else cs[0]
        if len(cs) == 1: fg = (bg + 1) % 16
        screen[cy * 40 + cx] = (fg << 4) | bg
        for row in range(8):
            b = 0
            for col in range(8):
                if int(orig[cell[row, col]]) == fg and fg != bg: b |= 0x80 >> col
            bitmap[cy * 320 + cx * 8 + row] = b

# ---- sprites: 0 = a dot that orbits the ring, 1 = a scan marker that sweeps the grey steps ----
def spr(rows):
    out = bytearray(64)
    for r, row in enumerate(rows):
        for c, p in enumerate(row):
            if p == '#': out[r * 3 + c // 8] |= 0x80 >> (c % 8)
    return out
dot = ['..####..', '.######.', '########', '########', '########', '########', '.######.', '..####..']
dotr = [r + '.' * 16 for r in dot]; dotr += ['.' * 24] * 13
bar = ['###' + '.' * 21 for _ in range(21)]
s0, s1 = spr(dotr), spr(bar)
SW0, SW1 = 8, 3

# ---- movement tables, 128 steps = 2.56 s a lap at 50 frames a second ----
xlo, xhi, ypos, mark = [], [], [], []
for t in range(128):
    a = 2 * math.pi * t / 128
    px = CX + 84 * math.cos(a) - SW0 / 2
    py = CY + 84 * math.sin(a) - 4
    hx, hy = 24 + int(round(px)), 50 + int(round(py))
    xlo.append(hx & 255); xhi.append(1 if hx > 255 else 0); ypos.append(hy)
    tri = t if t < 64 else 127 - t
    mark.append(24 + 96 + 2 * tri)
MARK_Y = 50 + 106

def bl(label, data, per=16):
    s = ''
    for i in range(0, len(data), per):
        s += '        !byte ' + ','.join('$%02x' % b for b in data[i:i + per]) + '\n'
    return label + '\n' + s

inc = '; VICTRIX256 TEST CARD data - made by gen_victrix_card.py. (c) 2026 Mong00se\n'
inc += '* = $0900\n' + bl('xlo', xlo) + '* = $0980\n' + bl('xhi', xhi) + '* = $0a00\n' + bl('ypos', ypos) + '* = $0a80\n' + bl('mark', mark)
inc += '* = $0b00\n' + bl('sprite0', s0, 3) + '* = $0b40\n' + bl('sprite1', s1, 3)
inc += '* = $0c00\n' + bl('screen', screen, 40)
inc += '* = $2000\n' + bl('bitmap', bitmap, 32)
open(os.path.join(OUT, 'carddata.inc'), 'w').write(inc)
open(os.path.join(OUT, 'MARKY.txt'), 'w').write(str(MARK_Y))

# ---- website data ----
def rows(sp, w, h): return [''.join('#' if sp[r * 3 + c // 8] & (0x80 >> (c % 8)) else '.' for c in range(w)) for r in range(h)]
import json
js = 'var KEYS=' + json.dumps(KEYS, separators=(',', ':')) + ';\n'
js += 'var NPIX=%d,SPR0=%d,SPR1=%d,MARKY=%d;\n' % (NPIX, SPR0, SPR1, MARK_Y - 50)
js += 'var MAP64="' + base64.b64encode(m.tobytes()).decode() + '";\n'
js += 'var DOT=' + str(rows(s0, 8, 8)).replace(' ', '') + ',BARSP=' + str(rows(s1, 3, 21)).replace(' ', '') + ';\n'
js += 'var ORB=' + str([[int(x), int(y)] for x, y in zip(
    [(xlo[i] | (xhi[i] << 8)) - 24 for i in range(128)], [ypos[i] - 50 for i in range(128)])]).replace(' ', '') + ';\n'
js += 'var MRK=' + str([x - 24 for x in mark]).replace(' ', '') + ';\n'
open(os.path.join(OUT, 'card.js'), 'w').write(js)
# a still of the card in its original colours, for checking
pal = [(0,0,0),(255,255,255),(104,55,43),(112,164,178),(111,61,134),(88,141,67),(53,40,121),(184,199,111),(111,79,37),(67,57,0),(154,103,89),(68,68,68),(108,108,108),(154,210,132),(108,94,181),(149,149,149)]
from PIL import Image
im = np.zeros((H, W, 3), np.uint8)
for k in range(len(KEYS)): im[m == k] = pal[orig[k]]
Image.fromarray(im).resize((W * 3, H * 3), Image.NEAREST).save(os.path.join(OUT, 'card_preview.png'))
print('keys', len(KEYS), 'bitmap', len(bitmap), 'screen', len(screen))
