"""Photograph the four G15 streets without the HUD in daylight and rain."""
import argparse
import csv
from pathlib import Path
import tempfile

from capture_views import CONTAINER, ROOT, capture, district_records, gallery


AREAS = ('Banasree', 'Old Dhaka', 'Gulshan', 'Hatirjheel')
SHOTS = {f'G15-{2*i+j:02d}': area for i, area in enumerate(AREAS) for j in (1, 2)}


def verify_cameras(out):
    poses = {}
    for condition, minute, rain in [('day', 431, 0), ('rain', 67149, 1)]:
        with (out / condition / f'{condition}.csv').open() as stream:
            for row in csv.DictReader(stream):
                key = row['frame']
                pose = tuple(row[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz'))
                if (int(row['minute']) != minute or float(row['rain']) != rain or
                        poses.setdefault(key, pose) != pose):
                    raise ValueError(f'Unexpected weather, time or camera for {condition} view {key}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and camera records')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G15'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups, records = [], {}
    for condition, title in [('day', 'Daylight'), ('rain', 'Monsoon')]:
        folder = out / condition
        folder.mkdir()
        capture(folder, condition, ['-DhakaG15', f'-DhakaG1={condition}'], SHOTS, args.profile)
        rows = district_records(folder / f'{condition}.log', SHOTS)
        records.update({f'{condition}/{shot}': row for shot, row in rows.items()})
        groups.append((title, f'{condition}/{condition}', {f'{condition}/{s}': c for s, c in SHOTS.items()}))
    verify_cameras(out)
    gallery(out, groups, records, args.profile, 'Neighbourhood identity')
    # Match the checked-in playtest. Use each camera once and balance
    # both weather conditions across all four districts.
    test = (ROOT.parent / 'docs/g15.html').read_text()
    for i, shot in enumerate(SHOTS):
        condition = 'day' if i % 4 in (0, 3) else 'rain'
        test = test.replace(shot.lower()+'.jpg', f'{condition}/{shot}.png')
    (out / 'playtest.html').write_text(test)
    print(out.resolve() / 'playtest.html')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
