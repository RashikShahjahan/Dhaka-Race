"""Inspect vehicles on Road 5, then visit the scheduled stops, stands and parked cycles."""
import argparse
import csv
import json
import runpy
from pathlib import Path

from capture_views import ROOT, CONTAINER, capture, district_records, gallery

VIEWS = [
    'Jade hood', 'Plum hood', 'River hood', 'Brass uprights',
    'Coral rails', 'Blue lattice', 'Cartons', 'Canvas',
    'Outbound', 'Return', 'Repairs', 'Road 5 stop',
    'On the avenue', 'Aftabnagar', 'Old Dhaka carrier', 'Road 5 bundle',
    'Hatirjheel basket', 'Gulshan stand', 'Banasree parking', 'Household car',
    'At the terminal', 'Gulshan approach', 'From the kerb', 'Board and steps', 'Bus front',
]
SHOTS = {f'G43-{i:02d}': title for i, title in enumerate(VIEWS, 1)}


def review(root, profile):
    benchmark = runpy.run_path(str(ROOT / 'capture-g19.py'))
    root.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    build = benchmark['build_id']()
    groups, records = [], {}
    for name, minute in [('Day', 480), ('Rain', 67210)]:
        folder = root / name
        folder.mkdir()
        flags = ['-DhakaG43', '-DhakaG1=' + name.lower()]
        capture(folder, name, flags, SHOTS, profile)
        labels = district_records(folder / f'{name}.log', SHOTS, 'G43')
        with (folder / f'{name}.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        if any(int(r['minute']) != minute or (float(r['rain']) >= .7) != (name == 'Rain') for r in rows):
            raise ValueError(f'Unexpected clock or weather in {name}')
        poses = [tuple(r[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz')) for r in rows]
        if name == 'Day':
            cameras = poses
        elif poses != cameras:
            raise ValueError(f'Camera changed in {name}')
        groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in SHOTS.items()}))
        records.update({f'{name}/{k}': v for k, v in labels.items()})
    if benchmark['build_id']() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')
    gallery(root, groups, records, profile, 'Vehicles and stops')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    args = parser.parse_args()
    review(args.output, args.profile)
