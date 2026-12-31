"""Refresh the G34 playtest from matching capture-g15.py runs."""
import argparse
import csv
from pathlib import Path
import runpy
import subprocess

from capture_views import ROOT, verify_cameras

SHOTS = runpy.run_path(str(ROOT / 'capture-g15.py'))['SHOTS']


def records(folder):
    verify_cameras(folder)
    result = []
    for condition in ('day', 'rain'):
        with (folder / condition / f'{condition}.csv').open() as stream:
            rows = sorted(csv.DictReader(stream), key=lambda row: int(row['frame']))
        if len(rows) != len(SHOTS):
            raise ValueError(f'Incomplete {condition} capture in {folder}')
        for i, (row, area) in enumerate(zip(rows, SHOTS.values()), 1):
            if int(row['frame']) != i or row['district'] != area or int(row['traffic']) <= 0:
                raise ValueError(f'Invalid {condition} view {i} in {folder}')
            # Each area appears once in each condition, as in the G15 test.
            show = (condition == 'day') == (i % 4 in (0, 1))
            result.append(dict(condition=condition, playtest=show, **row))
    return result


def compare(before, after, m4):
    rows = records(before)
    for folder in (after, m4):
        for a, b in zip(rows, records(folder)):
            if a != b:
                raise ValueError(f"Unmatched {a['condition']} view {a['frame']} in {folder}")
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('before', 'after', 'm4'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    rows = compare(args.before, args.after, args.m4)
    out = ROOT.parent / 'docs/g34'
    for row in rows:
        if row['playtest']:
            frame = int(row['frame'])
            for name, folder in [('before', args.before), ('after', args.after)]:
                src = folder / row['condition'] / f'G15-{frame:02d}.png'
                subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', str(src), '-q:v', '2',
                                '-pix_fmt', 'yuvj444p', str(out / f'{name}-{frame}.jpg')], check=True)
    with (out / 'cameras.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, list(rows[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    print(out / 'index.html')


if __name__ == '__main__':
    main()
