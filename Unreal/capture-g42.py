"""Identify five trades before reading. Check their signs, light and Road 5 service."""
import argparse
import csv
import json
import runpy
from pathlib import Path

from capture_views import ROOT, CONTAINER, capture, district_records, gallery

VIEWS = [*'ABCDE', *(f'{letter} detail' for letter in 'ABCDE'), 'Road 5', 'Counter', 'Right face', 'Left face']
SHOTS = {f'G42-{i:02d}': title for i, title in enumerate(VIEWS, 1)}


def review(root, profile):
    benchmark = runpy.run_path(str(ROOT / 'capture-g19.py'))
    root.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    build = benchmark['build_id']()
    groups, records = [], {}
    for name, minute in [('Blind', 480), ('Day', 480), ('Rain', 67210), ('Night', 1120), ('Crowd', 480)]:
        folder = root / name
        folder.mkdir()
        flags = ['-DhakaG42', '-DhakaG1=' + ('day' if name in ('Blind', 'Crowd') else name.lower())]
        if name == 'Blind':
            flags.append('-DhakaHideSigns')
        if name == 'Crowd':
            flags.append('-DhakaShopCrowd')
        capture(folder, name, flags, SHOTS, profile)
        labels = district_records(folder / f'{name}.log', SHOTS, 'G42')
        with (folder / f'{name}.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        if any(int(r['minute']) != minute or (float(r['rain']) >= .7) != (name == 'Rain') for r in rows):
            raise ValueError(f'Unexpected clock or weather in {name}')
        poses = [tuple(r[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz')) for r in rows]
        if name == 'Blind':
            original, cameras = rows, poses
        elif poses != cameras or (name == 'Day' and original != rows):
            raise ValueError(f'Camera or matched traffic changed in {name}')
        groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in SHOTS.items()}))
        records.update({f'{name}/{k}': v for k, v in labels.items()})
    if benchmark['build_id']() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')
    gallery(root, groups, records, profile, 'Shop life and Bangla')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    args = parser.parse_args()
    review(args.output, args.profile)
