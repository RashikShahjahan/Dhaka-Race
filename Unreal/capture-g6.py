"""Review planted streets, tree motion and wet weather in the packaged game."""
import argparse
from pathlib import Path
import re
import tempfile

from capture_views import CONTAINER, DISTRICTS, ROOT, VIEWS, capture, district_records, gallery


FURNITURE = {987: 'Fruit cart', 985: 'Bicycle', 986: 'Bench and planter', 988: 'Noticeboard and bin',
             982: 'Building supplies', 22: 'Pole and cables'}
PLANTING = ('Rain tree, mango, mast tree and krishnachura', 'Khejur, tal and coconut',
            'Banyan, mahogany and bakul', 'Grass and fallen krishnachura flowers')
WEATHER = ('Fair', 'Monsoon', 'Lightning', 'Fog')


def weather_records(log):
    pattern = r'Dhaka (\w+) rain ([\d.]+) puddles ([\d.]+) fog ([\d.]+) flash ([\d.]+)'
    rows = re.findall(pattern, log.read_text(errors='replace'))
    if tuple(row[0] for row in rows) != WEATHER:
        raise ValueError(f'Missing or out-of-order weather samples in {log}')
    fair, rain, storm, winter = [[float(x) for x in row[1:]] for row in rows]
    if fair[0] or min(rain[:2]) < .5 or storm[3] <= 0 or winter[2] <= 0:
        raise ValueError(f'Unexpected weather in {log}')
    return {f'Weather-{name}': f'Rain {r} · pools {p} · fog {f} · flash {flash}'
            for name, r, p, f, flash in rows}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G6'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    furniture = {f'Street-{i}': name for i, name in FURNITURE.items()}
    trees = {f'Planting-{40*len(PLANTING)*wet + 40*i + 7 + 30*t:03d}': f'{species} · {sky} · +{t} s'
             for wet, sky in enumerate(('Daylight', 'Monsoon')) for i, species in enumerate(PLANTING) for t in (0, 1)}
    weather = {f'Weather-{name}': name for name in WEATHER}
    districts = {f'District-{i}-{frame}': f'{name} · {view}'
                 for i, name in enumerate(DISTRICTS) for frame, view in VIEWS.items()}
    capture(out, 'Street', ['-DhakaStreetSmoke'], {**furniture, **trees}, args.profile)
    capture(out, 'Weather', ['-DhakaWeatherSmoke'], weather, args.profile)
    capture(out, 'District', ['-DhakaDistrictSmoke'], districts, args.profile)
    records = district_records(out / 'District.log')
    if records.keys() != districts.keys():
        raise ValueError('Missing district camera data')
    records.update(weather_records(out / 'Weather.log'))
    groups = [('Pavement', 'Street', furniture), ('Wind study', 'Street', trees),
              ('Weather', 'Weather', weather), ('Neighbourhoods', 'District', districts)]
    gallery(out, groups, records, args.profile, 'Streets and weather')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
