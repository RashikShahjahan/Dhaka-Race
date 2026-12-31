"""Compare the pavement across closing time and inspect four districts at night."""
import argparse
import csv
from pathlib import Path
import re
import tempfile

from capture_views import CONTAINER, ROOT, capture, district_records, gallery

VIEWS = ('Road 5 awning', 'Old Dhaka market') * 3 + (
    'Road 5', 'Hatirjheel', 'Gulshan lamps', 'Old Dhaka evening')
SHOTS = {f'G31-{i:02d}': name for i, name in enumerate(VIEWS, 1)}
MINUTES = (1310, 1315, 1319, 1220, 1220)


def night_records(log):
    records = district_records(log, SHOTS, 'G31')
    samples = re.findall(r'G31 view (\d+) open (\d+) power ([.\d]+)', log.read_text(errors='replace'))
    if [int(n) for n, _, _ in samples] != list(range(1, len(VIEWS) + 1)):
        raise ValueError(f'Incomplete closing sequence in {log}')
    poses = {}
    with log.with_suffix('.csv').open() as stream:
        for row, (n, serving, power) in zip(csv.DictReader(stream), samples):
            i = int(n) - 1
            key = f'G31-{n.zfill(2)}'
            pose = tuple(row[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz'))
            if (int(row['frame']) != i + 1 or int(row['minute']) != MINUTES[i//2] or
                    poses.setdefault(row['district'], pose) != pose or
                    bool(int(serving)) != (i < 2 or i >= 6) or
                    float(power) != (1, .5, 0, 1, 1)[i//2]):
                raise ValueError(f'Unexpected clock, camera or shop lighting for {key}')
            records[key] += f' · shop power {float(power):.0%}'
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G31'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    capture(out, 'night', ['-DhakaG31'], SHOTS, args.profile)
    records = night_records(out / 'night.log')
    groups = [(title, 'night', dict(list(SHOTS.items())[start:end]))
              for title, start, end in [('Last sale', 0, 2), ('Half power', 2, 4),
                                        ('Closed', 4, 6), ('Street lamps and traffic', 6, 10)]]
    gallery(out, groups, records, args.profile, 'After dark')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
