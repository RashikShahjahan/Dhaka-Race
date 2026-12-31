"""Matched apartment elevations, then the playable gate walk with and without prompts."""
import argparse
import csv
import json
from pathlib import Path
import runpy

from capture_views import capture, district_records, gallery

G19 = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
G1 = G19['G1']
VIEWS = ('Road 5 west', 'Road 5 gate', 'Road 5 east', 'Road 5 row', 'Road 5 return',
         'Tea corner', 'Road 7 west', 'Road 7 east', 'Road 7 row')


def elevations(root, profile):
    groups, records = [], {}
    reference = None
    for name, flags in [('Original', ['-DhakaOriginalGates']), ('Entrances', []), ('Unlettered', ['-DhakaHideSigns'])]:
        folder = root / name
        folder.mkdir()
        shots = {f'G36-{index:02d}': label for index, label in enumerate(VIEWS, 1)}
        capture(folder, name, ['-DhakaG36', *flags], shots, profile)
        rows = district_records(folder / f'{name}.log', shots, 'G36')
        cameras = (folder / f'{name}.csv').read_bytes()
        if reference is not None and cameras != reference:
            raise ValueError(f'Camera, traffic or weather changed for {name}')
        reference = cameras
        groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in shots.items()}))
        records.update({f'{name}/{k}': v for k, v in rows.items()})
    gallery(root, groups, records, profile, 'Banasree apartments')


def walk(root, profile, weather):
    reference = None
    for hud in (False, True):
        folder = root / (weather + ('-hud' if hud else '-clean'))
        print(folder, flush=True)
        G1['capture'](folder, profile, weather, hud=hud, gate_walk=True)
        result = G1['summarize'](folder, profile, weather, gate_walk=True)
        (folder / 'summary.json').write_text(json.dumps(result, indent=2) + '\n')
        with (folder / 'frames.csv').open() as f:
            rows = [{k: v for k, v in r.items() if k not in ('ms', 'peak_bytes')} for r in csv.DictReader(f)]
        if reference is not None and rows != reference:
            raise ValueError(f'HUD changed the gate walk in {weather}')
        reference = rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=G1['PROFILES'], default='High')
    parser.add_argument('--only', choices=['views', 'day', 'rain'])
    args = parser.parse_args()
    args.output.mkdir(parents=True)
    build = G19['build_id']()
    if args.only in (None, 'views'):
        elevations(args.output, args.profile)
    for weather in ('day', 'rain'):
        if args.only in (None, weather):
            walk(args.output, args.profile, weather)
    if G19['build_id']() != build:
        raise ValueError('Package changed during recording')
    (args.output / 'build.json').write_text(json.dumps(build, indent=2) + '\n')


if __name__ == '__main__':
    main()
