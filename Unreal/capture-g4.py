"""Inspect the packaged building kit, district streets, lighting and Local guide."""
import argparse
import csv
import math
from pathlib import Path
import re
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery


DISTRICTS = ('Old Dhaka', 'Gulshan', 'Mirpur', 'Dhanmondi', 'Sadarghat', 'Banasree', 'Hatirjheel')
VIEWS = {36: 'Close-up', 46: 'Street', 76: 'Across the road', 106: 'Roofline'}
GUIDE = {21: 'Local guide', 46: 'Banasree', 86: 'Rampura', 126: 'Old Dhaka',
         166: 'Old Dhaka after closing'}


def district_records(log):
    rows = {}
    cameras = []
    pattern = (r'District (.+?) frame (\d+) minute (\d+) rain ([\d.]+) traffic (\d+) '
               r'eye ([-\d. ]+) forward ([-\d. ]+)')
    for name, frame, minute, rain, traffic, eye, direction in re.findall(pattern, log.read_text(errors='replace')):
        point = [float(v) for v in (eye + ' ' + direction).split()]
        if len(point) != 6 or not math.isclose(math.hypot(*point[3:]), 1, abs_tol=.0001):
            raise ValueError(f'Invalid camera for {name} in {log}')
        key = f'District-{DISTRICTS.index(name)}-{frame}'
        if key in rows:
            raise ValueError(f'Duplicate camera for {name} frame {frame}')
        cameras.append([name, frame, minute, rain, traffic, *point])
        rows[key] = f'{int(minute)//60:02d}:{int(minute)%60:02d} · rain {rain} · {traffic} vehicles'
    with log.with_suffix('.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('district frame minute rain traffic x y z fx fy fz'.split())
        writer.writerows(cameras)
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and game logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G4'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups = [
        ('Districts', 'District', {f'District-{i}-{frame}': f'{name} · {view}'
                                   for i, name in enumerate(DISTRICTS) for frame, view in VIEWS.items()}),
        ('Storefronts', 'Facade', {f'Facade-{i:02d}': f'Shop {i}' for i in range(1, 17)}),
        ('Local guide', 'LocalGuide', {f'LocalGuide-{i:03d}': name for i, name in GUIDE.items()}),
        ('Lighting', 'Lighting', {f'Lighting-{i:03d}': f'Frame {i}' for i in range(59, 330, 30)})]
    for _, name, shots in groups:
        flags = ['-DhakaCreatorSmoke', '-DhakaLocalGuide'] if name == 'LocalGuide' else [f'-Dhaka{name}Smoke']
        capture(out, name, flags, shots, args.profile)
    records = district_records(out / 'District.log')
    if records.keys() != groups[0][2].keys():
        raise ValueError('Missing district camera data')
    gallery(out, groups, records, args.profile, 'Architecture')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
