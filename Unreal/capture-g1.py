"""Run isolated Mac Development replays and keep the raw evidence beside a summary."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
import csv
import ctypes
import json
import math
import os
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess
import sys
import tempfile
from threading import Event
import time
from urllib.parse import quote
import zlib

ROOT = Path(__file__).resolve().parent
CONDITIONS = ('day', 'sunset', 'night', 'rain')
PROFILES = {'M4': ('75.0', '1'), 'High': ('100.0', '0')}
# Provisional Road 5 limits in docs/banasree.md. The same percentile
# applies to the complete route and to the drive in isolation.
BUDGETS = {'M4': (25, 33.33), 'High': (40, 50)}
SHOTS = ('apartment', 'gate', 'handoff', 'counter', 'pavement', 'dining', 'driver', 'driver-next', 'drive')
SHOULDER_SHOTS = ('portrait', 'apartment', 'door', 'stairs', *SHOTS[1:])
ON_FOOT = frozenset(('gate', 'walk', 'handoff', 'corner', 'board', 'return'))
OUTDOOR = ON_FOOT | {'drive'}
ENGINE_TIMES = ('GameThreadTime', 'RenderThreadTime', 'GPUTime', 'GPU/ShadowDepths')
DETAIL_TIMES = ('GameThread/DhakaDrawPerson', 'GameThread/DhakaWarmRoad', 'GameThread/DhakaBuildRoadTile',
                'GameThread/DhakaReadGeometry', 'GameThread/DhakaCaptureMirror')
DETAIL_COUNTS = ('DhakaSharedPoses', 'DhakaDeferredPoses', 'DhakaRoadTiles')


def cpu_sample():
    """Two samples around the whole Mac game process, no per-frame polling."""
    if sys.platform != 'darwin':
        return None
    mach = ctypes.CDLL('/usr/lib/libSystem.B.dylib')
    host = mach.mach_host_self()
    ticks = (ctypes.c_uint32 * 4)()
    count = ctypes.c_uint32(len(ticks))
    # HOST_CPU_LOAD_INFO returns user, system, idle and nice ticks.
    status = mach.host_statistics(host, 3, ticks, ctypes.byref(count))
    mach.mach_port_deallocate(ctypes.c_uint32.in_dll(mach, 'mach_task_self_'), host)
    if status or count.value != len(ticks):
        return None
    usage = os.times()
    return tuple(ticks), time.monotonic(), usage.children_user + usage.children_system


def cpu_load(start, end, cores):
    if not start or not end or not cores:
        return None
    elapsed = end[1] - start[1]
    ticks = [(b - a) % 2**32 for a, b in zip(start[0], end[0])]
    if elapsed <= 0 or not sum(ticks):
        return None
    busy = 100 * (1 - ticks[2] / sum(ticks))
    game = 100 * (end[2] - start[2]) / (elapsed * cores)
    return dict(cores=cores, elapsed_s=round(elapsed, 3), host_busy_pct=round(busy, 2),
                game_pct=round(game, 2), background_pct=round(max(0, busy - game), 2))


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


def percentiles(times):
    ordered = sorted(times)
    return dict(median_ms=round(statistics.median(ordered), 2),
                p95_ms=round(ordered[math.ceil(.95 * len(ordered)) - 1], 2))


def stats(rows):
    times = [float(r['ms']) for r in rows if r['ms']]
    if not times or any(t <= 0 or not math.isfinite(t) for t in times):
        raise ValueError('Missing or invalid frame intervals')
    return dict(samples=len(times), **percentiles(times), max_ms=round(max(times), 2),
                over_16_67_ms=sum(t > 16.67 for t in times), over_33_33_ms=sum(t > 33.33 for t in times),
                stalls_over_50ms=sum(t > 50 for t in times))


def leg_stats(rows):
    """Keep the same warmup and readback exclusions as the full route."""
    sections = {}
    for row in rows:
        if row['ms']:
            sections.setdefault(row['leg'], []).append(row)
    return {leg: dict(stats(samples), worst_frame=int(max(samples, key=lambda r: float(r['ms']))['frame']))
            for leg, samples in sections.items()}


def slow_frames(rows):
    """Retain every measured spike, including consecutive frames and replay shutdown."""
    return [dict(frame=int(r['frame']), leg=r['leg'], ms=float(r['ms']))
            for r in rows if r['ms'] and float(r['ms']) > 50]


def outdoor_stats(rows, *, on_foot=False):
    """Pool measured street frames, keeping indoor and shutdown spikes in the route report."""
    legs = ON_FOOT if on_foot else OUTDOOR
    street = [r for r in rows if r['leg'] in legs and r['ms']]
    result = stats(street)
    times = sorted(float(r['ms']) for r in street)
    result['p99_ms'] = round(times[math.ceil(.99 * len(times)) - 1], 2)
    return result


def engine_stats(path, rows):
    """Align Unreal's boot capture to measured replay frames using their wall-clock intervals."""
    fields = ('FrameTime', *ENGINE_TIMES)
    engine = {}
    # The initial EVENTS field can exceed the standard CSV reader's 128 KiB limit.
    previous = csv.field_size_limit(16 * 1024 * 1024)
    try:
        with path.open(encoding='utf-8-sig') as file:
            reader = csv.DictReader(file)
            if not set(fields).issubset(reader.fieldnames or []):
                raise ValueError(f'Missing Unreal timing columns in {path}')
            detail_times = [key for key in DETAIL_TIMES if key in reader.fieldnames]
            detail_counts = [key for key in DETAIL_COUNTS if key in reader.fieldnames]
            for frame, row in enumerate(reader, 1):
                if row['FrameTime'] == 'FrameTime':  # repeated header, then metadata
                    break
                if all(row[key] for key in fields):
                    sample = {key: float(row[key]) for key in fields}
                    sample.update({key: float(row[key] or 0) for key in (*detail_times, *detail_counts)})
                    if all(math.isfinite(v) and v >= 0 for v in sample.values()):
                        engine[frame] = sample
    finally:
        csv.field_size_limit(previous)

    # Startup adds a few frames. The profiler stops just before the replay quits.
    timed = [(int(r['frame']), r['leg'], float(r['ms'])) for r in rows if r['ms']]
    candidates = []
    for shift in range(-3, 6):
        errors = [abs(engine[i + shift]['FrameTime'] - ms) for i, _, ms in timed if i + shift in engine]
        if errors and len(errors) >= .9 * len(timed):
            candidates.append((statistics.median(errors), shift))
    error, offset = min(candidates, default=(math.inf, None))
    if error > .5 or sum(score == error for score, _ in candidates) != 1:
        raise ValueError(f'Cannot align Unreal frame times in {path} to the replay')
    sections = {}
    for frame, leg, _ in timed:
        if frame + offset in engine:
            sections.setdefault(leg, []).append(engine[frame + offset])
    legs = {leg: dict(samples=len(samples),
                      **{key: percentiles(s[key] for s in samples) for key in ENGINE_TIMES})
            for leg, samples in sections.items()}
    for leg, samples in sections.items():
        for key in detail_times:
            if key == 'GameThread/DhakaDrawPerson':
                legs[leg][key] = percentiles(s[key] for s in samples)
                continue
            times = [sample[key] for sample in samples if sample[key] > 0]
            legs[leg][key] = dict(active_frames=len(times), **percentiles([s[key] for s in samples]))
            if times:
                legs[leg][key]['active'] = percentiles(times)
        if 'DhakaSharedPoses' in detail_counts:
            legs[leg]['shared_walkers_median'] = statistics.median(s['DhakaSharedPoses'] for s in samples)
        for key in detail_counts:
            legs[leg][key] = sum(sample[key] for sample in samples)
    # Pool individual aligned samples so short legs don't outweigh the drive.
    shadow = [sample['GPU/ShadowDepths'] for leg, samples in sections.items()
              if leg in OUTDOOR for sample in samples]
    spikes = [dict(frame=frame, leg=leg, ms=ms, **engine[frame + offset])
              for frame, leg, ms in timed if ms > 50 and frame + offset in engine]
    result = dict(frame_offset=offset, median_error_ms=round(error, 4), legs=legs, aligned_stalls=spikes)
    if shadow:
        result['outdoor_shadow_depth'] = dict(samples=len(shadow), **percentiles(shadow))
    return result


def budget_misses(profile, route, drive, peak_bytes):
    """Return exceeded limits, using the reported precision for frame times."""
    median, p95 = BUDGETS[profile]
    checks = {
        'median': (route['median_ms'], median, 'ms'),
        'route_p95': (route['p95_ms'], p95, 'ms'),
        'drive_p95': (drive['p95_ms'], p95, 'ms'),
        'memory': (peak_bytes / 2**20, 4096, 'MiB'),
    }
    return {name: f'{limit} {unit}' for name, (value, limit, unit) in checks.items() if value > limit}


def baseline_changes(views, condition):
    """Shoulder shots can reframe people. The drive still has the original camera."""
    with (ROOT.parent / 'docs/g1-checkpoints.csv').open() as file:
        original = {r['shot']: r for r in csv.DictReader(file) if r['condition'] == condition}
    changes = {}
    camera = {'x', 'y', 'z', 'fx', 'fy', 'fz', 'ux', 'uy', 'uz'}
    for row in views:
        shot = row['shot']
        if shot not in SHOTS:
            continue
        before = original[shot]
        fields = [k for k in before if k != 'condition' and (k not in camera or before['leg'] == 'drive')]
        changed = [k for k in fields if before[k] != row[k]]
        if changed:
            changes[shot] = changed
    return changes


def summarize(folder, profile, condition, shoulders=False, gate_walk=False, *, timing_only=False):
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
    expected = SHOULDER_SHOTS if shoulders else SHOTS
    if gate_walk:
        expected = ('apartment', 'turn', 'gate', 'neighbour', *SHOTS[2:], 'return')
    if tuple(r['shot'] for r in views) != expected:
        raise ValueError('Missing or duplicate checkpoints')
    if timing_only and any(folder.glob('*.png')):
        raise ValueError('Timing-only replay wrote screenshots. Rebuild the Mac package.')
    for shot in (() if timing_only else expected):
        with (folder / f'{shot}.png').open('rb') as image:
            header = image.read(24)
        if header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', header[16:24]) != (1440, 900):
            raise ValueError(f'Invalid image at {shot}')
    drive = [r for r in rows if r['leg'] == 'drive']
    if condition == 'rain' and min(float(r['rain']) for r in drive) < .7:
        raise ValueError('Expected heavy monsoon rain')
    if not any(int(r['moving']) for r in drive):
        raise ValueError('No moving traffic')
    peak = max(int(r['peak_bytes']) for r in rows)
    route_stats, drive_stats = stats(rows), stats(drive)
    result = dict(hardware=hardware.group(1), profile=profile, condition=condition,
                  originals='-DhakaOriginals' in log,
                  full_poses='-DhakaFullPoses' in log,
                  peak_mib=round(peak / 2**20), budget_misses=budget_misses(profile, route_stats, drive_stats, peak),
                  route=route_stats, drive=drive_stats, outdoor=outdoor_stats(rows),
                  outdoor_on_foot=outdoor_stats(rows, on_foot=True), legs=leg_stats(rows), views=views,
                  slow_frames=slow_frames(rows),
                  baseline_changes=baseline_changes(views, condition) if shoulders else {})
    if (folder / 'DhakaMix.wav').is_file():
        master = re.search(r'Dhaka master ([0-9.]+) seconds, peak ([0-9.]+)', log)
        if not master or not 0 < float(master[2]) < 1:
            raise ValueError(f'Missing, silent or clipped game mix. See {folder / "game.log"}')
        result['audio'] = dict(seconds=float(master[1]), peak=float(master[2]))
    if (folder / 'engine.csv').is_file():
        result['engine'] = engine_stats(folder / 'engine.csv', rows)
    if (folder / 'load.json').is_file():
        result['load'] = json.loads((folder / 'load.json').read_text())
    if profile == 'High' and 'Dhaka reduced effects ' in log:
        result['reduced_effects_intervals'] = log.count('Dhaka reduced effects on')
    return result


def capture(folder, profile, condition, shoulders=False, originals=False, gpu_stats=False, audio=False,
            full_poses=False, showcase=None, fixed_shoulder=None, hud=False, stream=None, gate_walk=False,
            *, timing_only=False, original_eastern=False, original_historic=False, original_northwest=False,
            original_western=False, original_central=False, original_lakeside=False,
            original_southeast=False, original_northern=False, original_river=False, original_outer=False):
    # The signed Mac game can only write inside its own app container.
    container = Path.home() / 'Library/Containers/com.YourCompany.DhakaLife/Data/Library/Application Support/Epic/DhakaLife'
    container.mkdir(parents=True, exist_ok=True)
    folder.mkdir(parents=True)
    with tempfile.TemporaryDirectory(dir=container, prefix='G1-') as userdir:
        command = [str(ROOT / 'PlayPackaged.command'), f'-UserDir={userdir}',
                   f'-DhakaG1={condition}', f'-DhakaProfile={profile}', '-ResX=1440', '-ResY=900',
                   '-RenderOffscreen', '-unattended', '-NoVSync', '-stdout']
        if audio:
            command.extend(['-DhakaRecordAudio', '-ExecCmds=au.DisableAppVolume 1'])
        else:
            command.append('-nosound')
        if shoulders:
            command.append('-DhakaShoulders')
        if showcase:
            command.append('-DhakaG19')
            if showcase == 'left':
                command.append('-DhakaLeftHandoff')
        if fixed_shoulder:
            command.extend(['-DhakaG19', '-DhakaG33'])
            if fixed_shoulder == 'left':
                command.append('-DhakaLeftShoulder')
            if hud:
                command.append('-DhakaReplayHUD')
        if gate_walk:
            command.append('-DhakaGateWalk')
            if hud:
                command.append('-DhakaReplayHUD')
        if originals:
            command.append('-DhakaOriginals')
        if original_outer:
            command.extend(('-DhakaOriginalLane', '-DhakaOriginalHorizon'))
        if original_river:
            command.extend(('-DhakaOriginalLanding', '-DhakaOriginalYard'))
        if original_northern:
            command.extend(('-DhakaOriginalPlanting', '-DhakaOriginalHighway'))
        if original_southeast:
            command.extend(('-DhakaOriginalOffices', '-DhakaOriginalInterchange'))
        if original_lakeside:
            command.extend(('-DhakaOriginalLobbies', '-DhakaOriginalRail'))
        if original_central:
            command.extend(('-DhakaOriginalShopping', '-DhakaOriginalFreight'))
        if original_western:
            command.extend(('-DhakaOriginalGardens', '-DhakaOriginalTrading'))
        if original_northwest:
            command.extend(('-DhakaOriginalBalconies', '-DhakaOriginalSpans'))
        if original_historic:
            command.extend(('-DhakaOriginalLanes', '-DhakaOriginalWorkshops'))
        if original_eastern:
            command.extend(('-DhakaOriginalHomes', '-DhakaOriginalPlots'))
        if full_poses:
            command.append('-DhakaFullPoses')
        if timing_only:
            command.append('-DhakaTimingOnly')
        if gpu_stats:
            frames = 1775 if condition == 'rain' else 1570
            command.extend(['-csvGpuStats', f'-csvCaptureFrames={frames}', '-csvCompression=0'])
        with (folder / 'game.log').open('w') as log:
            start = cpu_sample()
            try:
                if stream is None:
                    subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=300)
                else:
                    with subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT) as game:
                        try:
                            stream(game, Path(userdir) / 'Saved/G1/Motion')
                            if game.wait(timeout=30):
                                raise subprocess.CalledProcessError(game.returncode, command)
                        finally:
                            if game.poll() is None:
                                game.kill()
            finally:
                # A timeout can leave no frame log to explain a slow run.
                load = cpu_load(start, cpu_sample(), os.cpu_count())
                if load:
                    (folder / 'load.json').write_text(json.dumps(load, indent=2) + '\n')
        source = Path(userdir) / 'Saved/G1'
        if not (source / 'frames.csv').is_file():
            raise RuntimeError(f'No frame data. Check {folder / "game.log"} and rebuild with --package.')
        if fixed_shoulder and stream is None:
            # Move the completed recording out of the temporary user
            # directory without duplicating a whole route of JPEGs.
            shutil.move(source / 'Motion', folder / 'Motion')
        shutil.copytree(source, folder, dirs_exist_ok=True)
        if audio:
            shutil.copy2(source.parent / 'DhakaMix.wav', folder)
        if gpu_stats:
            profiles = list((source.parent / 'Profiling/CSV').glob('Profile*.csv'))
            if len(profiles) != 1:
                raise RuntimeError(f'Expected one Unreal CSV profile. Check {folder / "game.log"}')
            shutil.copyfile(profiles[0], folder / 'engine.csv')


def report(out, results, before=None):
    # Same world and camera on both sides of the slider. Reject captures
    # where a change to timing or navigation split the route.
    fields = [k for k in results[0]['views'][0] if k not in ('ms', 'peak_bytes', 'percent', 'performance')]
    def match(first, second, keys):
        if len(first['views']) != len(second['views']):
            raise ValueError(f"Unmatched {first['condition']} checkpoint count")
        for a, b in zip(first['views'], second['views']):
            if any(a[key] != b.get(key) for key in keys):
                raise ValueError(f"Unmatched {first['condition']} views at {a['shot']}")

    for first, second in zip(results[::2], results[1::2]):
        match(first, second, fields)
    display = []
    for current in results:
        if before is None:
            display.append(current)
            continue
        folder = before / f"{current['profile']}-{current['condition']}"
        shoulders = current['views'][0]['shot'] == 'portrait'
        previous = summarize(folder, current['profile'], current['condition'], shoulders)
        match(current, previous, fields + ['percent', 'performance'])
        # Link the original files so a review doesn't duplicate every PNG.
        previous['folder'] = quote(os.path.relpath(folder, out))
        del previous['views']
        display.append(dict(current, before=previous))
    with (out / 'checkpoints.csv').open('w', newline='') as file:
        writer = csv.DictWriter(file, ['condition', *fields], extrasaction='ignore', lineterminator='\n')
        writer.writeheader()
        for run in results[::2]:
            for row in run['views']:
                writer.writerow(dict(row, condition=run['condition']))
    template = (ROOT / 'G1.html').read_text()
    data = json.dumps(display).replace('<', r'\u003c')
    (out / 'index.html').write_text(template.replace('/*RUN_DATA*/[]', data))
    shutil.copyfile(ROOT.parent / 'docs/banasree-road-5.svg', out / 'road-5.svg')


@contextmanager
def background_work(workers, archive, output):
    """Keep a fixed amount of competing CPU work across game launches."""
    if not workers:
        yield
        return
    with archive.open('rb') as stream:
        block = stream.read(256 * 1024)
    if not block:
        raise ValueError(f'Empty city archive: {archive}')
    stop = Event()

    def compress():
        count = 0
        while not stop.is_set():
            zlib.compress(block)
            count += 1
        return count

    # zlib releases the GIL. Threads keep this work out of the child
    # process usage that cpu_sample attributes to the game.
    with ThreadPoolExecutor(max_workers=workers) as pool:
        jobs = [pool.submit(compress) for _ in range(workers)]
        try:
            yield
        finally:
            stop.set()
            stats = dict(block_bytes=len(block), compressions=[job.result() for job in jobs])
            (output / 'background.json').write_text(json.dumps(stats, indent=2) + '\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='New directory for this run')
    options = parser.add_mutually_exclusive_group()
    options.add_argument('--profile', choices=PROFILES)
    options.add_argument('--before', type=Path, help='Compare with the same checkpoints from a previous run')
    parser.add_argument('--condition', choices=CONDITIONS)
    parser.add_argument('--shoulders', action='store_true', help='Use the playable shoulder camera and G2 checkpoints')
    parser.add_argument('--originals', action='store_true', help='Use the Studio heads in the same packaged build')
    parser.add_argument('--original-outer', action='store_true', help='Disable both G57 layers for comparison')
    parser.add_argument('--original-river', action='store_true', help='Disable both G56 layers for comparison')
    parser.add_argument('--original-northern', action='store_true', help='Disable both G55 layers for comparison')
    parser.add_argument('--original-southeast', action='store_true', help='Disable both G54 layers for comparison')
    parser.add_argument('--original-lakeside', action='store_true', help='Disable both G53 layers for comparison')
    parser.add_argument('--original-central', action='store_true', help='Disable both G52 layers for comparison')
    parser.add_argument('--original-western', action='store_true', help='Disable both G51 layers for comparison')
    parser.add_argument('--original-northwest', action='store_true', help='Disable both G50 layers for comparison')
    parser.add_argument('--original-historic', action='store_true', help='Disable both G49 street layers for comparison')
    parser.add_argument('--original-eastern', action='store_true', help='Disable both G48 street layers for comparison')
    parser.add_argument('--full-poses', action='store_true', help='Disable the shared walker pose cache for comparison')
    parser.add_argument('--audio', action='store_true', help='Record the game mix and report its peak before WAV conversion')
    parser.add_argument('--gpu-stats', action='store_true', help='Save Unreal CPU and GPU timings by route section')
    parser.add_argument('--timing-only', action='store_true', help='Record checkpoint rows without screenshot readback')
    parser.add_argument('--cpu-workers', type=int, choices=range(5), default=0,
                        help='Background compression threads. Use 3 for the standard load or 4 for extra contention')
    parser.add_argument('--repeat', type=int, default=1,
                        help='Repeat the route in fresh processes without stopping background workers')
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error('--repeat must be positive')
    if args.before and not args.before.is_dir():
        parser.error('--before must point to an existing capture directory')
    if args.before and args.timing_only:
        parser.error('--before uses checkpoint images. Compare raw timing-only frames separately.')
    base = ROOT / 'Saved' / ('G2' if args.shoulders else 'G1')
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix='run-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    reference = json.dumps(map_reference(), ensure_ascii=False, indent=2) + '\n'
    with background_work(args.cpu_workers, ROOT / 'Content/Runtime/Dhaka.dhk', out):
        for index in range(args.repeat):
            run = out
            if args.repeat > 1:
                run = out / f'run-{index + 1:02d}'
                run.mkdir()
                print(run, flush=True)
            (run / 'map.json').write_text(reference)
            run_replays(args, run)


def run_replays(args, out):
    results = []
    for condition in ([args.condition] if args.condition else CONDITIONS):
        for profile in ([args.profile] if args.profile else PROFILES):
            folder = out / f'{profile}-{condition}'
            print(folder.name, flush=True)
            capture(folder, profile, condition, args.shoulders, args.originals, args.gpu_stats, args.audio,
                    args.full_poses, timing_only=args.timing_only, original_eastern=args.original_eastern,
                    original_historic=args.original_historic, original_northwest=args.original_northwest,
                    original_western=args.original_western, original_central=args.original_central,
                    original_lakeside=args.original_lakeside, original_southeast=args.original_southeast,
                    original_northern=args.original_northern, original_river=args.original_river,
                    original_outer=args.original_outer)
            result = summarize(folder, profile, condition, args.shoulders, timing_only=args.timing_only)
            if result['originals'] != args.originals:
                raise ValueError('Unexpected character selection in game log')
            if result['full_poses'] != args.full_poses:
                raise ValueError('Unexpected walker pose selection in game log')
            print(result['route'], result['peak_mib'], 'MiB', flush=True)
            print('Outdoors', result['outdoor'], flush=True)
            print('Outdoors on foot', result['outdoor_on_foot'], flush=True)
            if 'outdoor_shadow_depth' in result.get('engine', {}):
                print('Outdoor GPU shadow depth', result['engine']['outdoor_shadow_depth'], flush=True)
            if 'return' in result['legs']:
                print('Return walk', result['legs']['return'], flush=True)
            if 'reduced_effects_intervals' in result:
                print('Reduced effects intervals', result['reduced_effects_intervals'], flush=True)
            if 'load' in result:
                print('Estimated background CPU', result['load']['background_pct'], '%', flush=True)
            if result['slow_frames']:
                print('Frames over 50 ms', result['slow_frames'][:10], flush=True)
            if result['budget_misses']:
                print('Exceeded G1 limits', result['budget_misses'], flush=True)
            if result['baseline_changes']:
                print('Changed G1 checkpoints', result['baseline_changes'], flush=True)
            results.append(result)
            (out / 'summary.json').write_text(json.dumps(results, indent=2) + '\n')
    if not args.profile and not args.timing_only:
        report(out, results, args.before)


if __name__ == '__main__':
    main()
