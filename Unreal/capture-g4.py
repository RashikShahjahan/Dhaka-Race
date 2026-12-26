"""Inspect the packaged building kit, district streets, lighting and Local guide."""
import argparse
from pathlib import Path
import tempfile

from capture_views import CONTAINER, DISTRICTS, ROOT, VIEWS, capture, district_records, gallery


GUIDE = {21: 'Local guide', 46: 'Banasree', 86: 'Rampura', 126: 'Old Dhaka',
         166: 'Old Dhaka after closing'}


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
