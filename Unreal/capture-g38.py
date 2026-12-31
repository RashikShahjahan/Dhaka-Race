"""Compare Road 5 entrance surfaces at matching daylight and monsoon cameras."""
import argparse
import csv
import json
from pathlib import Path
import runpy

from capture_views import capture, district_records, gallery

G19 = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
VIEWS = ('Gate west', 'Gate east', 'Gate step', 'Drain join', 'Screened stair', 'Planted shoulder',
         'Tea approach', 'Tea return', 'Walk east', 'Walk west', 'Cross to tea', 'Cross home',
         'Ramp contact', 'Lid contact', 'Brick contact')
SHOTS = {f'G38-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=G19['G1']['PROFILES'], default='High')
    args = parser.parse_args()
    root = args.output
    root.mkdir(parents=True)
    build = G19['build_id']()
    groups, records = [], {}
    for light, minute in [('Day', 480), ('Rain', 67210)]:
        reference = None
        for original in (True, False):
            name = ('Original' if original else '') + light
            folder = root / name
            folder.mkdir()
            flags = ['-DhakaG38', f'-DhakaG1={light.lower()}']
            if original:
                flags.append('-DhakaOriginalEdges')
            capture(folder, name, flags, SHOTS, args.profile)
            labels = district_records(folder / f'{name}.log', SHOTS, 'G38')
            with (folder / f'{name}.csv').open() as f:
                rows = list(csv.DictReader(f))
            for row in rows:
                if int(row['minute']) != minute or (float(row['rain']) >= .7) != (light == 'Rain'):
                    raise ValueError(f'Unexpected clock or weather in {name}')
            if not original and rows != reference:
                raise ValueError(f'Camera, clock, weather or traffic changed in {name}')
            reference = rows
            groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in SHOTS.items()}))
            records.update({f'{name}/{k}': v for k, v in labels.items()})
    gallery(root, groups, records, args.profile, 'Road 5 entrances')
    if G19['build_id']() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')


if __name__ == '__main__':
    main()
