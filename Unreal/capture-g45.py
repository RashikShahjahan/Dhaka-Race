"""Compare Shital's corner at four times and inspect rain from the street."""
import argparse
import csv
from pathlib import Path
import re
import shutil

from capture_views import CONTAINER, capture, district_records, gallery

VIEWS = {
    'G45-01': 'Tea corner',
    'G45-02': 'Tea corner',
    'G45-03': 'Tea corner',
    'G45-04': 'Tea corner',
    'G45-05': 'Tea corner',
    'G45-06': 'Repairs',
    'G45-07': 'At the turn',
    'G45-08': 'Road 5 stop',
    'G45-09': 'Shital left shoulder',
    'G45-10': 'Shital right shoulder',
    'G45-11': 'Dasherkandi after closing',
}
CAPTIONS = dict(zip(VIEWS, (
    'Shital at opening', 'Shital at sunset', 'Shital after closing',
    'Shital in monsoon', 'Shital at 08:00', 'Road 5 repairs in rain',
    'From Johnson Road into the lane', 'Waiting on Road 5 in rain',
    'Guide prompt from the left shoulder', 'Guide prompt from the right shoulder',
    'Dasherkandi lunch counter after closing',
), strict=True))


def weather_records(folder):
    log = folder / 'weather.log'
    labels = district_records(log, VIEWS, 'G45')
    with log.with_suffix('.csv').open() as stream:
        cameras = list(csv.DictReader(stream))
    fixed = ('x', 'y', 'z', 'fx', 'fy', 'fz')
    poses = {tuple(row[k] for k in fixed) for row in cameras[:5]}
    if len(poses) != 1:
        raise ValueError('Shital corner camera moved')
    pattern = r'G45 view (\d+) open (\d+) power ([\d.]+) shutters (\d+) drips (\d+) umbrellas (\d+) guide (\d+)'
    rows = [(int(i), int(o), float(power), int(s), int(d), int(u), int(g))
            for i, o, power, s, d, u, g in re.findall(pattern, log.read_text(errors='replace'))]
    if [row[0] for row in rows] != list(range(1, len(VIEWS) + 1)):
        raise ValueError('Missing or duplicate weather records')
    for (number, service, power, shutters, drips, umbrellas, guide), camera in zip(rows, cameras, strict=True):
        rain = float(camera['rain'])
        wet = number == 4 or 6 <= number <= 10
        closed = number in (3, 11)
        if (rain < .65 if wet else rain > .12) or service != int(not closed) or power != float(not closed):
            raise ValueError(f'Unexpected weather or shop clock in view {number}')
        expected_shutters = 2 if number == 3 else int(number == 11)
        if shutters != expected_shutters or (number == 4 and drips != 3):
            raise ValueError(f'Unexpected shutter or runoff in view {number}')
        if number in (9, 10) and (not guide or not umbrellas):
            raise ValueError(f'Missing rainy guide prompt in view {number}')
    with (folder / 'details.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('view service power shutters drips umbrellas guide'.split())
        writer.writerows(rows)
    return labels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if shutil.disk_usage(args.output.parent).free < 960 * 2**20:
        raise SystemExit('G45 capture needs 960 MiB of free space')
    args.output.mkdir()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    capture(args.output, 'weather', ['-DhakaG45'], VIEWS, args.profile)
    labels = weather_records(args.output)
    gallery(args.output, [('Time and weather', 'weather', CAPTIONS)], labels, args.profile, 'Weather on Road 5')


if __name__ == '__main__':
    main()
