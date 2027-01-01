"""Record the eastern streets in a fresh isolated Mac user directory."""
import argparse
import csv
import json
from pathlib import Path
import runpy

from capture_views import CONTAINER, capture, district_records, gallery

VIEWS = (
    'Road 5 row', 'Tea corner', 'Aftabnagar occupied', 'Aftabnagar open',
    'Aftabnagar lane', 'Aftabnagar gap', 'Aftabnagar return', 'Road 7 row',
    'Rampura', 'Merul Badda', 'Badda', 'Sabujbagh', 'Dakkhingaon', 'Mugda',
    'Maniknagar', 'Nasirabad', 'Dasherkandi', 'Trimohani',
    'Khilgaon approach', 'Khilgaon gate', 'Khilgaon return',
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    parser.add_argument('--weather', choices=('day', 'rain'), default='day')
    parser.add_argument('--mode', choices=('release', 'study', 'original', 'g35'), default='release')
    parser.add_argument('--timing', action='store_true', help='Measure the first eight views without screenshots')
    parser.add_argument('--before', type=Path, help='Matched views.csv from a control run')
    args = parser.parse_args()
    root = args.output
    root.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    tools = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
    build_id = tools['build_id']
    build = build_id()
    series = 'G46' if args.mode == 'g35' else 'G48'
    shots = {f'{series}-{i:02d}': name for i, name in enumerate(VIEWS, 1)}
    flags = [f'-Dhaka{series}', f'-DhakaG1={args.weather}', '-DhakaHideSigns']
    if args.mode == 'original':
        flags.extend(('-DhakaOriginalHomes', '-DhakaOriginalPlots'))
    if args.mode == 'study':
        flags.append('-DhakaEasternStudy')
    if args.timing:
        flags.extend(('-DhakaPilotTiming', '-csvGpuStats', '-csvCaptureFrames=320', '-csvCompression=0'))
    capture(root, 'views', flags, {} if args.timing else shots, args.profile, engine_csv=args.timing)
    labels = district_records(root/'views.log', shots, series)
    with (root/'views.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    for i, row in enumerate(rows, 1):
        if int(row['frame']) != i or int(row['minute']) != (67210 if args.weather == 'rain' else 480):
            raise ValueError(f'Unexpected clock or order in view {i}')
        if (float(row['rain']) >= .7) != (args.weather == 'rain'):
            raise ValueError(f'Unexpected rain in view {i}')
    if args.before:
        with args.before.open() as stream:
            if rows != list(csv.DictReader(stream)):
                raise ValueError('Camera, clock, weather or traffic differs from the control')
    if args.timing:
        pilot = runpy.run_path(str(Path(__file__).with_name('capture-g47.py')))
        checks = dict(enumerate(VIEWS[:8], 1))
        data = pilot['read_profile'](root/'engine.csv', tools['G1']['percentiles'], checks=checks)
        (root/'timing.json').write_text(json.dumps(data, indent=2) + '\n')
    else:
        gallery(root, [('Eastern homes', 'views', shots)], labels, args.profile, args.mode)
    if build_id() != build:
        raise ValueError('Package changed during capture')
    (root/'build.json').write_text(json.dumps(build, indent=2) + '\n')


if __name__ == '__main__':
    main()
