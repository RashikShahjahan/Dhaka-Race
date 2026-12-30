"""Inspect the G24 surfaces at the original G11 and G13 cameras."""
import argparse
from pathlib import Path

from capture_views import CONTAINER, capture, gallery

BUILDINGS = ('Frame', 'Bamboo', 'Plaster', 'Garden', 'West', 'Deck', 'Terrace',
             'Laundry', 'OldDhaka', 'Gulshan', 'Hatirjheel', 'Keraniganj')
SHOPS = ('Guide', 'Florist', 'OldDhaka', 'Textiles', 'Tong', 'Pharmacy',
         'Coaching', 'Cycles', 'Flowers', 'Sari')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='New directory for the 22 stills and game logs')
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    args = parser.parse_args()
    args.output.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    groups = []
    for title, series, names in [('Upper floors', 'G11', BUILDINGS), ('Shop entrances', 'G13', SHOPS)]:
        shots = {f'{series}-{name}': name for name in names}
        capture(args.output, series, ['-Dhaka'+series], shots, args.profile)
        groups.append((title, series, shots))
    gallery(args.output, groups, {}, args.profile, 'Architecture')
    print(args.output.resolve() / 'index.html')


if __name__ == '__main__':
    main()
