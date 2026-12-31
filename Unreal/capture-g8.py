"""Check the packaged walk, stairs, saucer, rickshaw and dinner animation."""
import argparse
import csv
import math
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery


SCENES = {
    'On foot': {'Walk': 'Approaching the landing', 'Pass': 'Full stride', 'Step': 'Descending',
                'Plant': 'Weight on the leading foot', 'Lift': 'Clearing a riser'},
    'Shital Tea House': {'Offer': 'Offering the tea', 'Saucer': 'Shared grip', 'Thanks': 'Taking the cup'},
    'Road 5': {'Ride': 'Approaching the junction', 'Turn': 'Turning with the cycle',
               'Passenger': 'Feet on the footboard'},
    'Dinner': {'Glance': 'A glance away', 'Smile': 'A smile across the table',
               'Reply': 'The guest replies', 'Nod': 'An answering nod'},
}


def acting_records(log):
    """Check the cooked ankles and wrists alongside both turns of the face clock."""
    text = log.read_text(errors='replace')
    steps = re.findall(r'Dhaka level: frame (\d+) foot ([01]) xy ([-.\d]+) ([-.\d]+) miss ([.\d]+) cm', text)
    plants = {}
    for n, foot, x, y, miss in steps:
        frame = int(n)
        if float(miss) >= .5 or (frame, foot) in plants:
            raise ValueError(f'Level foot missed its target at frame {n} in {log}')
        plants[frame, foot] = float(x), float(y)
    drift = [math.dist(point, plants[n-1, foot]) for (n, foot), point in plants.items() if (n-1, foot) in plants]
    if len(drift) < 14 or max(drift) >= .5 or {foot for _, foot in plants} != {'0', '1'}:
        raise ValueError(f'Check level foot drift in {log}')

    rows = re.findall(r'Dhaka dinner: frame (\d+) guest ([01]) voice ([.\d]+) brow ([-.\d]+) '
                      r'nod ([-.\d]+) hand ([-.\d]+)', text)
    poses = {(int(n), int(guest)): tuple(map(float, values)) for n, guest, *values in rows}
    if len(poses) != len(rows):
        raise ValueError(f'Duplicate dinner frame in {log}')
    for speaker, shot in enumerate(('Glance', 'Reply')):
        mark = re.search(rf'Dhaka G8 {shot} frame (\d+)', text)
        if not mark:
            raise ValueError(f'Missing dinner cue in {log}')
        # Both marked glances are 0.60 seconds into the 2.40 second turn.
        start = int(mark[1]) - 12
        turn = range(start, start + 48)
        if any((n, i) not in poses for i in (0, 1) for n in turn):
            raise ValueError(f'Incomplete dinner turn in {log}')
        voice, brow, _, wrist = zip(*(poses[n, speaker] for n in turn))
        quiet, reaction, nod, _ = zip(*(poses[n, 1-speaker] for n in turn))
        if (any(quiet) or max(voice) < .65 or any(voice[-3:])
                or max(brow[12:19]) < .2 or max(wrist[16:24]) - wrist[0] < 7
                or max(reaction[:15]) > .05 or max(reaction[20:28]) < .18
                or max(nod[:18]) > .04 or max(nod[29:38]) < .055):
            raise ValueError(f'Check dinner response to speaker {speaker} in {log}')
    with log.with_name('dinner.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(['frame', 'guest', 'speech', 'brow_lift', 'nod_rad', 'right_wrist_cm'])
        writer.writerows(rows)
    print(f'{len(drift)} level intervals · peak drift {max(drift):.3f} cm · two dinner turns')


def animation_records(log, motion=False):
    text = log.read_text(errors='replace')
    frames = re.findall(r'Dhaka G8 (\w+) frame (\d+) minute (\d+)', text)
    if ([name for name, _, _ in frames] != [name for scene in SCENES.values() for name in scene]
            or any(int(a[1]) >= int(b[1]) for a, b in zip(frames, frames[1:]))):
        raise ValueError(f'Missing or out-of-order animation views in {log}')
    hips = [float(v) for v in re.findall(r'Dhaka walk: pelvis ([\d.]+) cm', text)]
    if len(hips) < 16 or not 3.5 <= max(hips) - min(hips) <= 5:
        raise ValueError(f'Unexpected walking bounce in {log}')
    steps = re.findall(r'Dhaka tread: foot ([01]), centre ([\d.]+) cm, miss ([\d.]+) cm', text)
    if (len(steps) < 55 or {side for side, _, _ in steps} != {'0', '1'}
            or any(float(miss) >= .5 for _, _, miss in steps)
            or any(a[0] == b[0] and abs(float(a[1]) - float(b[1])) > .5 for a, b in zip(steps, steps[1:]))):
        raise ValueError(f'Check planted feet in {log}')
    shared = re.findall(r'Dhaka saucer: beat ([\d.]+), miss ([\d.]+) cm, up ([\d.]+)', text)
    if (len(shared) < 6 or not float(shared[0][0]) <= 1 < 1.24 <= float(shared[-1][0])
            or any(float(error) >= .5 or float(up) <= .999 for _, error, up in shared)):
        raise ValueError(f'Check saucer contact in {log}')
    seats = [float(v) for v in re.findall(r'Dhaka cycle seat: pelvis ([\d.]+) cm', text)]
    if len(seats) != 40 or min(seats) < 46 or max(seats) > 64 or max(seats) - min(seats) > 2:
        raise ValueError(f'Check passenger seating in {log}')
    if motion:
        out = log.parent
        sequence = sorted((out / 'Motion').glob('Frame-*.png'))
        # The three cuts before dinner are at the landing, the shop and the cycle.
        # The last two are contiguous in the game's frame counter.
        expected = [*range(150, 174), *range(203, 229), *range(380, 460), *range(469, 569)]
        if [path.name for path in sequence] != [f'Frame-{n:03d}.png' for n in expected]:
            raise ValueError(f'Expected the 230 walk, stair, handoff, ride and dinner frames in {out}')
        for name, frame, _ in frames:
            shutil.copyfile(out / f'Motion/Frame-{int(frame):03d}.png', out / f'Animation-{name}.png')
        if encoder := shutil.which('ffmpeg'):
            # Allow half a second for the room lighting to switch to evening.
            # Retain the entire sequence on disk for frame-by-frame checks.
            subprocess.run([encoder, '-nostdin', '-loglevel', 'error', '-framerate', '20', '-pattern_type', 'glob',
                            '-i', str(out / 'Motion/Frame-*.png'),
                            '-vf', "select='not(between(n,130,139))',setpts=N/(20*TB)",
                            '-c:v', 'libx264', '-pix_fmt', 'yuv420p',
                            '-preset', 'fast', '-crf', '17', '-movflags', '+faststart', str(out / 'motion.mp4')],
                           check=True)
    print(f'Walk {max(hips)-min(hips):.2f} cm · {len(steps)} planted samples · '
          f'{len(shared)} shared grips · {len(seats)} seated frames')
    return {'Animation-' + name: f'{int(m)//60:02d}:{int(m)%60:02d} · frame {f}' for name, f, m in frames}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--motion', action='store_true', help='Keep all 230 frames and encode a video with FFmpeg')
    parser.add_argument('--saree', action='store_true', help='Fit the full-length saree to the same player poses')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and log')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G8'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups = [(label, 'Animation', {'Animation-' + name: s for name, s in scene.items()})
              for label, scene in SCENES.items()]
    flags = ['-DhakaG8'] + (['-DhakaG8Motion'] if args.motion else [])
    if args.saree:
        flags.append('-DhakaG8Saree')
    capture(out, 'Animation', flags, [name for _, _, shots in groups for name in shots], args.profile)
    records = animation_records(out / 'Animation.log', args.motion)
    acting_records(out / 'Animation.log')
    gallery(out, groups, records, args.profile, 'Animation')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
