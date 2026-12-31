"""Watch the school rush and evening adda at normal walking speed."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile

from capture_views import CONTAINER, ROOT, capture, district_records, gallery

VIEWS = {'G32-01': 'Banasree school', 'G32-02': 'Old Dhaka tea'}
FRAMES = 120


def crowd_records(log):
    records = district_records(log, VIEWS, 'G32')
    with log.with_suffix('.csv').open() as stream:
        takes = [(int(row['frame']), int(row['minute']), float(row['rain'])) for row in csv.DictReader(stream)]
    if takes != [(1, 460, 0), (2, 1100, 0)]:
        raise ValueError(f'Unexpected school or evening tea schedule in {log}')
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G32'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    shots = [f'Motion/Frame-{i:03d}' for i in range(1, 2 * FRAMES + 1)]
    capture(out, 'crowd', ['-DhakaG32'], shots, args.profile)
    records = crowd_records(out / 'crowd.log')
    subprocess.run(['ffmpeg', '-nostdin', '-v', 'error', '-framerate', '20', '-start_number', '1',
                    '-i', str(out / 'Motion/Frame-%03d.png'), '-c:v', 'libx264', '-pix_fmt', 'yuv420p',
                    '-crf', '18', '-movflags', '+faststart', str(out / 'motion.mp4')], check=True)
    groups = []
    for i, (key, title) in enumerate(VIEWS.items()):
        frames = {shots[i * FRAMES + j]: f'{j/20:.1f} s' for j in (10, 40, 70, 100)}
        groups.append((f'{title} · {records[key]}', 'crowd', frames))
    gallery(out, groups, {}, args.profile, 'Crowd composition')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
