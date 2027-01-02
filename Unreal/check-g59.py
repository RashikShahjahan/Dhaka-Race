"""Check the blind kit against the comparison records. Optional offline ZIP."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
from zipfile import ZipFile

DOCS = Path(__file__).resolve().parents[1] / 'docs'
KIT = DOCS / 'g59'
PLAYER = KIT / 'player'


def check(logs):
    deck = json.loads((PLAYER / 'deck.js').read_text().split('=', 1)[1].strip().removesuffix(';'))
    rows = list(csv.DictReader((KIT / 'pairs.csv').read_text().splitlines()))
    assert len(deck) == len(rows) == 16
    assert sorted(map(sorted, deck)) == sorted(sorted((r['G35'], r['G58'])) for r in rows)
    assert len(set(sum(deck, []))) == 32
    assert {r['source'] for r in rows[:10]} == {f'G{i}' for i in range(48, 58)}
    controls = {r['view']: r for r in csv.DictReader((DOCS / 'g47/g35-g47-cameras.csv').read_text().splitlines())
                if r['weather'] == 'day' and r['profile'] == 'M4' and r['pass_name'] == 'first'}
    assert len(controls) == 3
    builds = json.loads((KIT / 'builds.json').read_text())
    for tag, record in [('35', 'g47/g35-rebuild.json'), ('58', 'g58/builds.json')]:
        ref = json.loads((DOCS / record).read_text())['final' if tag == '58' else 'instrumented_rebuild_package_sha256']
        assert builds[tag].keys() == ref.keys()
        assert all(builds[tag][k] == value for k, value in ref.items() if k != 'DhakaLife')
    traces = []
    for path in logs:
        lines = re.findall('Display: G59 (.+)', path.read_text())
        assert len(lines) == 16 * 61
        traces.append(lines)
    if traces:
        assert traces[0] == traces[1]
    for i, row in enumerate(rows):
        frames, fps = int(row['frames']), int(row['fps'])
        if traces:
            group = traces[0][61*i:61*i+frames]
            assert all(r.startswith(f'{i} {k} 480 0.000 ') for k, r in enumerate(group))
            assert hashlib.sha256(('\n'.join(group)+'\n').encode()).hexdigest() == row['camera_sha256']
            assert group[30].split()[2:] == [row[k] for k in list(row)[9:]]
        if row['source'] == 'G47':
            ref = controls.pop(row['view'])
            assert all(float(row[k]) == float(ref[k]) for k in 'minute rain x y z fx fy fz ux uy uz fov'.split())
            assert ref['g35_traffic'] == row['traffic']
        for key in ['G35', 'G58']:
            assert re.fullmatch('[a-f0-9]{10}', row[key])
            path = PLAYER / 'clips' / (row[key] + '.mp4')
            video, = json.loads(subprocess.check_output([
                'ffprobe', '-v', 'error', '-count_frames', '-show_streams', '-of', 'json', path]))['streams']
            assert video['codec_name'] == 'h264' and video['pix_fmt'] == 'yuv420p'
            assert (video['width'], video['height']) == (1120, 700)
            assert int(video['nb_read_frames']) == frames and video['r_frame_rate'] == f'{fps}/1'
            assert abs(float(video['duration']) - frames / fps) < .001
    assert not controls
    print('16 matches, three historical lenses, 32 silent H.264 streams verified')
    return deck


def bundle(target, deck):
    files = [PLAYER / name for name in ('review.html', 'style.css', 'deck.js', 'review.js')]
    files += [PLAYER / 'clips' / (key + '.mp4') for pair in deck for key in pair]
    files += [DOCS / 'g46' / condition / f'{i:02}.jpg'
              for condition in ('m4-day', 'm4-rain', 'high-day', 'high-rain') for i in range(1, 17)]
    if shutil.disk_usage(target.parent).free < 1800*1024**2:
        raise RuntimeError('Keep room for the bundle')
    with ZipFile(target, 'x') as archive:
        for file in files:
            archive.write(file, file.relative_to(DOCS))
    with ZipFile(target) as archive:
        assert len(archive.namelist()) == 100 and archive.testzip() is None
    print('Extract and open g59/player/review.html')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--logs', type=Path, nargs=2, default=[], metavar=('BASE', 'CURRENT'))
    parser.add_argument('--bundle', type=Path)
    args = parser.parse_args()
    deck = check(args.logs)
    if args.bundle:
        bundle(args.bundle, deck)
