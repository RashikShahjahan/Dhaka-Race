"""Compare street surfaces in daylight and rain at the same packaged cameras."""
import argparse
from pathlib import Path

from capture_views import CONTAINER, capture, gallery

VIEWS = {
    'G12': ('Pavement', ('Gate', 'Drain', 'Fruit', 'Supplies', 'Gulshan', 'Hatirjheel')),
    'G13': ('Shopfronts', ('Guide', 'Tong', 'Coaching', 'Cycles')),
    'G14': ('Traffic', ('Banasree', 'Lalbagh', 'Stand', 'Boarding', 'Filter')),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    args = parser.parse_args()
    args.output.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    groups = []
    for weather in ('day', 'rain'):
        folder = args.output / weather
        folder.mkdir()
        for series, (title, names) in VIEWS.items():
            shots = {f'{series}-{name}': name for name in names}
            capture(folder, series, ['-Dhaka'+series, '-DhakaG1='+weather], shots, args.profile)
            groups.append((f'{title} · {weather}', f'{weather}/{series}',
                           {f'{weather}/{key}': name for key, name in shots.items()}))
    gallery(args.output, groups, {}, args.profile, 'Street surfaces')
    print(args.output.resolve() / 'index.html')


if __name__ == '__main__':
    main()
