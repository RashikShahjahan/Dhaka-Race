"""Review the packaged apartment, shops, plated dishes and a grocery trip."""
import argparse
import math
from pathlib import Path
import re
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery


ROOMS = {
    'Flat': 'Premium apartment', 'Sofa': 'Hibiscus upholstery', 'Bed': 'Bedroom at dusk',
    'Kitchen': 'Cook at stove', 'Stove': 'Dal and rice', 'Tea': 'Shital Tea House',
    'Counter': 'Tea counter and work', 'Crockery': 'Teapot and snacks', 'Sweets': 'Mishti Ghor',
    'Restaurant': 'Hotel Neelima', 'Dinner': 'Kacchi for two', 'Bazaar': 'Browse goods',
    'Groceries': 'Grocery counter', 'Textiles': 'Padma Textiles', 'Flowers': 'Phulbagan',
    'Jewellery': 'Sonar Bangla Jewellers', 'Salon': 'Robi Salon', 'Bank': 'Diganta Bank',
    'Travel': 'Neel Akash Travels', 'Mill': 'Dhaka Textile Mill', 'Lobby': 'Bakul Chhaya',
}
PLATES = {'Mains': 'Egg rice, morog polao, chui jhal, kacchi, tehari and rezala polao',
          'Snacks': 'Omelette, paratha, shingara, firni, naru and bakarkhani',
          'Breakfast': 'Dal and rice, payesh, milk toast, lassi, borhani and milk tea'}
TRIP = {28: 'Choose a meal', 43: 'Confirm order', 59: 'Table service', 79: 'Buy ingredients',
        99: 'In the bag', 113: 'At the stove', 129: 'Stock the pantry', 150: 'Cook morog polao'}


def room_records(log):
    pattern = r'Interior (\w+) minute (\d+) prompt (\d+) seat (-?\d+) eye ([-.\d ]+)'
    rows = re.findall(pattern, log.read_text(errors='replace'))
    if [row[0] for row in rows] != [*ROOMS, *PLATES]:
        raise ValueError(f'Missing or out-of-order views in {log}')
    records = {}
    for name, minute, prompt, seat, eye in rows:
        coords = [float(v) for v in eye.split()]
        if len(coords) != 3 or not all(map(math.isfinite, coords)) or coords[1] <= 0:
            raise ValueError(f'Invalid camera for {name} in {log}')
        if int(minute) != (1140 if name in ('Bed', 'Dinner') else 555):
            raise ValueError(f'Unexpected time for {name} in {log}')
        expected = {'Kitchen': 8, 'Dinner': 2, 'Counter': 1, 'Bazaar': 1}.get(name)
        if int(seat) != (-1 if name == 'Dinner' else 0) or (expected and int(prompt) != expected):
            raise ValueError(f'Unexpected seat or interaction for {name} in {log}')
        records['Interior-' + name] = f'{int(minute)//60:02d}:{int(minute)%60:02d} · camera {eye.strip()}'
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G7'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    rooms = {'Interior-'+key: value for key, value in ROOMS.items()}
    plates = {'Interior-'+key: value for key, value in PLATES.items()}
    trip = {f'Food-{n:03d}': caption for n, caption in TRIP.items()}
    capture(out, 'Interior', ['-DhakaInteriorSmoke'], {**rooms, **plates}, args.profile)
    records = room_records(out / 'Interior.log')
    capture(out, 'Food', ['-DhakaCreatorSmoke', '-DhakaFood'], trip, args.profile)
    groups = [('Rooms', 'Interior', rooms), ('Tabletop studies', 'Interior', plates),
              ('From restaurant to stove', 'Food', trip)]
    gallery(out, groups, records, args.profile, 'Interiors and food')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
