"""Record the G19 route on both profiles and review matching events across builds."""
import argparse
import csv
import json
from pathlib import Path
import runpy
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parent
G19 = runpy.run_path(str(ROOT / 'capture-g19.py'))
G1 = G19['G1']
# Each cut is four seconds long. Centre on the event in each recording.
CUTS = ('door', 'gate', 'handoff', 'junction', 'driver', 'drive')


def schedule(timing):
    # Banasree.cpp chooses the step before advancing the leg. The timed
    # script omits only the extra junction screenshot at corner step 155.
    with timing.open() as file:
        rows = list(csv.DictReader(file))
    corner = next((i for i, row in enumerate(rows) if row['leg'] == 'corner'), len(rows))
    junction = corner + 155
    if junction >= len(rows) or rows[junction]['leg'] != 'corner' or rows[junction]['shot']:
        raise ValueError(f'Missing corner in {timing}')
    rows[junction]['shot'] = 'junction'
    for i, row in enumerate(rows):
        if int(row['frame']) != i + 1:
            raise ValueError(f'Unexpected frame in {timing}')
        walking = i and rows[i-1]['leg'] in ('walk', 'corner', 'board', 'return')
        row['step_s'] = '0.1000' if walking else '0.0500'
    if [r['shot'] for r in rows if r['shot']] != G19['SHOTS']:
        raise ValueError(f'Incomplete shoulder route in {timing}')
    return rows


def stream_movie(game, motion, folder, expected):
    # Read only closed files. The game writes them synchronously in order.
    # Bound the backlog even if the encoder falls behind or a JPEG is missing.
    def take(i):
        path = motion / f'{i:04d}.jpg'
        following = motion / f'{i+1:04d}.jpg'
        deadline = time.monotonic() + 30
        while not following.exists() and game.poll() is None:
            if time.monotonic() > deadline:
                raise TimeoutError(f'Waiting for {path}')
            time.sleep(.01)
        if game.poll() or not path.is_file():
            raise RuntimeError(f'Missing frame {i}, check {folder / "game.log"}')
        if (motion / f'{i+100:04d}.jpg').exists():
            raise RuntimeError(f'Slow encoder at frame {i}')
        if shutil.disk_usage(folder).free < 128 * 2**20:
            raise RuntimeError(f'Insufficient space at frame {i}')
        data = path.read_bytes()
        path.unlink()
        return data

    return G19['encode'](folder, expected, width=960, crf=25, source=take)


def record(root, profile, condition, build, hud=False):
    folder = root / f'{profile}-{condition}' / ('hud' if hud else 'right')
    report = folder / 'record.json'
    if report.exists():
        if json.loads(report.read_text())['package_sha256'] != build:
            raise ValueError(f'Different package in {folder}')
        return
    print('Recording', folder, flush=True)
    options = dict(fixed_shoulder='right', hud=True) if hud else dict(showcase='right')
    expected = schedule(root.parent / 'timing' / f'{profile}-{condition}' / 'frames.csv')
    ticks = 0

    def stream(game, motion):
        nonlocal ticks
        ticks = stream_movie(game, motion, folder, expected)

    G1['capture'](folder, profile, condition, shoulders=True, stream=stream, **options)
    rows = G19['read_route'](folder, profile, condition)
    if hud and any(r['hud'] != '1' or r['shoulder'] != '1' for r in rows):
        raise ValueError(f'Missing HUD or wrong shoulder in {folder}')
    # Reject a recording if its actual clock differed from the streaming schedule.
    if len(rows) != len(expected) or any(a[k] != b[k] for a, b in zip(rows, expected)
                                         for k in ('frame', 'leg', 'shot', 'step_s')):
        raise ValueError(f'Unexpected timing in {folder}')
    if build != G19['build_id']():
        raise ValueError('Package changed during recording')
    report.write_text(json.dumps(dict(profile=profile, condition=condition, hud=hud, package_sha256=build,
                                      frames=len(rows), video_frames=ticks, seconds=ticks / 20), indent=2) + '\n')


def chapters(rows):
    ticks, events = 0, {}
    for row in rows:
        if row['shot']:
            events[row['shot']] = ticks / 20
        ticks += round(20 * float(row['step_s']))
    return events


def movie(sources, destination):
    args = ['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-filter_complex_threads', '2']
    filters = []
    for i, (folder, events) in enumerate(sources):
        args += ['-threads', '2', '-i', str(folder / 'road5.mp4')]
        # Trim on integer ticks to avoid rounding at a 50 ms drive step.
        selected = []
        for name in CUTS:
            start = round(events[name] * 20) - 40
            selected.append(f'between(n,{start},{start+79})')
        select = '+'.join(selected)
        filters.append(f"[{i}:v]select='{select}',setpts=N/(20*TB),scale=640:400[v{i}]")
    filters.append('[v0][v1][v2]hstack=inputs=3')
    subprocess.run(args + ['-filter_complex', ';'.join(filters), '-an', '-c:v', 'libx264', '-preset', 'fast',
                           '-threads', '4', '-crf', '22', '-pix_fmt', 'yuv420p', '-movflags', '+faststart',
                           str(destination)], check=True)
    frames = subprocess.check_output(['ffprobe', '-v', 'error', '-show_entries', 'stream=nb_frames',
                                      '-of', 'csv=p=0', str(destination)])
    if int(frames) != len(CUTS) * 80:
        raise ValueError(f'Incomplete comparison in {destination}')


def performance(root, previous, out):
    """Keep the initial runs and both repeats. Never pool driving into walking."""
    entries = []
    steps = 0
    series_names = ['timing', 'load/run-01', 'load/run-02']
    if (root / 'repeat').is_dir():
        series_names.append('repeat')
    for series in series_names:
        path = root / series
        summaries = json.loads((path / 'summary.json').read_text())
        expected = ([(p, w) for w in G1['CONDITIONS'] for p in G1['PROFILES']]
                    if series == 'timing' else [('M4' if series == 'repeat' else 'High', 'rain')])
        if [(s['profile'], s['condition']) for s in summaries] != expected:
            raise ValueError(f'Incomplete timing series in {path}')
        for summary in summaries:
            profile, weather = summary['profile'], summary['condition']
            folder = f'{profile}-{weather}'
            with (path / folder / 'frames.csv').open() as f:
                rows = list(csv.DictReader(f))
            with (previous / folder / 'frames.csv').open() as f:
                before = list(csv.DictReader(f))
            keys = set(rows[0]) - {'ms', 'peak_bytes'}
            if len(rows) != len(before) or any(a[k] != b[k] for a, b in zip(rows, before) for k in keys):
                raise ValueError(f'Unmatched replay in {path / folder}')
            if series == 'timing':
                steps += len(rows)
            route = G1['stats'](rows)
            for leg, names in [('walk', G1['ON_FOOT']), ('drive', {'drive'})]:
                selected = [row for row in rows if row['leg'] in names and row['ms']]
                stats = G1['stats'](selected)
                times = [float(r['ms']) for r in selected]
                entries.append(dict(series=series, profile=profile, condition=weather, leg=leg,
                                    samples=len(times), median_ms=stats['median_ms'], p95_ms=stats['p95_ms'],
                                    max_ms=stats['max_ms'], over_16_67_ms=sum(t > 16.67 for t in times),
                                    over_33_33_ms=sum(t > 33.33 for t in times), over_50_ms=stats['stalls_over_50ms'],
                                    route_median_ms=route['median_ms'], route_p95_ms=route['p95_ms'],
                                    route_over_50_ms=route['stalls_over_50ms'], peak_mib=summary['peak_mib'],
                                    reduced_intervals=summary.get('reduced_effects_intervals', ''),
                                    background_cpu_pct=summary['load']['background_pct']))
    print(steps, 'standard steps matched outside timing and memory')
    out.mkdir(parents=True, exist_ok=True)
    with (out / 'performance.csv').open('w', newline='') as file:
        writer = csv.DictWriter(file, fieldnames=list(entries[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(entries)


def review(baseline, root, out):
    out.mkdir(parents=True, exist_ok=True)
    events, packages = [], {}
    for condition in G1['CONDITIONS']:
        sources = []
        for stage, profile in (('G19', 'High'), ('G35', 'M4'), ('G35', 'High')):
            folder = (baseline if stage == 'G19' else root) / f'{profile}-{condition}' / 'right'
            rows = G19['read_route'](folder, profile, condition)
            record = json.loads((folder / 'record.json').read_text())
            package = record['package_sha256']
            if packages.setdefault(stage, package) != package:
                raise ValueError(f'Mixed packages for {stage}')
            if stage == 'G35':
                # A profile switch changes only render scale and the profile flag.
                if profile == 'M4':
                    reference = rows
                else:
                    fields = set(rows[0]) - {'percent', 'performance', 'peak_bytes', 'ms'}
                    if len(rows) != len(reference) or any(a[k] != b[k] for a, b in zip(rows, reference) for k in fields):
                        raise ValueError(f'Profile captures diverged in {condition}')
            times = chapters(rows)
            sources.append((folder, times))
            for row in rows:
                if row['shot']:
                    fields = {k: v for k, v in row.items() if k not in ('peak_bytes', 'ms')}
                    events.append(dict(build=stage, profile=profile, condition=condition,
                                       second=times[row['shot']], **fields))
        movie(sources, out / f'{condition}.mp4')
    for profile, weather, shot in [('High', 'rain', 'handoff'), ('M4', 'day', 'drive')]:
        folder = root / f'{profile}-{weather}' / 'hud'
        if json.loads((folder / 'record.json').read_text())['package_sha256'] != packages['G35']:
            raise ValueError(f'Unmatched HUD recording in {folder}')
        shutil.copyfile(folder / f'{shot}.jpg', out / f'hud-{weather}.jpg')
    (out / 'builds.json').write_text(json.dumps(packages, indent=2) + '\n')
    with (out / 'checkpoints.csv').open('w', newline='') as file:
        writer = csv.DictWriter(file, fieldnames=list(events[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(events)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--timing', type=Path, help='G34 timing folder. Check route parity and export performance.')
    mode.add_argument('--compare', type=Path, help='Existing G19 after/ folder. Export movies instead of recording.')
    parser.add_argument('--docs', type=Path, default=ROOT.parent / 'docs/g35')
    args = parser.parse_args()
    if args.timing:
        performance(args.output, args.timing, args.docs)
    elif args.compare:
        review(args.compare, args.output, args.docs)
    else:
        build = G19['build_id']()
        # Check each HUD pass against the same packaged build as its clean run.
        for condition in ('rain', 'day', 'sunset', 'night'):
            for profile in G1['PROFILES']:
                record(args.output, profile, condition, build)
            if condition in ('rain', 'day'):
                profile = 'High' if condition == 'rain' else 'M4'
                record(args.output, profile, condition, build, hud=True)
