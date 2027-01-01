"""Capture one profile and weather for the Dhaka pilot comparisons."""
import argparse
import csv
import json
from pathlib import Path
import re
import runpy
import shutil

from capture_views import CONTAINER, capture, district_records, gallery

VIEWS = (
    'Road 5 row', 'Tea corner', 'Johnson Road', 'At the turn',
    'Into the lane', 'Back to Johnson', 'Mirpur junction', 'Mirpur 11 lane',
    'New Market', 'Karwan Bazar', 'Motijheel front', 'Motijheel back',
    'Aftabnagar occupied', 'Aftabnagar open', 'Gulshan', 'Hatirjheel',
)
SHOTS = {f'G46-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='New directory for the raw captures')
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    parser.add_argument('--weather', choices=('day', 'rain'), default='day')
    parser.add_argument('--lettering', action='store_true', help='Include the game lettering as a control')
    parser.add_argument('--original', action='store_true', help='Use the original Karwan Bazar window')
    args = parser.parse_args()
    root = args.output
    root.parent.mkdir(parents=True, exist_ok=True)
    if shutil.disk_usage(root.parent).free < 960 * 2**20:
        raise SystemExit('G46 capture needs 960 MiB of free space')
    root.mkdir()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    build_id = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))['build_id']
    build = build_id()
    flags = ['-DhakaG46', f'-DhakaG1={args.weather}']
    if not args.lettering:
        flags.append('-DhakaHideSigns')
    if args.original:
        flags.append('-DhakaOriginalPilot')
    capture(root, 'pilot', flags, SHOTS, args.profile)
    log = root / 'pilot.log'
    labels = district_records(log, SHOTS, 'G46')
    records = re.findall(r'G46 view (\d+) people (\d+) loading (\d+) area ([^\r\n]+)',
                         log.read_text(errors='replace'))
    if [int(i) for i, _, _, _ in records] != list(range(1, len(VIEWS) + 1)):
        raise ValueError('Missing or duplicate pilot records')
    with log.with_suffix('.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    for index, (row, record) in enumerate(zip(rows, records, strict=True), 1):
        minute = 67210 if args.weather == 'rain' else 805 if index in (9, 10) else 480
        if int(row['frame']) != index or int(row['minute']) != minute:
            raise ValueError(f'Unexpected order or clock in view {index}')
        if (float(row['rain']) >= .7) != (args.weather == 'rain'):
            raise ValueError(f'Unexpected weather in view {index}')
        if int(record[2]) != int(index == 10 and not args.original):
            raise ValueError(f'Unexpected loading-bay treatment in view {index}')
    with (root / 'details.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(('view', 'scene_people', 'loading', 'map_area'))
        writer.writerows(records)
    gallery(root, [('Pilot comparisons', 'pilot', SHOTS)], labels, args.profile, 'Street rules')
    if build_id() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')


if __name__ == '__main__':
    main()
