"""Profile the packaged G46 pilot cameras without screenshot readback."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import runpy
import shutil

from capture_views import CONTAINER, capture, district_records

ROOT = Path(__file__).resolve().parent
PILOTS = runpy.run_path(str(ROOT / 'capture-g46.py'))['SHOTS']
CHECKS = {5: 'Into the lane', 7: 'Mirpur junction', 14: 'Aftabnagar open'}
VIEW_FRAMES = 36
SETTLED_FRAMES = range(13, 33)
RENDER = ('FrameTime', 'GPU/ShadowDepths')
RHI_COUNTS = ('RHI/DrawCalls', 'RHI/PrimitivesDrawn')
FRUSTUM_COUNTS = ('DhakaFrustumSections', 'DhakaFrustumTriangles')
COUNTS = ('DhakaSharedPoses', 'DhakaDeferredPoses', 'DhakaRoadTiles')
TIMES = ('GameThread/DhakaDrawPerson', 'GameThread/DhakaBuildRoadTile', 'GameThread/DhakaReadGeometry',
         'GameThread/DhakaCaptureMirror')


def read_cameras(log, weather):
    district_records(log, PILOTS, 'G46')
    with log.with_suffix('.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    lenses = re.findall(r'G47 lens (\d+) up ([-\d.]+) ([-\d.]+) ([-\d.]+) fov ([-\d.]+)',
                        log.read_text(errors='replace'))
    if len(rows) != len(PILOTS) or len(lenses) != len(rows):
        raise ValueError(f'Incomplete pilot cameras in {log}')
    for i, (row, lens) in enumerate(zip(rows, lenses, strict=True), 1):
        minute = 67210 if weather == 'rain' else 805 if i in (9, 10) else 480
        if int(row['frame']) != i or int(lens[0]) != i or int(row['minute']) != minute:
            raise ValueError(f'Unexpected pilot camera or clock at view {i} in {log}')
        if (float(row['rain']) >= .7) != (weather == 'rain'):
            raise ValueError(f'Unexpected weather at view {i} in {log}')
        row.update(zip(('ux', 'uy', 'uz', 'fov'), lens[1:], strict=True))
        if not 0 < float(row['fov']) < 180:
            raise ValueError(f'Unexpected field of view at view {i} in {log}')
    return {name: rows[i - 1] for i, name in CHECKS.items()}


def check_cameras(first, second):
    if first.keys() != second.keys():
        raise ValueError('Camera sets differ')
    for name, row in first.items():
        # Traffic is recorded as a workload measurement and may differ across builds.
        pairs = ((key, value) for key, value in row.items() if key != 'traffic')
        if any(second[name].get(key) != value for key, value in pairs):
            raise ValueError(f'Camera, clock or weather differs at {name}')


def metric(samples, key, percentiles, sparse):
    values = [float(row[key] or 0) for row in samples if sparse or row[key]]
    if not values or any(not math.isfinite(value) or value < 0 for value in values):
        raise ValueError(f'Missing or invalid values for {key}')
    stats = percentiles(values)
    result = dict(samples=len(values), median=stats['median_ms'], p95=stats['p95_ms'], maximum=max(values),
                  active_frames=sum(value > 0 for value in values))
    if sparse:
        result['total'] = round(sum(values), 4)
    return result


def read_profile(path, percentiles, *, geometry=False, checks=CHECKS):
    markers = ('DhakaPilotView', 'DhakaPilotFrame')
    windows = {view: {} for view in checks}
    limit = csv.field_size_limit(16 * 1024 * 1024)
    try:
        with path.open(encoding='utf-8-sig') as stream:
            reader = csv.DictReader(stream)
            fields = set(reader.fieldnames or ())
            required = (*markers, *RENDER, 'GameThread/DhakaDrawPerson', *(FRUSTUM_COUNTS if geometry else ()))
            if not set(required).issubset(fields):
                raise ValueError(f'Missing pilot markers or renderer measurements in {path}')
            for row in reader:
                if row['FrameTime'] == 'FrameTime':
                    break
                view = int(row[markers[0]] or 0)
                if view in windows:
                    frame = int(row[markers[1]])
                    if frame in windows[view]:
                        raise ValueError(f'Duplicate frame {frame} at view {view} in {path}')
                    windows[view][frame] = row
    finally:
        csv.field_size_limit(limit)
    report = {}
    missing = sorted(set((*COUNTS, *TIMES)) - fields)
    for view, rows in windows.items():
        if sorted(rows) != list(range(1, VIEW_FRAMES + 1)):
            raise ValueError(f'Incomplete timing window at view {view} in {path}')
        settled = [rows[i] for i in SETTLED_FRAMES]
        cut = [rows[i] for i in range(1, SETTLED_FRAMES.start)]
        render = {key: metric(settled, key, percentiles, False) for key in RENDER}
        if any(render[key]['samples'] != len(settled) for key in RENDER):
            raise ValueError(f'Missing render samples at view {view} in {path}')
        # Some Metal builds publish the RHI columns but fill them with zeros.
        rhi = {key: metric(settled, key, percentiles, True) for key in RHI_COUNTS if key in fields}
        scene = dict(render=render, missing_counters=missing,
                     rhi={key: rhi[key] if key in rhi and rhi[key]['active_frames'] else None for key in RHI_COUNTS})
        if geometry:
            scene['frustum'] = {key: metric(settled, key, percentiles, False) for key in FRUSTUM_COUNTS}
            if any(value['active_frames'] != len(settled) for value in scene['frustum'].values()):
                raise ValueError(f'Missing frustum counts at view {view} in {path}')
        report[checks[view]] = scene
        for phase, samples in (('cut', cut), ('settled', settled)):
            report[checks[view]][phase] = {key: metric(samples, key, percentiles, True)
                                         for key in (*COUNTS, *TIMES) if key in fields}
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='Fresh directory for the raw CSV and report')
    parser.add_argument('--profile', choices=('M4', 'High'), required=True)
    parser.add_argument('--weather', choices=('day', 'rain'), required=True)
    parser.add_argument('--geometry', action='store_true', help='Count staged mesh sections and triangles in a separate pass')
    parser.add_argument('--before', type=Path, help='Earlier report.json for the same profile and weather')
    args = parser.parse_args()
    root = args.output
    root.parent.mkdir(parents=True, exist_ok=True)
    if shutil.disk_usage(root.parent).free < 960 * 2**20:
        raise SystemExit('G47 profiling needs 960 MiB of free space')
    root.mkdir()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    tools = runpy.run_path(str(ROOT / 'capture-g19.py'))
    build = tools['build_id']()
    flags = ['-DhakaG46', '-DhakaPilotTiming', f'-DhakaG1={args.weather}', '-DhakaHideSigns',
             '-csvGpuStats', '-csvCaptureFrames=550', '-csvCompression=0']
    if args.geometry:
        flags.append('-DhakaPilotGeometry')
    capture(root, 'pilot', flags, {}, args.profile, engine_csv=True)
    if tools['build_id']() != build:
        raise ValueError('Package changed during profiling')
    cameras = read_cameras(root / 'pilot.log', args.weather)
    measurements = read_profile(root / 'engine.csv', tools['G1']['percentiles'], geometry=args.geometry)
    report = dict(profile=args.profile, weather=args.weather, geometry=args.geometry, package_sha256=build,
                  cameras=cameras, measurements=measurements)
    if args.before:
        previous = json.loads(args.before.read_text())
        if (previous['profile'], previous['weather'], previous['geometry']) != (args.profile, args.weather, args.geometry):
            raise ValueError('Comparison profile, weather or geometry mode differs')
        check_cameras(previous['cameras'], cameras)
        report['matched_package_sha256'] = previous['package_sha256']
    (root / 'report.json').write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
