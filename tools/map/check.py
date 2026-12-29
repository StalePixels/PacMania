#!/usr/bin/env python3
"""Checks tools/map/map.json against the player's original file.

It decodes every item, writes the pictures and texts to build/map/out/, follows
the pointers in the tables, and lists the bytes of the file that are in no item.
Run it from the project folder: tools/map/check.py"""
import json, os, struct, sys, zlib

ORIGINAL = 'original/Pac-Mania.dsk'
OUT = 'build/map/out'
FILES = {'screen': (0x4000, [(59520, 3968), (63744, 2944)]),
         'program': (0x6000, None), 'music': (0xC000, None)}


def fail(text):
    sys.exit('check.py: ' + text)


def png(name, w, h, rows):
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    body = b''.join(b'\0' + bytes(r) for r in rows)
    path = os.path.join(OUT, name.replace('/', '-') + '.png')
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(body)) + chunk(b'IEND', b''))


def main():
    disk = open(ORIGINAL, 'rb').read()
    items = json.load(open('tools/map/map.json'))
    os.makedirs(OUT, exist_ok=True)
    seen = bytearray(len(disk))
    by_id, errors = {}, 0
    for it in items:
        if it['id'] in by_id:
            fail('two items are ' + it['id'])
        by_id[it['id']] = it
        data = b''
        for p in it['pieces']:
            a, n = p['offset'], p['length']
            if a < 0 or a + n > len(disk):
                fail(it['id'] + ' is outside the file')
            for i in range(a, a + n):
                if seen[i]:
                    fail('%s starts inside another item, at %d' % (it['id'], i))
                seen[i] = 1
            data += disk[a:a + n]
        it['data'] = data
        k = it['kind']
        if k in ('bitmap', 'font'):
            w, h, count = it['width_bytes'], it['height'], it.get('count', 1)
            if w * h * count != len(data):
                fail(it['id'] + ' has the wrong length')
            cols = min(count, 16)
            sheet = [bytearray(b'\x50' * (cols * (w * 8 + 1))) for _ in range((count + cols - 1) // cols * (h + 1))]
            for n in range(count):
                for y in range(h):
                    for b in range(w):
                        v = data[(n * h + y) * w + b]
                        for x in range(8):
                            sheet[n // cols * (h + 1) + y][n % cols * (w * 8 + 1) + b * 8 + x] = 255 if v >> (7 - x) & 1 else 0
            png(it['id'], len(sheet[0]), len(sheet), sheet)
        elif k == 'screen':
            rows = [[255 if data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1 else 0
                     for x in range(256)] for y in range(192)]
            png(it['id'], 256, 192, rows)
        elif k == 'text':
            if data[-1]:
                fail(it['id'] + ' has no end')
            with open(os.path.join(OUT, it['id'].replace('/', '-') + '.txt'), 'w') as f:
                f.write(data.decode('latin1').replace('\r', '\n').replace('\0', '\n----\n'))
        elif k == 'maze':
            blocks = by_id[it['blocks']]['data']
            if max(data) * 8 + 8 != len(blocks):
                fail('%s: the map uses blocks to %d, and there are %d' % (it['id'], max(data), len(blocks) // 8))
            maze_png(it, data, blocks, by_id['maze/characters']['data'])
    # pointers
    starts = {int(i['address'], 16): i['id'] for i in items if 'address' in i and i.get('file') == 'program'}
    for it in items:
        if it.get('pointers'):
            for n in range(0, len(it['data']), 2):
                a = it['data'][n] | it['data'][n + 1] << 8
                if not any(s <= a < s + len(by_id[i]['data']) for s, i in starts.items()):
                    fail('%s points to %04X, which is in no item' % (it['id'], a))
    # what is left
    left, at = [], 0
    while at < len(disk):
        if seen[at]:
            at += 1
            continue
        end = at
        while end < len(disk) and not seen[end]:
            end += 1
        left.append((at, end - at, len(set(disk[at:end]))))
        at = end
    print('%d items, no error' % len(items))
    for a, n, d in left:
        print('  in no item: %d:%d, %s' % (a, n, 'one value' if d == 1 else '%d values' % d))


def maze_png(it, data, blocks, chars):
    cells = b''.join(blocks[b * 8:b * 8 + 8] for b in data).ljust(4096, b'\0')
    world = bytearray(4096)
    for y in range(64):
        for x in range(64):
            world[y * 64 + (x + ((255 - y) >> 1)) % 64] = cells[y * 64 + x]
    rows = [[0] * 512 for _ in range(512)]
    for y in range(64):
        for x in range(64):
            c = world[y * 64 + x]
            if c == it['floor'] or c == 0xFD:        # 0xFD: empty, but not open to all
                continue
            for r in range(8):
                for b in range(8):
                    rows[y * 8 + r][x * 8 + b] = 255 if chars[c * 8 + r] >> (7 - b) & 1 else 0
    png(it['id'], 512, 512, rows)


if __name__ == '__main__':
    main()
