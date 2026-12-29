#!/usr/bin/env python3
"""Paints the pictures over the original's, to art/, and the palettes.

    tools/art/paint.py            then tools/masks.py make

It reads the shapes from the player's file through tools/map/map.json. It has
rules for colours and light, and no shape of the original. A picture is an 8-bit
palette PNG, and index 227 is transparent."""
import json, os, sys
from collections import Counter, deque
from PIL import Image

T = 227
items = {i['id']: i for i in json.load(open('tools/map/map.json'))}
disk = open('original/Pac-Mania.dsk', 'rb').read()
data = lambda name: b''.join(disk[p['offset']:p['offset'] + p['length']] for p in items[name]['pieces'])
level = lambda n: n * 255 // 7


def rgb(text):
    """'752' is red 7, green 5, blue 2."""
    return tuple(level(int(c)) for c in text)


def palette_file(name, first, colours):
    """An .nxp has RRRGGGBB, then the low bit of blue, for each index of the set."""
    os.makedirs('gfx/palettes', exist_ok=True)
    with open('gfx/palettes/%s.nxp' % name, 'wb') as f:
        for r, g, b in colours:
            r, g, b = (round(v * 7 / 255) for v in (r, g, b))
            f.write(bytes((r << 5 | g << 2 | b >> 1, b & 1)))


def save(name, w, h, px, pal):
    path = 'art/%s.png' % name
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (w, h))
    im.putpalette([v for c in pal for v in c])
    im.putdata(px)
    im.save(path)


def bits(raw, width):
    """Rows of 0 and 1 from bytes, `width` bytes a row."""
    return [[raw[y * width + x // 8] >> (7 - x % 8) & 1 for x in range(width * 8)] for y in range(len(raw) // width)]


# --- palettes ----------------------------------------------------------------

BLACK = (0, 0, 0)

# Things: groups of 16 for the 4-bit sprites. Entry 3 of each group is the
# transparent one. 0 black, 1 line, 2 dark, 4 to 7 from dark to light, 8 white,
# 9 pale blue, 10 pupil, 11 mouth.
def thing_group(*ramp):
    out = [BLACK, rgb('111'), rgb(ramp[0]), rgb('707')] + [rgb(c) for c in ramp[1:5]]
    return out + [rgb('777'), rgb('567'), rgb('015'), rgb('500'), rgb('722'), BLACK, BLACK, BLACK]

THINGS = [
    thing_group('420', '640', '760', '770', '774'),     # 0 Pac-Man
    thing_group('020', '040', '061', '172', '475'),     # 1 to 6: the ghosts
    thing_group('222', '333', '444', '555', '666'),
    thing_group('300', '500', '700', '722', '755'),
    thing_group('413', '624', '735', '746', '767'),
    thing_group('023', '045', '067', '377', '677'),
    thing_group('410', '620', '740', '752', '774'),
    thing_group('002', '003', '015', '037', '267'),     # 7 blue ghosts
    thing_group('023', '045', '067', '377', '677'),     # 8 points and eyes
    # 9 items: 2 dark red, 4 red, 5 light red, 6 dark green, 7 green, 8 white,
    # 9 orange, 10 yellow, 11 brown, 12 pink, 13 light yellow, 14 blue, 15 light blue
    [BLACK, rgb('111'), rgb('300'), rgb('707'), rgb('600'), rgb('733'), rgb('020'), rgb('051'), rgb('777'),
     rgb('730'), rgb('760'), rgb('410'), rgb('735'), rgb('774'), rgb('026'), rgb('267')],
]
things_palette = [c for g in THINGS for c in g]
things_palette += [BLACK] * (256 - len(things_palette))
things_palette[T] = rgb('707')

# Common: 0 to 127. Eight ramps of 8, from dark to light.
RAMPS = {
    'grey': ('000', '111', '222', '333', '444', '555', '666', '777'),
    'blue': ('001', '002', '003', '014', '025', '136', '247', '467'),
    'red': ('100', '200', '300', '400', '500', '700', '722', '744'),
    'magenta': ('101', '202', '303', '404', '505', '616', '726', '747'),
    'green': ('010', '020', '030', '040', '050', '060', '272', '574'),
    'cyan': ('011', '022', '033', '044', '055', '066', '277', '577'),
    'yellow': ('110', '210', '320', '430', '640', '760', '772', '775'),
    'white': ('011', '122', '233', '344', '455', '566', '677', '777'),
}
RAMP_AT = {n: 8 * i for i, n in enumerate(RAMPS)}
common = [rgb(c) for r in RAMPS.values() for c in r]
common += [BLACK] * (256 - len(common))
common[T] = rgb('707')

# A maze: 128 to 191. A ramp for each class of its surface.
M_FLOOR, M_LINE, M_TOP, M_FRONT, M_SIDE, M_STUD, M_PILL, M_MARK = range(128, 192, 8)
ACCENT = {      # by the colour that the round has in the original
    3: ('213', '324', '435', '546', '646', '757', '767', '777'),
    4: ('021', '032', '043', '053', '164', '275', '476', '677'),
    5: ('013', '024', '035', '046', '057', '267', '477', '677'),
    6: ('310', '420', '530', '640', '750', '761', '773', '776'),
    7: ('223', '334', '445', '455', '556', '666', '677', '777'),
}
SIDE = {        # the sides have a second colour, so that the shape is clear
    1: ('200', '300', '400', '510', '620', '731', '742', '764'),
    2: ('103', '204', '305', '416', '527', '637', '747', '767'),
    3: ('210', '310', '420', '531', '642', '753', '764', '775'),
    4: ('010', '020', '030', '141', '252', '363', '474', '676'),
}
FLOOR = {1: ('001', '002', '003', '012'), 2: ('010', '011', '021', '022'), 3: ('100', '110', '210', '211'), 4: ('000', '001', '011', '012')}


def maze_palette(maze, colour):
    a, s, f = ACCENT[colour], SIDE[maze], FLOOR[maze]
    out = [rgb(c) for c in f + ('111', '222', '333', '444')]                    # floor
    out += [rgb(c) for c in ('000', '001', '011', '111', '112', '222', '333', '444')]   # line
    out += [rgb(c) for c in a]                                                  # top
    out += [rgb(c) for c in s]                                                  # front
    out += [rgb(c) for c in (s[0], s[0], s[1], s[1], s[2], s[2], s[3], s[4])]   # side
    out += [rgb(c) for c in (a[2], a[3], a[4], a[5], a[6], a[7], '777', '777')]  # stud
    out += [rgb(c) for c in ('320', '540', '750', '772', '777', '700', '733', '777')]   # pill
    out += [rgb(c) for c in ('300', '500', '700', '740', '760', '775', '777', '777')]   # marks
    return out


# --- things --------------------------------------------------------------------

def light(x, y, cx, cy, r):
    """0 to 3: how bright a ball is here, with the light at the top left."""
    d = ((x - cx + r * .35) ** 2 + (y - cy + r * .4) ** 2) ** .5 / r
    return 3 if d < .38 else 2 if d < .85 else 1 if d < 1.2 else 0


def parts(rows, value):
    """The connected parts of a value, as lists of places."""
    h, w, seen, out = len(rows), len(rows[0]), set(), []
    for y in range(h):
        for x in range(w):
            if rows[y][x] == value and (x, y) not in seen:
                part, todo = [], [(x, y)]
                seen.add((x, y))
                while todo:
                    p = todo.pop()
                    part.append(p)
                    for q in ((p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)):
                        if 0 <= q[0] < w and 0 <= q[1] < h and q not in seen and rows[q[1]][q[0]] == value:
                            seen.add(q)
                            todo.append(q)
                out.append(part)
    return out


def paint_thing(n, ink, solid):
    """One picture of 16 x 16. solid: where the original's mask hides what is behind."""
    out = [[T] * 16 for _ in range(16)]
    group = 0 if n < 0x14 or 0x29 <= n <= 0x2C else 9 if 0x43 <= n <= 0x4B else 8 if 0x3F <= n <= 0x42 \
        else 7 if 0x20 <= n <= 0x28 or 0x52 <= n <= 0x54 else 3
    base = group * 16
    if n in (0x50, 0x51, 0x55):
        return out
    pieces = parts(ink, 1)
    large = max(pieces, key=len, default=[])
    small = {p for q in pieces if q is not large and len(q) <= 20 for p in q}
    dark = parts([[1 if solid[y][x] and not ink[y][x] else 0 for x in range(16)] for y in range(16)], 1)
    mouth = {p for q in dark if len(q) >= 14 for p in q}
    for y in range(16):
        for x in range(16):
            if not solid[y][x] and not ink[y][x]:
                continue
            v = ink[y][x]
            edge = any(not (0 <= a < 16 and 0 <= b < 16) or not (solid[b][a] or ink[b][a]) for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))
            l = light(x, y, 7.5, 7.5, 7.5)
            if group == 0:
                c = 4 + l if v else (11 if (x, y) in mouth else 0)
            elif group == 7:
                c = 7 if v and edge else 8 if v else 4 + min(l, 2)
            elif group == 8:
                c = 8 if v else 10
            elif group == 9:
                c = item_colour(n, x, y, v, l, edge)
            else:
                body = 4 + (l if y < 11 else min(l, 1))
                c = 8 if v and (x, y) in small and 2 < y < 11 and n not in range(0x4C, 0x50) else body if v else 0
            out[y][x] = base + c
    return out


def item_colour(n, x, y, v, l, edge):
    if n == 0x43:                       # cherries
        if y < 7:
            return 7 if v else 6
        return (8 if l == 3 and v else 5 if l == 2 else 4) if v else 2
    if n == 0x44:                       # strawberry
        if y < 4:
            return 7 if v else 6
        return (5 if l >= 2 else 4) if v else 2
    if n == 0x45:                       # orange
        if y < 3:
            return 7 if v else 6
        return (10 if l == 3 else 9) if v else 11
    if n == 0x46:                       # banana
        return (13 if l == 3 else 10) if v else 11
    if n == 0x47:                       # sweet
        return ((8 if (x + y) % 4 < 2 else 12) if 4 < x < 12 and 4 < y < 12 else 12) if v else 4
    if n == 0x48:                       # mug
        if y < 5:
            return 8 if v else 11
        return (15 if x < 6 else 14) if v else 1
    face = {0x49: (7, 6), 0x4A: (15, 14), 0x4B: (13, 9)}[n]
    return (8 if l == 3 else face[0]) if v else face[1]


def things():
    ink = bits(data('things/sprites'), 2)
    masks, mask_of = bits(data('things/masks'), 2), data('things/mask-of')
    px = []
    for n in range(86):
        m = mask_of[n] if n < len(mask_of) else 0
        solid = masks[16 * m:16 * m + 16] if m < 46 else [[0] * 16] * 16
        px += [v for r in paint_thing(n, ink[16 * n:16 * n + 16], solid) for v in r]
    for name, a, b in (('things/00', 0, 32), ('things/20', 32, 64), ('things/40', 64, 86)):
        save(name, 16, 16 * (b - a), px[256 * a:256 * b], things_palette)
    rows = bits(data('things/scores'), 2)
    px = []
    for n in range(16):
        for y in range(8):
            for x in range(16):
                v, m = rows[8 * n + y][x], rows[8 * (n + 16) + y][x]
                px.append(8 * 16 + (8 if v and y < 4 else 7 if v else 0) if v or m else T)
    save('things/points', 16, 128, px, things_palette)
    palette_file('things', 0, things_palette)


# --- mazes ----------------------------------------------------------------------

FLOOR_CODE = {1: 0x37, 2: 0x0A, 3: 0x0A, 4: 0x0A}


def world(maze):
    blocks, plan = data('maze%d/blocks' % maze), data('maze%d/map' % maze)
    cells = b''.join(blocks[8 * b:8 * b + 8] for b in plan).ljust(4096, b'\0')
    out = [[0] * 64 for _ in range(64)]
    for y in range(64):
        for x in range(64):
            c = cells[64 * y + x]
            out[y][(x + ((255 - y) >> 1)) % 64] = 0xFF if c == FLOOR_CODE[maze] else c
    return out


def changes(at, x, y):
    """How many of the 12 pairs of neighbours in 3 x 3 pixels differ. Checks have
    12, and a straight line has 6."""
    return sum(at(x + i, y + j) != at(x + i + 1, y + j) for i in (-1, 0) for j in (-1, 0, 1)) \
        + sum(at(x + i, y + j) != at(x + i, y + j + 1) for i in (-1, 0, 1) for j in (-1, 0))


def paint_maze(maze, chars):
    """The colours of each character of this maze: painted in the whole maze, then
    taken from the places where the character is."""
    codes = world(maze)
    N = 512
    if maze == 4:                           # there the way is a step, also under a pill
        codes = [[0x77 if c in (0xFF, 0x09) else c for c in r] for r in codes]
    open_floor = (0xFF, 0x00, 0x09, 0xFD, 0x0A if maze > 1 else 0x37)
    px = [[0] * N for _ in range(N)]
    floor = [[False] * N for _ in range(N)]
    for y in range(N):
        for x in range(N):
            c = codes[y >> 3][x >> 3]
            if c in open_floor:
                floor[y][x] = True
            elif c < 139:
                px[y][x] = chars[8 * c + (y & 7)][x & 7]
    at = lambda x, y: px[y % N][x % N]
    # black that is joined to the floor by a wide way is floor too
    wide = [[not any(at(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)) for x in range(N)] for y in range(N)]
    todo = deque((x, y) for y in range(N) for x in range(N) if floor[y][x])
    while todo:
        x, y = todo.popleft()
        for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            a, b = (x + i) % N, (y + j) % N
            if not floor[b][a] and wide[b][a]:
                floor[b][a] = True
                todo.append((a, b))
    grown = [r[:] for r in floor]
    for y in range(N):
        for x in range(N):
            if not px[y][x] and not floor[y][x] and any(floor[(y + j) % N][(x + i) % N] and wide[(y + j) % N][(x + i) % N] for i in (-1, 0, 1) for j in (-1, 0, 1)):
                grown[y][x] = True
    floor = grown
    checker = [[False] * N for _ in range(N)]
    for y in range(N):
        for x in range(N):
            if not floor[y][x]:
                checker[y][x] = changes(at, x, y) >= 7
    votes = {}
    for y in range(N):
        for x in range(N):
            c = codes[y >> 3][x >> 3]
            if c in open_floor or c >= 139:
                continue
            if floor[y][x]:
                v = M_FLOOR
            elif checker[y][x]:
                v = shade_of(maze, checker, px, x, y, N)
            elif px[y][x]:
                up, left = not at(x, y - 1), not at(x - 1, y)
                down, right = not at(x, y + 1), not at(x + 1, y)
                v = M_TOP + (7 if up else 6 if left else 3 if down else 4 if right else 5)
            else:
                v = M_LINE + 2
            votes.setdefault((c, y & 7, x & 7), Counter())[v] += 1
    return {k: v.most_common(1)[0][0] for k, v in votes.items()}


def shade_of(maze, checker, px, x, y, N):
    """A face with the original's checks. A long row of checks is a front."""
    n = 1
    for d in (1, -1):
        a = x + d
        while checker[y][a % N] and n < 40:
            n += 1
            a += d
    if n >= 9:
        depth = 0
        while depth < 7 and checker[(y - depth - 1) % N][x]:
            depth += 1
        return M_FRONT + 5 - min(depth // 2, 3)
    return M_SIDE + 4


def mazes():
    chars = bits(data('maze/characters'), 1)
    done = {}
    for maze in (1, 2, 3, 4):
        for k, v in paint_maze(maze, chars).items():
            done.setdefault(k, v)
    px = []
    for c in range(139):
        for y in range(8):
            for x in range(8):
                v = done.get((c, y, x))
                if c == 0x8A:
                    v = done.get((0x6B, y, x))
                if v is None:
                    v = M_TOP + 5 if chars[8 * c + y][x] else M_FLOOR
                px.append(v)
    pal = [BLACK] * 128 + maze_palette(1, 5) + [BLACK] * 64
    pal[T] = rgb('707')
    save('maze/00', 8, 1024, px[:8192], pal)
    save('maze/80', 8, 88, px[8192:], pal)
    # The program puts the palette of a round together from these.
    palette_file('maze', 128, maze_palette(1, 5))
    nine = lambda c: '0x%04X' % (int(c[0]) << 5 | int(c[1]) << 2 | int(c[2]) >> 1 | (int(c[2]) & 1) << 8)
    row = lambda v: '    { ' + ', '.join(nine(c) for c in v) + ' },'
    with open('src/game/ramps.h', 'w') as f:
        f.write('/* Written by tools/art/paint.py: the colours of the mazes, in the 9-bit form. */\n')
        f.write('static const uint16_t accents[5][8] = {     /* by the colour of the round, from 3 */\n%s\n};\n' % '\n'.join(row(ACCENT[c]) for c in range(3, 8)))
        f.write('static const uint16_t sides[4][8] = {       /* by maze */\n%s\n};\n' % '\n'.join(row(SIDE[m]) for m in (1, 2, 3, 4)))
        f.write('static const uint16_t floors[4][4] = {\n%s\n};\n' % '\n'.join(row(FLOOR[m]) for m in (1, 2, 3, 4)))
    return px


# --- text and panel ---------------------------------------------------------------

def text():
    rows = bits(data('text/font'), 1)
    a = RAMP_AT['white']
    save('text/font', 8, len(rows), [(a + (7, 7, 7, 6, 6, 5, 5, 4)[y & 7]) if v else 0 for y, r in enumerate(rows) for v in r], common)


NAMES = {0: 'grey', 1: 'blue', 2: 'red', 3: 'magenta', 4: 'green', 5: 'cyan', 6: 'yellow', 7: 'white'}


def by_attributes(raw):
    """A screen in its own colours, with light on each line and area."""
    v = [[raw[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(256)] for y in range(192)]
    out = []
    for y in range(192):
        for x in range(256):
            a = raw[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a & 7 if v[y][x] else a >> 3 & 7
            if not c and not (a & 7):
                out.append(0)
                continue
            get = lambda i, j: v[y + j][x + i] if 0 <= x + i < 256 and 0 <= y + j < 192 else 0
            if changes(lambda i, j: get(i - x, j - y), x, y) >= 8:
                out.append(RAMP_AT[NAMES[max(a & 7, a >> 3 & 7)]] + 3)
                continue
            if not c:
                out.append(0)
                continue
            n = 5 + (get(0, -1) != v[y][x]) + (get(-1, 0) != v[y][x]) - (get(0, 1) != v[y][x])
            out.append(RAMP_AT[NAMES[c]] + max(3, min(7, n)))
    return out


def screens():
    save('panel/screen', 256, 192, by_attributes(data('panel/screen')), common)
    save('loading/screen', 256, 192, by_attributes(data('loading/screen')), common)
    palette_file('common', 0, common[:128])
    palette_file('loading', 0, common)


if __name__ == '__main__':
    things()
    mazes()
    text()
    screens()
