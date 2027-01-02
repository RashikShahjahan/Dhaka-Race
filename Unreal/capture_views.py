"""Collect smoke-test views from an isolated Mac Development game."""
import argparse
import csv
import json
import runpy
import math
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parent
CONTAINER = Path.home() / 'Library/Containers/com.YourCompany.DhakaLife/Data/Library/Application Support/Epic/DhakaLife'


DISTRICTS = ('Old Dhaka', 'Gulshan', 'Mirpur', 'Dhanmondi', 'Sadarghat', 'Banasree', 'Hatirjheel')
VIEWS = {36: 'Close-up', 46: 'Street', 76: 'Across the road', 106: 'Roofline'}


def regional_pass(description, title, series, views, original, study, *, g35=False):
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    parser.add_argument('--weather', choices=('day', 'rain', 'night') if series == 'G53' else ('day', 'rain'), default='day')
    parser.add_argument('--mode', choices=('release', 'study', 'original') + (('g35',) if g35 else ()), default='release')
    parser.add_argument('--timing', action='store_true', help='Measure the first eight views without screenshots')
    parser.add_argument('--before', type=Path, help='Matched views.csv from a control run')
    args = parser.parse_args()
    root = args.output
    root.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    tools = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
    build_id = tools['build_id']
    build = build_id()
    if args.mode == 'g35':
        series = 'G46'
    shots = {f'{series}-{i:02d}': name for i, name in enumerate(views, 1)}
    flags = [f'-Dhaka{series}', f'-DhakaG1={args.weather}', '-DhakaHideSigns']
    if args.mode == 'original':
        flags.extend(original)
    if args.mode == 'study':
        flags.append(study)
    if args.timing:
        flags.extend(('-DhakaPilotTiming', '-csvGpuStats', '-csvCaptureFrames=320', '-csvCompression=0'))
    capture(root, 'views', flags, {} if args.timing else shots, args.profile, engine_csv=args.timing)
    labels = district_records(root/'views.log', shots, series)
    with (root/'views.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    for i, row in enumerate(rows, 1):
        if int(row['frame']) != i or int(row['minute']) != {'day': 480, 'rain': 67210, 'night': 1350}[args.weather]:
            raise ValueError(f'Unexpected clock or order in view {i}')
        if (float(row['rain']) >= .7) != (args.weather == 'rain'):
            raise ValueError(f'Unexpected rain in view {i}')
    if args.before:
        with args.before.open() as stream:
            if rows != list(csv.DictReader(stream)):
                raise ValueError('Camera, clock, weather or traffic differs from the control')
    if args.timing:
        pilot = runpy.run_path(str(Path(__file__).with_name('capture-g47.py')))
        checks = dict(enumerate(views[:8], 1))
        data = pilot['read_profile'](root/'engine.csv', tools['G1']['percentiles'], checks=checks)
        (root/'timing.json').write_text(json.dumps(data, indent=2) + '\n')
    else:
        gallery(root, [(title, 'views', shots)], labels, args.profile, args.mode)
    if build_id() != build:
        raise ValueError('Package changed during capture')
    (root/'build.json').write_text(json.dumps(build, indent=2) + '\n')


def district_records(log, identity=None, series='G15'):
    rows = {}
    cameras = []
    pattern = (r'District (.+?) frame (\d+) minute (\d+) rain ([\d.]+) traffic (\d+) '
               r'eye ([-\d. ]+) forward ([-\d. ]+)')
    for name, frame, minute, rain, traffic, eye, direction in re.findall(pattern, log.read_text(errors='replace')):
        point = [float(v) for v in (eye + ' ' + direction).split()]
        if len(point) != 6 or not math.isclose(math.hypot(*point[3:]), 1, abs_tol=.0001):
            raise ValueError(f'Invalid camera for {name} in {log}')
        if identity is None:
            key = f'District-{DISTRICTS.index(name)}-{frame}'
        else:
            key = f'{series}-{int(frame):02d}'
            # The quiet Satarkul link has no vehicles in the morning.
            # Keep its zero count in the crossing report for both directions.
            quiet = key in ('G58-09', 'G58-10') and int(minute) == 480
            if identity.get(key) != name or (not int(traffic) and not quiet):
                raise ValueError(f'Unexpected neighbourhood or empty traffic for {key} in {log}')
        if key in rows:
            raise ValueError(f'Duplicate camera for {name} frame {frame}')
        cameras.append([name, frame, minute, rain, traffic, *point])
        minute = int(minute) % 1440
        rows[key] = f'{minute//60:02d}:{minute%60:02d} · rain {rain} · {traffic} vehicles'
    if identity is not None and rows.keys() != identity.keys():
        raise ValueError(f'Incomplete neighbourhood capture in {log}')
    with log.with_suffix('.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('district frame minute rain traffic x y z fx fy fz'.split())
        writer.writerows(cameras)
    return rows


def capture(out, name, flags, shots, profile='High', *, engine_csv=False):
    print(name, flush=True)
    with tempfile.TemporaryDirectory(dir=CONTAINER, prefix='views-') as userdir:
        command = [str(ROOT / 'PlayPackaged.command'), f'-UserDir={userdir}', *flags, f'-DhakaProfile={profile}',
                   '-ResX=1440', '-ResY=900', '-RenderOffscreen', '-unattended', '-nosound', '-NoVSync', '-stdout']
        log = out / f'{name}.log'
        # Mac Development builds can exit during AppKit startup. Keep
        # evidence of failed launches and never retry a running scene.
        for attempt in range(3):
            try:
                with log.open('w') as stream:
                    subprocess.run(command, stdout=stream, stderr=subprocess.STDOUT, check=True, timeout=300)
                break
            except subprocess.CalledProcessError as error:
                if log.stat().st_size or attempt == 2:
                    raise
                print(f'{name} exited before logging ({error.returncode}), relaunching', flush=True)
                log.rename(out / f'{name}-startup-{attempt+1}.log')
                time.sleep(2)
        text = log.read_text(errors='replace')
        mode, scale = {'M4': ('on', 75), 'High': ('off', 100)}[profile]
        if (f'Dhaka performance mode {mode}' not in text or
                f'Dhaka display 1440x900, 3D scale {scale}%' not in text):
            raise ValueError(f'Unexpected graphics profile in {log}')
        checks = ('Dhaka loaded 58 skeletal designs', 'Dhaka ABP test:', 'Dhaka gestures:',
                  'Dhaka body:', 'Dhaka expression:')
        if 'LogTemp: Error:' in text or 'Failed to compile Material' in text or not all(c in text for c in checks):
            raise ValueError(f'Check character and animation setup in {log}')
        if any(flag in flags for flag in ('-DhakaPortraits', '-DhakaLineup', '-DhakaFitting', '-DhakaG26', '-DhakaG27', '-DhakaG8',
                                         '-DhakaG11', '-DhakaG12', '-DhakaG13', '-DhakaG14', '-DhakaG15', '-DhakaG16',
                                         '-DhakaG17', '-DhakaG18', '-DhakaG22', '-DhakaG30', '-DhakaG31', '-DhakaG32',
                                         '-DhakaG37', '-DhakaG38', '-DhakaG39', '-DhakaG40', '-DhakaG41', '-DhakaG42',
                                         '-DhakaG43', '-DhakaG44', '-DhakaG45', '-DhakaG46', '-DhakaG48', '-DhakaG49', '-DhakaG50', '-DhakaG51', '-DhakaG52', '-DhakaG53', '-DhakaG54', '-DhakaG55', '-DhakaG56', '-DhakaG57', '-DhakaG58')):
            if any(Path(userdir).rglob('*.sav')):
                raise ValueError(f'Preview wrote a save. See {log}')
        if '-DhakaG8Motion' in flags:
            shots = [f'Motion/{path.stem}' for path in sorted((Path(userdir) / 'Saved/Motion').glob('Frame-*.png'))]
        if engine_csv:
            profiles = list((Path(userdir) / 'Saved/Profiling/CSV').glob('Profile*.csv'))
            if len(profiles) != 1 or any((Path(userdir) / 'Saved').glob('G*-*.png')):
                raise ValueError(f'Expected one timing CSV and no street screenshots in {log}')
            shutil.move(profiles[0], out / 'engine.csv')
        for shot in shots:
            path = Path(userdir) / 'Saved' / f'{shot}.png'
            with path.open('rb') as image:
                header = image.read(24)
            if header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', header[16:24]) != (1440, 900):
                raise ValueError(f'Unexpected screenshot for {shot}')
            dest = out / f'{shot}.png'
            dest.parent.mkdir(exist_ok=True)
            shutil.move(path, dest)


def gallery(out, groups, records, profile, title):
    html = ['''<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Dhaka Life · ''' + title + '''</title>
<style>
body{margin:3vw auto;width:94%;max-width:1600px;background:#fff3d9;color:#2b2941;font:16px system-ui}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,350px),1fr));gap:18px}
figure{margin:0}img{width:100%;display:block;border-radius:10px}figcaption{padding:.5em 0}
h2{margin-top:2em}a{color:#116354}small{display:block}
</style>''', f'<h1>Dhaka Life · {title} · {profile}</h1>']
    if (out / 'motion.mp4').is_file():
        html.append('<video controls playsinline preload="metadata" style="width:100%" src="motion.mp4"></video>')
    for heading, log, shots in groups:
        cameras = f' · <a href="{log}.csv">Camera records</a>' if (out / f'{log}.csv').is_file() else ''
        html.append(f'<h2>{heading}</h2><p><a href="{log}.log">Game log</a>{cameras}</p><section>')
        for shot, caption in shots.items():
            html.append(f'<figure><a href="{shot}.png"><img loading="lazy" alt="{caption}" '
                        f'src="{shot}.png"></a><figcaption>{caption}'
                        f'<small>{records.get(shot, "")}</small></figcaption></figure>')
        html.append('</section>')
    (out / 'index.html').write_text('\n'.join(html) + '</html>\n')


def verify_cameras(out, minutes=None):
    poses = {}
    for condition, minute, rain in [('day', 431, 0), ('rain', 67149, 1)]:
        with (out / condition / f'{condition}.csv').open() as stream:
            for row in csv.DictReader(stream):
                key = row['frame']
                pose = tuple(row[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz'))
                expected = minutes[condition][(int(key)-1)//2] if minutes else minute
                if (int(row['minute']) != expected or float(row['rain']) != rain or
                        poses.setdefault(key, pose) != pose):
                    raise ValueError(f'Unexpected weather, time or camera for {condition} view {key}')


def street_gallery(series, heading, shots, description, minutes=None):
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and camera records')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved' / series
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups, records = [], {}
    for condition, title in [('day', 'Dry' if minutes else 'Daylight'), ('rain', 'Monsoon')]:
        folder = out / condition
        folder.mkdir()
        capture(folder, condition, [f'-Dhaka{series}', f'-DhakaG1={condition}'], shots, args.profile)
        rows = district_records(folder / f'{condition}.log', shots, series)
        records.update({f'{condition}/{shot}': row for shot, row in rows.items()})
        groups.append((title, f'{condition}/{condition}', {f'{condition}/{s}': c for s, c in shots.items()}))
    verify_cameras(out, minutes)
    gallery(out, groups, records, args.profile, heading)
    return out


def comparison_gallery(series, heading, shots, original_flag, description):
    """Compare a reversible street pass against the same package and clock."""
    benchmark = runpy.run_path(str(ROOT / 'capture-g19.py'))
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=benchmark['G1']['PROFILES'], default='High')
    args = parser.parse_args()
    root = args.output
    root.mkdir(parents=True)
    build = benchmark['build_id']()
    groups, records = [], {}
    for light, minute in [('Day', 480), ('Rain', 67210)]:
        reference = None
        for original in (True, False):
            name = ('Original' if original else '') + light
            folder = root / name
            folder.mkdir()
            flags = [f'-Dhaka{series}', f'-DhakaG1={light.lower()}']
            if original:
                flags.append(original_flag)
            capture(folder, name, flags, shots, args.profile)
            labels = district_records(folder / f'{name}.log', shots, series)
            with (folder / f'{name}.csv').open() as f:
                rows = list(csv.DictReader(f))
            for row in rows:
                if int(row['minute']) != minute or (float(row['rain']) >= .7) != (light == 'Rain'):
                    raise ValueError(f'Unexpected clock or weather in {name}')
            if not original and rows != reference:
                raise ValueError(f'Camera, clock, weather or traffic changed in {name}')
            reference = rows
            groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in shots.items()}))
            records.update({f'{name}/{k}': v for k, v in labels.items()})
    gallery(root, groups, records, args.profile, heading)
    if benchmark['build_id']() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')
    return root
