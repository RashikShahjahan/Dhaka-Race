"""Check a named resident from street distance to the two matched mesh close-ups."""
import argparse
from pathlib import Path
import re

from capture_views import CONTAINER, capture, gallery


SHOTS = {f'Resident-{i:02d}': label for i, label in enumerate((
    'Across the street', 'Approaching', 'Nearby', 'Full height',
    'Distant mesh at portrait scale', 'Detailed mesh at portrait scale'))}


def resident_records(log):
    rows = re.findall(r'Dhaka G26 shot (\d+) resident (\d+) design (\d+) pixels ([\d.]+) '
                      r'detail ([\d.]+) LOD (\d+)', log.read_text(errors='replace'))
    if ([int(r[0]) for r in rows] != list(range(len(SHOTS))) or
            len({r[1:3] for r in rows}) != 1 or [r[-1] for r in rows] != list('000021')):
        raise ValueError(f'Check resident identity and mesh selection in {log}')
    pixels = [float(r[3]) for r in rows]
    detail = [float(r[4]) for r in rows]
    if not (pixels[0] < 112 < pixels[1] < 224 < pixels[2] < pixels[3] < pixels[4] == pixels[5]
            and detail[0] == 0 < detail[1] < 1 and detail[2:] == [1] * 4):
        raise ValueError(f'Check the approach and detail transition in {log}')
    return {shot: f'Resident {who} · design {design} · {height} px · {float(weight):.0%} detail'
            for shot, (_, who, design, height, weight, _) in zip(SHOTS, rows)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    args.output.mkdir(parents=True)
    capture(args.output, 'Resident', ['-DhakaG26'], SHOTS, args.profile)
    records = resident_records(args.output / 'Resident.log')
    gallery(args.output, [('Approach', 'Resident', SHOTS)], records, args.profile, 'Characters and rig')
    print(args.output.resolve() / 'index.html')


if __name__ == '__main__':
    main()
