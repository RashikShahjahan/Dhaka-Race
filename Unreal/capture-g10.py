"""Photograph both Local guide counters in every district of the packaged game."""
import argparse
import csv
from html import escape
import json
import math
from pathlib import Path
import re
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery


def service_records(log, names, minute):
    pattern = (r'G10 (.+?) minute (\d+) actors (\d+) rain ([\d.]+) traffic (\d+) '
               r'eye ([-\d. ]+) forward ([-\d. ]+)')
    rows = re.findall(pattern, log.read_text(errors='replace'))
    if [row[0] for row in rows] != names:
        raise ValueError(f'Missing or out-of-order district in {log}')
    records = {}
    cameras = []
    for i, (name, clock, actors, rain, traffic, eye, direction) in enumerate(rows):
        point = [float(v) for v in (eye + ' ' + direction).split()]
        if (int(clock) != minute or len(point) != 6 or
                not math.isclose(math.hypot(*point[3:]), 1, abs_tol=.0001)):
            raise ValueError(f'Invalid view for {name} in {log}')
        shot = f'{log.stem}-{i:03d}'
        records[shot] = (f'{minute//60:02d}:{minute%60:02d} · {actors}/2 at counter · '
                         f'rain {rain} · {traffic} vehicles')
        if actors != '2':
            raise ValueError(f'Expected both people at {name} ({shot}), found {actors} in {log}')
        cameras.append([shot, name, clock, actors, rain, traffic, *point])
    with log.with_suffix('.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('shot district minute actors rain traffic x y z fx fy fz'.split())
        writer.writerows(cameras)
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='M4')
    parser.add_argument('--opposite', action='store_true', help='Repeat the tea pass from the other shoulder')
    parser.add_argument('--output', type=Path, help='New directory for the gallery, camera records and logs')
    args = parser.parse_args()
    places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
    names = [place['name'] for place in places if place['kind'] == 'district']
    if len(names) != 150:
        raise ValueError(f'Expected 150 districts in the city archive, found {len(names)}')
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G10'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile + '-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups, records = [], {}
    passes = [('Tea', 480, []), ('Kitchen', 810, ['-DhakaKitchens'])]
    if args.opposite:
        passes = [('Tea', 480, ['-DhakaOpposite'])]
    for service, minute, flags in passes:
        shots = {f'{service}-{i:03d}': escape(name) for i, name in enumerate(names)}
        capture(out, service, ['-DhakaG10', *flags], shots, args.profile)
        records.update(service_records(out / f'{service}.log', names, minute))
        groups.append((service, service, shots))
        gallery(out, groups, records, args.profile, 'Local guide · Opposite shoulder' if args.opposite else 'Local guide')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
