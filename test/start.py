#!/usr/bin/env python3
"""Layer 2 after the start-up against the original's loading screen.

    test/start.py RUN_FOLDER       the folder with dump-start-ram.bin and dump-start-pal.bin

Without a mask, each pixel must have the Spectrum colour of the original. With
one, it must have the index of art/loading/screen.png."""
import sys
run = sys.argv[1]
disk = open('original/Pac-Mania.dsk', 'rb').read()
scr = disk[59520:59520 + 3968] + disk[63744:63744 + 2944]
ram = open(run + '/dump-start-ram.bin', 'rb').read()
pal = open(run + '/dump-start-pal.bin', 'rb').read()
import os
if os.path.exists('gfx/masks/loading/screen.msk'):
    from PIL import Image
    want = Image.open('art/loading/screen.png').tobytes()
    bad = sum(a != b for a, b in zip(want, ram))
else:
    bad = 0
    seen = {}
    for y in range(192):
        for x in range(256):
            v = scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1
            a = scr[6144 + (y >> 3) * 32 + (x >> 3)]
            c = (a & 7 if v else a >> 3 & 7, a >> 6 & 1)
            p = pal[2 * ram[y * 256 + x]]
            on = [p != 0xE7 and p >> 2 & 7, p >> 5, p & 3]    # G R B. 0xE7 is magenta: 0xE3 is transparent
            bad += [bool(n) for n in on] != [bool(c[0] & 4), bool(c[0] & 2), bool(c[0] & 1)]
            seen.setdefault((c[0], c[1] if c[0] else 0), set()).add(p)
    bad += sum(len(s) > 1 for s in seen.values())
print('start: %d pixels differ' % bad)
sys.exit(bool(bad))
