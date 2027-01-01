"""Record every Road 5 replay step. Run capture-g1.py separately for timing."""
import argparse
from collections import Counter
import csv
import hashlib
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent
G1 = runpy.run_path(str(ROOT / 'capture-g1.py'))
SHOTS = list(G1['SHOULDER_SHOTS'])
SHOTS.insert(SHOTS.index('dining'), 'junction')


def digest(path):
    result = hashlib.sha256()
    with path.open('rb') as file:
        for block in iter(lambda: file.read(2**20), b''):
            result.update(block)
    return result.hexdigest()


def build_id():
    stage = Path(os.environ.get('DHAKA_MAC_STAGE', ROOT / 'Saved/StagedBuilds/Mac'))
    files = [stage / 'DhakaLife.app/Contents/MacOS/DhakaLife', stage / 'DhakaLife/Content/Runtime/Dhaka.dhk',
             *sorted((stage / 'DhakaLife/Content/Paks').glob('*.*'))]
    return {file.name: digest(file) for file in files}


def read_route(folder, profile, condition):
    with (folder / 'frames.csv').open() as file:
        rows = list(csv.DictReader(file))
    log = (folder / 'game.log').read_text(errors='replace')
    if 'LogTemp: Error:' in log or f'G1 complete {condition}, tea Tk ' not in log:
        raise ValueError(f'Check {folder}/game.log')
    if not rows or rows[-1]['leg'] != 'done' or [r['shot'] for r in rows if r['shot']] != SHOTS:
        raise ValueError(f'Incomplete showcase in {folder}. Rebuild with --package.')
    for i, row in enumerate(rows, 1):
        if (int(row['frame']) != i or row['step_s'] not in ('0.0500', '0.1000') or
                (row['percent'], row['performance']) != G1['PROFILES'][profile] or
                (row['width'], row['height']) != ('1440', '900')):
            raise ValueError(f'Unexpected frame {i} in {folder}')
    if not any(int(r['moving']) for r in rows if r['leg'] == 'drive'):
        raise ValueError('Missing moving traffic')
    if condition == 'rain' and any(float(r['rain']) < .7 for r in rows if r['leg'] == 'drive'):
        raise ValueError('Missing monsoon')
    if condition == 'noon':
        for row in rows:
            if row['shot'] in ('gate', 'handoff') and not 718 <= float(row['minute']) <= 722:
                raise ValueError('Expected the gate and handoff within two minutes of noon')
    if condition == 'rain-evening':
        for row in rows:
            if row['shot'] in ('gate', 'handoff') and not (
                    1124 < float(row['minute']) % 1440 < 1155 and float(row['rain']) > .7):
                raise ValueError('Expected a storm after sunset during tea service')
    return rows


def encode(folder, rows, *, crf=20, width=None, source=None):
    # The walk uses 100 ms steps and the drive 50 ms. Hold each frame
    # for its scripted duration, independent of GPU readback time.
    movie = folder / 'road5.mp4'
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '20',
               '-c:v', 'mjpeg', '-i', '-', '-an', '-c:v', 'libx264', '-preset', 'veryfast',
               '-threads', '4', '-crf', str(crf), '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(movie)]
    if width:
        command[-1:-1] = ['-vf', f'scale={width}:-2']
    ticks = 0
    with subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
        for row in rows:
            index = int(row['frame'])
            frame = source(index) if source else (folder / 'Motion' / f'{index:04d}.jpg').read_bytes()
            if row['shot']:
                (folder / (row['shot'] + '.jpg')).write_bytes(frame)
            repeats = round(20 * float(row['step_s']))
            encoder.stdin.write(frame * repeats)
            ticks += repeats
    if encoder.returncode:
        raise RuntimeError(f'Failed to encode {movie}')
    count = subprocess.check_output(['ffprobe', '-v', 'error', '-select_streams', 'v:0',
                                     '-show_entries', 'stream=nb_frames', '-of', 'csv=p=0', movie])
    if int(count) != ticks:
        raise ValueError(f'Incomplete movie in {folder}')
    return ticks


def compare(first, second):
    """Keep the time axis identical. Report any change in what was drawn."""
    if len(first) != len(second) or not first:
        raise ValueError('Unmatched replay lengths')
    changes = Counter()
    positions = 0
    chapters = {}
    ticks = 0
    for a, b in zip(first, second):
        if any(a[k] != b[k] for k in ('frame', 'leg', 'shot', 'minute', 'step_s', 'width',
                                      'height', 'percent', 'performance', 'rain', 'wetness', 'puddles', 'fog')):
            raise ValueError(f"Route mismatch at frame {a['frame']}")
        changes.update(k for k in a if k not in ('ms', 'peak_bytes') and a[k] != b[k])
        positions += int(any(a.get(k) != b.get(k) for k in ('x', 'y', 'z')))
        if a['shot']:
            chapters[a['shot']] = ticks / 20
        ticks += round(20 * float(a['step_s']))
    return dict(frames=len(first), seconds=ticks / 20, chapters=chapters,
                camera_positions_changed=positions, differences=dict(changes))


def review(root, profile):
    report = {}
    for condition in G1['CONDITIONS']:
        pair = [root / stage / f'{profile}-{condition}' / 'right' for stage in ('before', 'after')]
        rows = [read_route(path, profile, condition) for path in pair]
        data = compare(*rows)
        for path in pair:
            record = json.loads((path / 'record.json').read_text())
            if record['seconds'] != data['seconds'] or not (path / 'road5.mp4').is_file():
                raise ValueError(f'Missing or unmatched movie in {path}')
        report[condition] = data
    template = (ROOT / 'g19-review.html').read_text()
    (root / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n')
    page = template.replace('__ROUTES__', json.dumps(report)).replace('__PROFILE__', profile)
    (root / 'index.html').write_text(page)
    print(root / 'index.html')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=G1['PROFILES'], default='High')
    parser.add_argument('--condition', choices=(*G1['CONDITIONS'], 'rain-evening', 'noon'))
    parser.add_argument('--left', action='store_true', help='Capture the opposite shoulder at the same exchange')
    parser.add_argument('--review', action='store_true', help='Compare existing before/ and after/ directories')
    args = parser.parse_args()
    if args.review:
        return review(args.output, args.profile)
    build = build_id()
    for condition in ([args.condition] if args.condition else G1['CONDITIONS']):
        side = 'left' if args.left else 'right'
        folder = args.output / f'{args.profile}-{condition}' / side
        print('Recording', folder, flush=True)
        G1['capture'](folder, args.profile, condition, shoulders=True, showcase=side)
        rows = read_route(folder, args.profile, condition)
        shots = {r['shot']: r for r in rows if r['shot']}
        if args.left:
            index = int(shots['handoff']['frame'])
            shutil.copyfile(folder / 'Motion' / f'{index:04d}.jpg', folder / 'handoff.jpg')
            ticks = 0
            shots = {'handoff': shots['handoff']}
        else:
            ticks = encode(folder, rows)
        if build != build_id():
            raise ValueError('Package changed during recording')
        summary = dict(profile=args.profile, condition=condition, shoulder=side, package_sha256=build,
                       route=G1['map_reference'](), frames=len(rows), video_frames=ticks,
                       seconds=ticks / 20, shots=shots)
        (folder / 'record.json').write_text(json.dumps(summary, indent=2) + '\n')
        shutil.rmtree(folder / 'Motion')
        print(len(rows), 'steps,', ticks, 'video frames', flush=True)


if __name__ == '__main__':
    main()
