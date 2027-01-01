"""Check the seven-second meal cycle, shaded pairs and stops in a packaged game."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import runpy
import shutil
import subprocess

from capture_views import ROOT, CONTAINER, capture, district_records, gallery

VIEWS = ['Lunch'] * 4 + ['Both palms', 'Banasree shade', 'Old Dhaka shade', 'Gulshan shade',
                         'Road 5 stop', 'On the avenue', 'Into the lane', 'Road 5 row']
SHOTS = {f'G44-{i:02d}': title for i, title in enumerate(VIEWS, 1)}


def contacts(path):
    text = path.read_text(errors='replace')
    parcels = re.findall(r'Dhaka parcel: beat ([.\d]+), miss ([.\d]+) cm, up ([.\d]+)', text)
    bags = re.findall(r'G44 bag (\d+) ([.\d]+)', text)
    feet = [line.split('G44 feet ')[1].split() for line in text.splitlines() if 'G44 feet ' in line]
    frames = list(range(1, 145))
    if (len(parcels) < 6 or any(float(miss) >= .5 or float(up) <= .999 for _, miss, up in parcels)
            or [int(n) for n, _ in bags] != frames or max(float(m) for _, m in bags) >= .5):
        raise ValueError(f'Incomplete parcel or bag contact in {path}')
    with path.with_name('feet.csv').open('w') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('frame buyer beat clip left_free right_free scale lx ly lz rx ry rz'.split())
        writer.writerows(feet)
    # A closing step lifts one shoe at a time. Measure each planted ankle
    # against its first contact, including while the other foot is moving.
    drift = []
    for buyer in ('0', '1'):
        rows = [row for row in feet if row[1] == buyer]
        if [int(r[0]) for r in rows] != frames:
            raise ValueError(f'Incomplete actor trace in {path}')
        clips = [r[3] for i, r in enumerate(rows) if not i or r[3] != rows[i-1][3]]
        if clips != (['1', '12', '1', '8', '1'] if buyer == '1' else ['0', '8', '0']):
            raise ValueError(f'Wrong action order {clips} in {path}')
        for foot in (0, 1):
            anchor = None
            for row in rows:
                if row[3] == '1' or row[4+foot] == '1':
                    anchor = None
                    continue
                point = list(map(float, row[7+3*foot:10+3*foot]))
                if anchor is None:
                    anchor = point
                else:
                    drift.append(math.dist(point, anchor) / float(row[6]))
    if len(drift) < 380 or max(drift) >= .5:
        raise ValueError(f'{len(drift)} planted comparisons, drift {max(drift, default=0):.3f} cm in {path}')
    return dict(shared=len(parcels), parcel_cm=max(float(m) for _, m, _ in parcels),
                bag_frames=len(bags), bag_cm=max(float(m) for _, m in bags),
                planted=len(drift), drift_cm=round(max(drift), 4))


def review(root, profile, motion, crowd):
    benchmark = runpy.run_path(str(ROOT / 'capture-g19.py'))
    root.mkdir(parents=True)
    CONTAINER.mkdir(parents=True, exist_ok=True)
    build = benchmark['build_id']()
    groups, records, checks = [], {}, {}
    for name, minute, lunch in [('Day', 480, 805), ('Rain', 67210, 51205)]:
        film = motion and name == 'Day'
        if shutil.disk_usage(root).free < (1300 if film else 960) * 2**20:
            raise RuntimeError(f'Insufficient space before {name}')
        folder = root / name
        folder.mkdir()
        flags = ['-DhakaG44', '-DhakaG1=' + name.lower()]
        if crowd:
            flags.append('-DhakaShopCrowd')
        shots = list(SHOTS)
        if film:
            flags.append('-DhakaG44Motion')
            shots = [f'Motion/Frame-{i:03d}' for i in range(1, 145)] + shots[4:]
        capture(folder, name, flags, shots, profile)
        if film:
            for i in range(1, 5):
                shutil.copyfile(folder / f'Motion/Frame-{36*i:03d}.png', folder / f'G44-{i:02d}.png')
            subprocess.run(['ffmpeg', '-loglevel', 'error', '-framerate', '20', '-start_number', '1',
                            '-i', folder / 'Motion/Frame-%03d.png', '-c:v', 'libx264', '-crf', '17',
                            '-pix_fmt', 'yuv420p', '-movflags', '+faststart', root / 'motion.mp4'], check=True)
        log = folder / f'{name}.log'
        checks[name] = contacts(log)
        print(name, checks[name], flush=True)
        labels = district_records(log, SHOTS, 'G44')
        with log.with_suffix('.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        if any(int(r['minute']) != (lunch if i < 8 else minute) or
               (float(r['rain']) >= .7) != (name == 'Rain') for i, r in enumerate(rows)):
            raise ValueError(f'Unexpected clock or weather in {name}')
        poses = [tuple(r[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz')) for r in rows]
        if name == 'Day':
            cameras = poses
        if poses != cameras or len(set(poses[:4])) != 1:
            raise ValueError(f'Camera changed in {name}')
        groups.append((name, f'{name}/{name}', {f'{name}/{k}': v for k, v in SHOTS.items()}))
        records.update({f'{name}/{k}': v for k, v in labels.items()})
    if benchmark['build_id']() != build:
        raise ValueError('Package changed during capture')
    (root / 'build.json').write_text(json.dumps(build, indent=2) + '\n')
    (root / 'contacts.json').write_text(json.dumps(checks, indent=2) + '\n')
    gallery(root, groups, records, profile, 'Street behaviour')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('High', 'M4'), default='High')
    parser.add_argument('--motion', action='store_true', help='Save the continuous daylight take at 20 fps')
    parser.add_argument('--crowd', action='store_true', help='Keep passing walkers in the lunch views')
    args = parser.parse_args()
    review(args.output, args.profile, args.motion, args.crowd)
