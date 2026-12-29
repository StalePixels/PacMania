#!/usr/bin/env python3
"""files.py FOLDER: writes the three files of the original disk there, for the tests."""
import json, sys
disk = open('original/Pac-Mania.dsk', 'rb').read()
items = json.load(open('tools/map/map.json'))
for name in ('screen', 'program', 'music'):
    parts = sorted((i for i in items if i.get('file') == name), key=lambda i: int(i['address'], 16))
    with open('%s/%s.bin' % (sys.argv[1], name.upper()), 'wb') as f:
        for i in parts:
            for p in i['pieces']:
                f.write(disk[p['offset']:p['offset'] + p['length']])
