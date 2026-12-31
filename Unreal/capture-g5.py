"""Inspect the packaged fleet, then drive, hire a rickshaw and board a public bus."""
import argparse
from pathlib import Path
import re
import tempfile
from typing import NamedTuple

from capture_views import CONTAINER, ROOT, capture, gallery

# Same order as FleetViews in DhakaMode.cpp.
FLEET = ('Cycle rickshaw', 'CNG', 'Motorcycle', 'Taxi', 'Sedan', 'Van', 'SUV', 'Delivery van', 'Hatchback',
         'Mint bus', 'Blush bus', 'Sky bus', 'Butter bus', 'Lilac bus', 'Lime bus', 'Rickshaw lotus panel',
         'CNG lights', 'Motorcycle lights', 'Sedan in reverse', 'Bus lights', 'Rickshaw river panel', 'Buriganga launch')
TRIP = {23: 'Parked sedan', 53: 'Driving', 116: 'On foot', 141: 'Fare offer', 163: 'Rickshaw ride',
        175: 'Passenger view', 206: 'Bus stop', 218: 'Bus fare', 237: 'Boarding', 267: 'On board',
        286: 'Stepping off', 302: 'Back on foot'}


class TripFrame(NamedTuple):
    driving: bool
    speed: float
    distance: float
    bus: int
    cash: int


def trip_records(log):
    pattern = r'Transport (\d+) drive=(\d) speed=([-\d.]+) hire=([\d.]+) bus=(-?\d+) cash=(\d+)'
    matches = re.findall(pattern, log.read_text(errors='replace'))
    if [int(row[0]) for row in matches] != list(TRIP):
        raise ValueError(f'Incomplete or out-of-order trip records in {log}')
    rows = {int(i): TripFrame(d == '1', float(v), float(h), int(b), int(c)) for i,d,v,h,b,c in matches}
    if not (not rows[23].driving and rows[53].driving and rows[53].speed > 0 and not rows[116].driving and
            rows[175].distance > rows[163].distance > 0 and rows[163].cash < rows[141].cash and
            rows[218].bus < 0 <= rows[237].bus == rows[267].bus and rows[302].bus < 0 and
            rows[267].cash < rows[218].cash):
        raise ValueError(f'Check the drive, hire and boarding in {log}')
    records = {}
    for i,(driving,speed,travelled,_,cash) in rows.items():
        detail = f'{speed*3.6:.0f} km/h · ' if driving else ''
        if i in (163,175):
            detail = f'{travelled:.1f} m · '
        records[f'Transport-{i:03d}'] = f'{detail}Tk {cash}'
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G5'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    fleet = {f'Traffic-{139+20*i}': name for i,name in enumerate(FLEET)}
    trip = {f'Transport-{i:03d}': name for i,name in TRIP.items()}
    capture(out, 'Fleet', ['-DhakaFleetSmoke'], fleet, args.profile)
    if 'Dhaka cycle seat:' not in (out / 'Fleet.log').read_text(errors='replace'):
        raise ValueError('Missing seated passenger check. Rebuild the Mac package.')
    capture(out, 'Transport', ['-DhakaCreatorSmoke', '-DhakaTransport'], trip, args.profile)
    records = trip_records(out / 'Transport.log')
    groups = [('Street and river', 'Fleet', fleet), ('On the move', 'Transport', trip)]
    gallery(out, groups, records, args.profile, 'Transport')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
