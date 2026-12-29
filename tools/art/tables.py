#!/usr/bin/env python3
"""Writes gfx/pictures.json from tools/map/map.json.

It stops when the map and the region do not agree about where an item is."""
import json, sys

FIRST, PAGE = 0x6000, 48


def main():
    items = {i['id']: i for i in json.load(open('tools/map/map.json'))}
    program = sorted((i for i in items.values() if i.get('file') == 'program'), key=lambda i: int(i['address'], 16))
    whole, at = [], FIRST
    for i in program:
        if int(i['address'], 16) != at:
            sys.exit('tables.py: a hole before ' + i['id'])
        for p in i['pieces']:
            if whole and whole[-1]['offset'] + whole[-1]['length'] == p['offset']:
                whole[-1]['length'] += p['length']
            else:
                whole.append(dict(p))
            at += p['length']
    def pic(name, item, sets, skip=0, kind='font', **more):
        return {'id': name, 'region': 'program', 'address': '0x%04X' % (int(items[item]['address'], 16) + skip),
                'kind': kind, **more, 'sets': sets}
    pictures = [
        # one picture has 8192 pixels at most
        pic('things/00', 'things/sprites', ['things'], width_bytes=2, height=16, count=32),
        pic('things/20', 'things/sprites', ['things'], 32 * 32, width_bytes=2, height=16, count=32),
        pic('things/40', 'things/sprites', ['things'], 64 * 32, width_bytes=2, height=16, count=22),
        pic('things/points', 'things/scores', ['things'], width_bytes=2, height=8, count=16),
        pic('text/font', 'text/font', ['common'], width_bytes=1, height=8, count=62),
        pic('maze/00', 'maze/characters', ['maze'], width_bytes=1, height=8, count=128),
        pic('maze/80', 'maze/characters', ['maze'], 128 * 8, width_bytes=1, height=8, count=11),
        pic('panel/screen', 'panel/screen', ['common'], kind='screen'),
    ]
    data = [{'id': i['id'].replace('/', '_').replace('-', '_'), 'region': 'program', 'address': i['address'],
             'length': sum(p['length'] for p in i['pieces'])}
            for i in program if i['kind'] in ('table', 'text', 'maze') and not i['id'].startswith('rest/')]
    music = [p for i in ('music/player', 'music/rest') for p in items[i]['pieces']]
    out = {
        'regions': [{'name': 'program', 'page': PAGE, 'first': '0x6000', 'pieces': whole},
                    {'name': 'music', 'page': 53, 'first': '0xC000', 'pieces': music}],
        'groups': [
            {'name': 'panel', 'region': 'program', 'page': 64, 'pages': 6, 'pictures': ['panel']},
            {'name': 'main', 'region': 'program', 'page': 54, 'pages': 6, 'pictures': ['things', 'text', 'maze']},
            {'name': 'music', 'region': 'music', 'page': 60, 'pages': 0, 'pictures': []}],
        'sets': [{'name': 'common', 'first': 0, 'count': 128}, {'name': 'things', 'first': 0, 'count': 256}]
                + [{'name': 'maze', 'first': 128, 'count': 64}],
        'pictures': pictures,
        'data': data}
    with open('gfx/pictures.json', 'w') as f:
        json.dump(out, f, indent=1)
        f.write('\n')


if __name__ == '__main__':
    main()
