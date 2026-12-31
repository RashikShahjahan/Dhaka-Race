"""Run the G19 route with each playable shoulder and with and without the HUD."""
import argparse
import json
from pathlib import Path
import runpy
import shutil

G19 = runpy.run_path(str(Path(__file__).with_name('capture-g19.py')))
G1 = G19['G1']
ROUTE = ('player_x', 'player_y', 'yaw', 'zoom', 'traffic', 'moving')


def verify(rows, side, hud, reference):
    if not rows or any(row['shoulder'] != ('1' if side == 'right' else '-1') or
                       row['hud'] != str(int(hud)) for row in rows):
        raise ValueError('Incorrect shoulder or HUD mode')
    result = G19['compare'](reference, rows)
    changed = result['differences']
    if any(field in changed for field in ROUTE):
        raise ValueError(f'Navigation or traffic changed on {side} shoulder: {changed}')
    if hud and set(changed) != {'hud'}:
        raise ValueError(f'HUD changed the scene on {side} shoulder: {changed}')
    return result


def record(output, profile, condition, build):
    baseline = None
    root = output / f'{profile}-{condition}'
    report = {}
    for side in ('right', 'left'):
        for hud in (False, True):
            name = side + ('-hud' if hud else '-clean')
            folder = root / name
            print('Recording', folder, flush=True)
            G1['capture'](folder, profile, condition, shoulders=True, fixed_shoulder=side, hud=hud)
            rows = G19['read_route'](folder, profile, condition)
            if baseline is None:
                baseline = rows
            if not hud:
                clean = rows
            result = verify(rows, side, hud, clean if hud else baseline)
            # The matrix has sixteen full movies. Keep the original checkpoint
            # JPEGs and use a smaller bitrate for the uninterrupted routes.
            ticks = G19['encode'](folder, rows, crf=27)
            if build != G19['build_id']():
                raise ValueError('Package changed during recording')
            result.update(shoulder=side, hud=hud, video_frames=ticks,
                          compared_to=side + '-clean' if hud else 'right-clean')
            report[name] = result
            (folder / 'record.json').write_text(json.dumps(dict(
                result, profile=profile, condition=condition, package_sha256=build,
                route=G1['map_reference'](), shots={r['shot']: r for r in rows if r['shot']}),
                indent=2) + '\n')
            shutil.rmtree(folder / 'Motion')
            print(len(rows), 'steps,', ticks, 'video frames', flush=True)
    (root / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=G1['PROFILES'], default='High')
    parser.add_argument('--condition', choices=G1['CONDITIONS'])
    args = parser.parse_args()
    package = G19['build_id']()
    for weather in ([args.condition] if args.condition else G1['CONDITIONS']):
        record(args.output, args.profile, weather, package)
