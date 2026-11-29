#!/usr/bin/env python3
"""Checks a composed CDDA tileset folder (co-op Windows package, P1-6).

Usage: check_tileset.py <tileset dir> <expected NAME>

Verifies what the game needs to list and load the tileset: tileset.txt with
the expected NAME, the JSON and sprite sheets it names, every sprite index
inside its sheet, and real sprites for core content (terrain and walls,
furniture, items, creatures, player and NPC characters). It does not render
anything; it catches a broken or incomplete composition before packaging.
"""
import json
import os
import struct
import sys


def png_size(path):
    with open(path, 'rb') as f:
        head = f.read(24)
    if head[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'{path} is not a PNG file')
    return struct.unpack('>II', head[16:24])


def ids_of(entry):
    ids = entry.get('id', [])
    return [ids] if isinstance(ids, str) else list(ids)


def sprite_numbers(value):
    """Yields every sprite index in an fg/bg value (int, list, weighted)."""
    if isinstance(value, int):
        yield value
    elif isinstance(value, list):
        for v in value:
            yield from sprite_numbers(v)
    elif isinstance(value, dict):
        yield from sprite_numbers(value.get('sprite', []))


def main(folder, expected_name):
    problems = []
    meta = {}
    with open(os.path.join(folder, 'tileset.txt'), encoding='utf-8') as f:
        for line in f:
            if ':' in line and not line.lstrip().startswith('#'):
                k, v = line.split(':', 1)
                meta[k.strip()] = v.strip()
    if meta.get('NAME') != expected_name:
        problems.append(f"tileset.txt NAME is {meta.get('NAME')!r}, "
                        f"expected {expected_name!r}")
    config_path = os.path.join(folder, meta.get('JSON', 'tile_config.json'))
    with open(config_path, encoding='utf-8') as f:
        config = json.load(f)
    default_w = config['tile_info'][0]['width']
    default_h = config['tile_info'][0]['height']

    # Sprite sheets: sprite indices are global (sheet after sheet in file
    # order) and an entry may use sprites from any sheet, so every index must
    # lie within the total.
    with_sprites = set()
    used = []
    first = 0
    sheets = 0
    for sheet in config['tiles-new']:
        path = os.path.join(folder, sheet['file'])
        if not os.path.isfile(path):
            problems.append(f"missing sprite sheet {sheet['file']}")
            continue
        w, h = png_size(path)
        sw = sheet.get('sprite_width', default_w)
        sh = sheet.get('sprite_height', default_h)
        count = (w // sw) * (h // sh)
        last = first + count - 1
        sheets += 1
        for entry in sheet.get('tiles', []):
            numbers = list(sprite_numbers(entry.get('fg', [])))
            numbers += list(sprite_numbers(entry.get('bg', [])))
            for addition in entry.get('additional_tiles', []):
                numbers += list(sprite_numbers(addition.get('fg', []))) + \
                    list(sprite_numbers(addition.get('bg', [])))
            used.extend((n, sheet['file'], ids_of(entry)[:1]) for n in numbers)
            if numbers:
                with_sprites.update(ids_of(entry))
        first = last + 1
    for n, sheet_file, entry_id in used:
        if n < 0 or n >= first:
            problems.append(f"{sheet_file}: {entry_id} uses sprite {n}, "
                            f"the tileset has 0..{first - 1}")

    core = {
        'terrain': ['t_floor', 't_dirt', 't_grass'],
        'walls': ['t_wall', 't_wall_wood', 't_brick_wall', 't_concrete_wall'],
        'doors': ['t_door_c', 't_door_o'],
        'furniture': ['f_chair', 'f_table', 'f_bed'],
        'items': ['rock', '2x4', 'water_clean', 'knife_hunting'],
        'creatures': ['mon_zombie', 'mon_dog', 'mon_zombie_dog'],
        'player characters': ['player_male', 'player_female'],
        'NPCs': ['npc_male', 'npc_female'],
    }
    for category, ids in core.items():
        found = [i for i in ids if i in with_sprites]
        status = 'ok' if found else 'MISSING'
        shown = ', '.join(found if found else ids)
        print(f"  {category:18} {status:8} {shown}")
        if not found:
            problems.append(
                f'no sprite for any {category} id ({", ".join(ids)})')

    print(f"{folder}: NAME={meta.get('NAME')} VIEW={meta.get('VIEW')} "
          f"sheets={sheets} sprites={first} "
          f"ids_with_sprites={len(with_sprites)}")
    for p in problems:
        print('PROBLEM:', p)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2]))
