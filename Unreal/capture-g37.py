"""Compare the Johnson Road turn with and without the market kit and lettering."""
import argparse
import csv
import json
import math
from pathlib import Path
import runpy

from capture_views import capture, district_records, gallery

G19 = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
VIEWS = ('Johnson Road', 'At the turn', 'Into the lane', 'North shops', 'South shops',
         'Back to Johnson', 'Corner return', 'Road 5 row', 'Johnson left', 'Johnson right',
         'North left', 'North right', 'South left', 'South right')
SHOTS = {f'G37-{i:02d}': label for i, label in enumerate(VIEWS, 1)}
PASSES = {'Original': ['-DhakaOriginalMarket', '-DhakaHideSigns'],
          'Unlettered': ['-DhakaHideSigns'], 'Market': [], 'Rain': ['-DhakaG1=rain']}


def verify(rows, wet):
    for row in rows:
        if int(row['minute']) != (67210 if wet else 480) or (float(row['rain']) >= .7) != wet:
            raise ValueError('Unexpected weather or clock')
    for left, right in zip(rows[8::2], rows[9::2]):
        # The shoulder boom can pull in, but must move across the avatar.
        dx, dz = (float(right[k])-float(left[k]) for k in ('x', 'z'))
        if math.hypot(dx, dz) < .04 or dx*float(left['fz'])-dz*float(left['fx']) <= 0:
            raise ValueError(f"Check shoulder positions at {left['district']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=G19['G1']['PROFILES'], default='High')
    parser.add_argument('--only', choices=PASSES)
    args = parser.parse_args()
    root = args.output
    root.mkdir(parents=True)
    build = G19['build_id']()
    groups, records = [], {}
    reference = None
    for name, flags in PASSES.items():
        if args.only and args.only != name:
            continue
        folder = root / name
        folder.mkdir()
        capture(folder, name, ['-DhakaG37', *flags], SHOTS, args.profile)
        labels = district_records(folder / f'{name}.log', SHOTS, 'G37')
        with (folder / f'{name}.csv').open() as f:
            rows = list(csv.DictReader(f))
        verify(rows, name == 'Rain')
        if name != 'Rain':
            if reference is not None and rows != reference:
                raise ValueError(f'Camera, time, weather or traffic changed in {name}')
            reference = rows
        groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in SHOTS.items()}))
        records.update({f'{name}/{k}': v for k, v in labels.items()})
    gallery(root, groups, records, args.profile, 'Shankhari Bazar and Johnson Road')
    if G19['build_id']() != build:
        raise ValueError('Package changed during recording')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')


if __name__ == '__main__':
    main()
