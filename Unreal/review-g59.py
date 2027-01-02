"""Set up one ordinary solo session in a fresh Mac user directory."""
import argparse
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile

from capture_views import CONTAINER

ROOT = Path(__file__).resolve().parent
ROUTES = ('home', 'turn', 's11', 's14', 's16', 's18', 'u36', 'u43', 'p12', 'r12', 'r37', 'b5', 'b16', 'b19')


def stage_for(build):
    if build == '35':
        supplied = os.environ.get('G35_STAGE')
        if supplied:
            return Path(supplied).resolve()
        tree = (ROOT / 'Saved/G47/baseline-scratch.txt').read_text().strip()
        return Path(tree) / 'Unreal/Saved/StagedBuilds/Mac'
    return Path(os.environ.get('G58_STAGE', ROOT / 'Saved/G58/final')).resolve()


def prepare(build, route, weather, directory):
    helper = ROOT / 'Saved/G59/native/ReviewStart'
    stage = stage_for(build)
    archive = stage / 'DhakaLife/Content/Runtime/Dhaka.dhk'
    subprocess.run([helper, archive, directory, route, weather], check=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('build', choices=('35', '58'))
    p.add_argument('route', choices=ROUTES)
    p.add_argument('weather', choices=('day', 'rain'))
    p.add_argument('profile', choices=('M4', 'High'))
    p.add_argument('--check', action='store_true', help='Verify and reload the start without launching the game')
    args = p.parse_args()
    if shutil.disk_usage(ROOT).free < 1700 * 1024**2:
        p.error('Keep at least 1700 MiB free for launch')
    stage = stage_for(args.build)
    os.environ['DHAKA_MAC_STAGE'] = str(stage)
    docs = ROOT.parent / 'docs'
    expected = (json.loads((docs / 'g47/g35-rebuild.json').read_text())['instrumented_rebuild_package_sha256']
                if args.build == '35' else json.loads((docs / 'g58/builds.json').read_text())['final'])
    if runpy.run_path(str(ROOT / 'capture-g19.py'))['build_id']() != expected:
        p.error('Wrong playable build, city or containers')
    subprocess.run(['codesign', '--verify', '--strict', stage / 'DhakaLife.app'], check=True)
    if args.check:
        with tempfile.TemporaryDirectory() as folder:
            prepare(args.build, args.route, args.weather, folder)
        return
    CONTAINER.mkdir(parents=True, exist_ok=True)
    folder = tempfile.mkdtemp(dir=CONTAINER, prefix='review-')
    prepare(args.build, args.route, args.weather, folder)
    print('Separate session saved in', folder, flush=True)
    subprocess.run([ROOT / 'PlayPackaged.command', '-UserDir=' + folder, '-solo',
                    '-DhakaProfile=' + args.profile, '-ResX=1440', '-ResY=900'], check=True, cwd=ROOT)


if __name__ == '__main__':
    main()
