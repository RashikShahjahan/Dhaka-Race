"""Run isolated Mac Development replays and keep the raw evidence beside a summary."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
CONDITIONS = ('day', 'sunset', 'night', 'rain')
PROFILES = {'M4': ('75.0', '1'), 'High': ('100.0', '0')}
SHOTS = ('apartment', 'gate', 'handoff', 'counter', 'pavement', 'dining', 'driver', 'driver-next', 'drive')


def map_reference():
    """Record the source features behind the route in local map metres."""
    from bake import graph, table

    city = ROOT / 'Data/City'
    names, nodes, edges, _, _ = graph(city)
    links = []
    junction = (3114, 4231)
    crossings = {'Avenue 03': junction, 'Road 4/A': (3254, 4275)}
    cross_links = {name: [] for name in crossings}
    for a, b, flags in struct.iter_unpack('<III', edges):
        name = names[flags >> 8]
        if name == 'Road 5' or name in crossings:
            pair = [struct.unpack_from('<ff', nodes, k * 8) for k in (a, b)]
            if name == 'Road 5' and junction in pair:
                links.append(pair)
            elif name in crossings and crossings[name] in pair:
                cross_links[name].append(pair)
    if len(links) != 2 or {point for pair in links for point in pair} != {(2882, 4139), junction, (3254, 4275)}:
        raise ValueError('Check the Banasree Road 5 geometry against the updated map')
    if any(len(segments) != 2 for segments in cross_links.values()):
        raise ValueError('Check the Avenue 03 and Road 4/A intersections against the updated map')
    restaurants = [v for v in table(city, 'venues')['venues']
                   if v['category'] == 'Restaurant' and (v['x'], v['z']) == (3093, 4240)]
    if len(restaurants) != 1:
        raise ValueError('Check the Road 5 restaurant point against the updated venue extract')
    return dict(source='© OpenStreetMap contributors, ODbL 1.0', units='local metres east and south',
                road='Road 5', links=links, crossings=cross_links, restaurant=restaurants[0])


def stats(rows):
    times = sorted(float(r['ms']) for r in rows if r['ms'])
    if not times or any(t <= 0 or not math.isfinite(t) for t in times):
        raise ValueError('Missing or invalid frame intervals')
    return dict(samples=len(times), median_ms=round(statistics.median(times), 2),
                p95_ms=round(times[math.ceil(.95 * len(times)) - 1], 2),
                max_ms=round(times[-1], 2), stalls_over_50ms=sum(t > 50 for t in times))


def summarize(folder, profile, condition):
    log = (folder / 'game.log').read_text(errors='replace')
    hardware = re.search(r'G1 hardware (.+)', log)
    if 'LogTemp: Error:' in log or not hardware or f'G1 complete {condition}, tea Tk ' not in log:
        raise ValueError(f'Replay failed. See {folder / "game.log"}')
    with (folder / 'frames.csv').open() as file:
        rows = list(csv.DictReader(file))
    if not rows or rows[-1]['leg'] != 'done':
        raise ValueError('Incomplete route')
    if any((r['percent'], r['performance']) != PROFILES[profile] or
           (r['width'], r['height']) != ('1440', '900') for r in rows):
        raise ValueError('Unexpected display settings')
    views = [r for r in rows if r['shot']]
    if tuple(r['shot'] for r in views) != SHOTS:
        raise ValueError('Missing or duplicate checkpoints')
    for shot in SHOTS:
        with (folder / f'{shot}.png').open('rb') as image:
            header = image.read(24)
        if header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', header[16:24]) != (1440, 900):
            raise ValueError(f'Invalid image at {shot}')
    drive = [r for r in rows if r['leg'] == 'drive']
    if condition == 'rain' and min(float(r['rain']) for r in drive) < .7:
        raise ValueError('Expected heavy monsoon rain')
    if not any(int(r['moving']) for r in drive):
        raise ValueError('No moving traffic')
    return dict(hardware=hardware.group(1), profile=profile, condition=condition,
                peak_mib=round(max(int(r['peak_bytes']) for r in rows) / 2**20),
                route=stats(rows), drive=stats(drive), views=views)


def capture(folder, profile, condition):
    # The signed Mac game can only write inside its own app container.
    container = Path.home() / 'Library/Containers/com.YourCompany.DhakaLife/Data/Library/Application Support/Epic/DhakaLife'
    container.mkdir(parents=True, exist_ok=True)
    folder.mkdir(parents=True)
    with tempfile.TemporaryDirectory(dir=container, prefix='G1-') as userdir:
        command = [str(ROOT / 'PlayPackaged.command'), f'-UserDir={userdir}',
                   f'-DhakaG1={condition}', f'-DhakaProfile={profile}', '-ResX=1440', '-ResY=900',
                   '-RenderOffscreen', '-unattended', '-nosound', '-NoVSync', '-stdout']
        with (folder / 'game.log').open('w') as log:
            subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=300)
        source = Path(userdir) / 'Saved/G1'
        if not (source / 'frames.csv').is_file():
            raise RuntimeError(f'No frame data. Check {folder / "game.log"} and rebuild with --package.')
        shutil.copytree(source, folder, dirs_exist_ok=True)


def report(out, results):
    # Same world and camera on both sides of the slider. Reject captures
    # where a change to timing or navigation split the route.
    fields = [k for k in results[0]['views'][0] if k not in ('ms', 'peak_bytes', 'percent', 'performance')]
    for first, second in zip(results[::2], results[1::2]):
        for a, b in zip(first['views'], second['views']):
            if any(a[key] != b[key] for key in fields):
                raise ValueError(f"Unmatched {first['condition']} views at {a['shot']}")
    with (out / 'checkpoints.csv').open('w', newline='') as file:
        writer = csv.DictWriter(file, ['condition', *fields], extrasaction='ignore', lineterminator='\n')
        writer.writeheader()
        for run in results[::2]:
            for row in run['views']:
                writer.writerow(dict(row, condition=run['condition']))
    template = (ROOT / 'G1.html').read_text()
    data = json.dumps(results).replace('<', r'\u003c')
    (out / 'index.html').write_text(template.replace('/*RUN_DATA*/[]', data))
    shutil.copyfile(ROOT.parent / 'docs/banasree-road-5.svg', out / 'road-5.svg')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='New directory for this run')
    parser.add_argument('--profile', choices=PROFILES)
    parser.add_argument('--condition', choices=CONDITIONS)
    args = parser.parse_args()
    base = ROOT / 'Saved/G1'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix='run-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    (out / 'map.json').write_text(json.dumps(map_reference(), ensure_ascii=False, indent=2) + '\n')
    results = []
    for condition in ([args.condition] if args.condition else CONDITIONS):
        for profile in ([args.profile] if args.profile else PROFILES):
            folder = out / f'{profile}-{condition}'
            print(folder.name, flush=True)
            capture(folder, profile, condition)
            result = summarize(folder, profile, condition)
            print(result['route'], result['peak_mib'], 'MiB', flush=True)
            results.append(result)
            (out / 'summary.json').write_text(json.dumps(results, indent=2) + '\n')
    if not args.profile:
        report(out, results)


if __name__ == '__main__':
    main()
