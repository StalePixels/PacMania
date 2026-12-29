#!/usr/bin/env python3
"""Writes tools/map/map.json: where each item of the original is in the file.

The list below has the addresses. The pieces come from the disk's own directory,
as the three files that it loads. Everything of `program` that is in no line here
and lies between two items is code, and gets an item of its own."""
import json, sys

TRACK, HEAD = 0x1300, 0x200
SECTOR = lambda n: HEAD + (n // 9) * TRACK + (n % 9) * 512
FIRST = 9                                   # the disk's data starts on track 1


def file_pieces(first_block, length):
    """Bytes of a disk file after its 128-byte header, as (offset, length)."""
    out, need, skip, s = [], length, 128, FIRST + first_block * 2
    while need:
        n = min(512 - skip, need)
        a = SECTOR(s) + skip
        if out and out[-1][0] + out[-1][1] == a:
            out[-1][1] += n
        else:
            out.append([a, n])
        need, skip, s = need - n, 0, s + 1
    return out


PROGRAM = (0x6000, file_pieces(9, 40960))
MUSIC = (0xC000, file_pieces(3, 4500))
SCREEN = (0x4000, file_pieces(50, 6912))


def pieces(where, address, length):
    base, parts = where
    at, out = address - base, []
    for a, n in parts:
        if at < n and length:
            take = min(n - at, length)
            out.append({'file': 1, 'offset': a + at, 'length': take})
            length, at = length - take, 0
        else:
            at -= n if at >= n else 0
    if length:
        sys.exit('build.py: %04X runs past its file' % address)
    return out


F = lambda w, h, n: {'width_bytes': w, 'height': h, 'count': n}
ITEMS = [
    # id, kind, address, length, what the decoder needs or how it is used
    ('work/row', 'work', 0x60EE, 65, 'one map row while the maze is built'),
    ('maze1/blocks', 'table', 0x612F, 768, '8 characters each'),
    ('maze1/map', 'maze', 0x642F, 336, {'blocks': 'maze1/blocks', 'floor': 0x37}),
    ('maze2/blocks', 'table', 0x657F, 1312, '8 characters each'),
    ('maze2/map', 'maze', 0x6A9F, 344, {'blocks': 'maze2/blocks', 'floor': 0x0A}),
    ('maze3/blocks', 'table', 0x6BF7, 904, '8 characters each'),
    ('maze3/map', 'maze', 0x6F7F, 328, {'blocks': 'maze3/blocks', 'floor': 0x0A}),
    ('maze4/blocks', 'table', 0x70C7, 608, '8 characters each'),
    ('maze4/map', 'maze', 0x7327, 384, {'blocks': 'maze4/blocks', 'floor': 0x0A}),
    ('rest/fill1', 'fill', 0x74A7, 137, 'not used'),
    ('text/pause', 'text', 0x7594, 22, 'pause, and the same length in spaces'),
    ('text/replay', 'text', 0x75D8, 55, 'the digit at 0x7605 is written in'),
    ('text/credits', 'text', 0x7642, 10, 'the digit at 0x764A is written in'),
    ('screen/title-colours', 'table', 0x764D, 22, 'one attribute for each row'),
    ('screen/name-colours', 'table', 0x7663, 22, 'one attribute for each row'),
    ('rules/first-rounds', 'table', 0x78B2, 4, 'the round of each choice at the start'),
    ('scene/table', 'table', 0x791D, 16, {'pointers': True}),
    ('scene/chase', 'table', 0x792D, 16, 'things of the scene before round 4'),
    ('scene/eaten', 'table', 0x79BF, 21, 'things of the scene before round 6, and its flag'),
    ('scene/park-floor', 'table', 0x7AB3, 18, 'the character of each row'),
    ('scene/park', 'table', 0x7BA0, 56, 'things of the scene before round 2'),
    ('text/scenes', 'text', 0x7BD8, 273, 'one for each scene'),
    ('scene/floor', 'table', 0x7D3F, 4, 'the character of each row'),
    ('text/round-end', 'text', 0x7E4C, 127, 'after a round'),
    ('text/press-fire', 'text', 0x7EFB, 18, ''),
    ('text/finished', 'text', 0x7F48, 151, 'after the last round'),
    ('rules/rounds', 'table', 0x7FDF, 152, '8 bytes for each round'),
    ('screen/round-places', 'table', 0x8077, 8, 'attribute addresses of the choices'),
    ('text/over', 'text', 0x8105, 22, ''),
    ('text/title', 'text', 0x811B, 342, '0x02 marks a line of the menu, 0x0C a line for 128K'),
    ('text/targets', 'text', 0x8271, 48, 'under the target box'),
    ('text/choose', 'text', 0x82A1, 179, 'the choices of the first round'),
    ('screen/choose', 'table', 0x8354, 132, '6 by 22 characters'),
    ('rules/targets', 'table', 0x83D8, 114, 'item and its colour, 3 for each round'),
    ('text/font', 'font', 0x844A, 496, F(1, 8, 62)),
    ('rules/death', 'table', 0x8967, 23, 'the frames when Pac-Man is caught, and a scene'),
    ('work/pac-colours', 'work', 0x8A27, 12, 'attributes at Pac-Man'),
    ('screen/pill-masks', 'table', 0x8BE1, 4, 'AND masks to remove a pill'),
    ('things/walk', 'table', 0x8CC3, 8, 'the order of the frames'),
    ('rules/jump', 'table', 0x8CCB, 24, 'height for each pass of a jump'),
    ('rules/places', 'table', 0x8FBF, 64, 'the 4 power pills of each maze: x, y'),
    ('rules/ghost-vars', 'work', 0x90FC, 2, ''),
    ('rules/ghost-states', 'table', 0x90FE, 14, {'pointers': True}),
    ('rules/ghost-ways', 'table', 0x910C, 8, {'pointers': True}),
    ('rules/ghost-count', 'work', 0x9114, 2, 'the place in the random bytes'),
    ('rules/ghost-born', 'table', 0x9431, 11, 'the frames when a ghost comes back'),
    ('work/fade', 'work', 0x9525, 1, ''),
    ('rules/item-scores', 'table', 0x9665, 22, 'points of each item'),
    ('work/hints', 'work', 0x988C, 4098, 'the turn map: 64 by 64'),
    ('work/order', 'work', 0xA982, 72, 'the things from back to front'),
    ('work/empty', 'work', 0xACAD, 8, 'a character of the space outside the map'),
    ('work/keys', 'work', 0xB0E9, 2, ''),
    ('maze1/hints', 'table', 0xB1A7, 80, 'turns that are fixed'),
    ('maze2/hints', 'table', 0xB1F7, 70, 'turns that are fixed'),
    ('maze3/hints', 'table', 0xB23D, 94, 'turns that are fixed'),
    ('maze4/hints', 'table', 0xB29B, 70, 'turns that are fixed'),
    ('work/state', 'work', 0xB2E1, 265, 'the state of the game'),
    ('maze/pills', 'font', 0xB3F8, 24, F(1, 8, 3)),
    ('things/mask-of', 'table', 0xB418, 86, 'the mask of each frame'),
    ('things/none', 'fill', 0xB55A, 32, 'an empty picture'),
    ('text/extend', 'text', 0xB5DC, 10, ''),
    ('rules/tens', 'table', 0xB6EA, 24, '10000000 to 1'),
    ('work/score', 'work', 0xB918, 4, ''),
    ('text/scores', 'text', 0xB91C, 137, ''),
    ('rules/scores', 'table', 0xB9F6, 77, 'the 11 best at the start: 4 bytes and 3 letters'),
    ('sound/walk', 'table', 0xBABC, 17, 'the pitches of effect 4, and its place'),
    ('sound/effects', 'table', 0xBB24, 12, {'pointers': True}),
    ('rest/tag', 'fill', 0xBB30, 8, 'not used'),
    ('things/sprites', 'font', 0xBB38, 2752, F(2, 16, 86)),
    ('things/masks', 'font', 0xC5F8, 1472, F(2, 16, 46)),
    ('things/scores', 'font', 0xCBB8, 512, F(2, 8, 32)),
    ('rest/ram-test', 'code', 0xCDB8, 63, 'not used: the end of a test program'),
    ('rest/ram-text', 'text', 0xCDF7, 186, 'not used'),
    ('rest/fill2', 'fill', 0xCEB1, 335, 'not used'),
    ('panel/screen', 'screen', 0xD000, 6912, ''),
    ('rest/fill3', 'fill', 0xEB00, 3328, 'not used'),
    ('maze/characters', 'font', 0xF800, 1112, F(1, 8, 139)),
    ('rest/fill4', 'fill', 0xFC58, 936, 'not used'),
]


def main():
    out, at, codes = [], 0x6000, 0
    def item(i, kind, a, n, more):
        it = {'id': i, 'kind': kind, 'file': 'program', 'address': '0x%04X' % a, 'pieces': pieces(PROGRAM, a, n)}
        it.update(more if isinstance(more, dict) else {'note': more} if more else {})
        out.append(it)
    for i, kind, a, n, more in sorted(ITEMS, key=lambda x: x[2]):
        if a < at:
            sys.exit('build.py: %s at %04X starts before %04X' % (i, a, at))
        if a > at:
            item('code/%04X' % at, 'code', at, a - at, '')
        item(i, kind, a, n, more)
        at = a + n
    if at != 0x10000:
        sys.exit('build.py: the last item ends at %04X' % at)
    out.sort(key=lambda i: i['kind'] == 'maze')     # the mazes need the characters
    for i, a, n, k, w in (('music/player', 0xC000, 73, 'code', ''), ('music/rest', 0xC049, 4427, 'table', 'the notes, voices, patterns and the rest of the player')):
        out.append({'id': i, 'kind': k, 'file': 'music', 'address': '0x%04X' % a, 'pieces': pieces(MUSIC, a, n), 'note': w})
    out.append({'id': 'loading/screen', 'kind': 'screen', 'file': 'screen', 'address': '0x4000', 'pieces': pieces(SCREEN, 0x4000, 6912)})
    loader = [('disk/directory', 'table', 0, 2048), ('disk/basic', 'code', 2, 301), ('disk/plus3', 'code', 8, 168),
              ('disk/music-header', 'table', 3, 128), ('disk/program-header', 'table', 9, 128), ('disk/screen-header', 'table', 50, 128)]
    for i, k, block, n in loader:
        parts, s = [], FIRST + block * 2
        while n:
            take = min(512, n)
            parts.append({'file': 1, 'offset': SECTOR(s), 'length': take})
            n, s = n - take, s + 1
        out.append({'id': i, 'kind': k, 'pieces': parts})
    with open('tools/map/map.json', 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in out) + '\n]\n')
    print(len(out), 'items')


main()
