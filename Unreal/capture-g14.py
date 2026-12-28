"""Review parking, bus stops and school pickups in the packaged game."""
import argparse
from pathlib import Path
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery


SHOTS = {
    'G14-Banasree': 'Banasree · parked cars',
    'G14-Lalbagh': 'Lalbagh · rickshaw stand',
    'G14-Stand': 'Uttara · stand opposite the bus stop',
    'G14-Boarding': 'Uttara · 3 s · bus doors',
    'G14-Filter': 'Uttara · 5 s · motorcycle position',
    'G14-Depart': 'Uttara · 11 s · departure',
    'G14-School': 'Gulshan · school dismissal',
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G14'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups = []
    for condition, title in [('day', 'Daylight'), ('rain', 'Monsoon')]:
        folder = out / condition
        folder.mkdir()
        capture(folder, condition, ['-DhakaG14', f'-DhakaG1={condition}'], SHOTS, args.profile)
        groups.append((title, f'{condition}/{condition}', {f'{condition}/{s}': c for s, c in SHOTS.items()}))
    gallery(out, groups, {}, args.profile, 'Mixed traffic and parking')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
