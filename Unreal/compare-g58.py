"""Check G58 routes, return diagnostics, fixed views and matched Road 5 replays."""
import argparse
import csv
import hashlib
import json
import math
import runpy
from collections import Counter
from itertools import product
from pathlib import Path

ROOT = Path(__file__).resolve().parent
DOCS = ROOT.parent / 'docs'
G35 = runpy.run_path(str(ROOT / 'capture-g35.py'))
G1 = G35['G1']


def read(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))


def save(path, rows):
    with path.open('x') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def native(root, out):
    owners = {}
    for n in range(48, 58):
        for row in read(DOCS / f'g{n}' / ('lots.csv' if n <= 49 else 'districts.csv')):
            assert row['district'] not in owners
            owners[row['district']] = n
    assert len(owners) == 150

    def pair(row):
        return tuple(sorted((owners[row['from']], owners[row['to']])))

    sections = (root / 'streets.csv').read_text().split('link,')
    edges, strips, obstacles = [list(csv.DictReader(('link,' + s).splitlines())) for s in sections[1:]]
    inventory = Counter(map(pair, edges))
    save(out / 'strips.csv', strips)
    save(out / 'obstacles.csv', obstacles)
    print(len(edges), 'crossings on', len({r['link'] for r in edges}), 'links')
    rows = read(root / 'travel.csv')
    assert len(rows) == 260 and rows == read(root / 'repeat.csv')
    assert all(r['pass'] == '1' and r['off_surface'] == '0' for r in rows)
    routes = []
    for link in dict.fromkeys(r['link'] for r in rows):
        visits = [r for r in rows if r['link'] == link]
        sides = [r for r in strips if r['link'] == link]
        assert {r['side'] for r in sides} == {'1', '-1'}
        assert len(sides) == 2
        a, b = visits[0]['from'], visits[0]['to']
        for drive, rain, reverse in product('01', '01', (False, True)):
            legs = [r for r in visits if r['drive'] == drive and r['rain'] == rain and
                    (float(r['start_m']) > float(r['end_m'])) == reverse]
            path = [a, b]
            if drive == '1' and link == '127401':
                path.insert(1, 'Agargaon')
            if reverse:
                path.reverse()
            assert [(r['from'], r['to']) for r in legs] == list(zip(path, path[1:]))
            assert all(int(r['steps']) >= int(r['cross_step']) > 1 for r in legs)
            assert all(int(r[k + '_common']) and not int(r[k + '_changed'])
                       for k in ('cast', 'trees', 'roofs') for r in legs)
        drive = next(r for r in visits if r['drive'] == '1')
        routes.append(dict(view=2 * len(routes) + 1, link=link, first=a, last=b, region_a=owners[a],
                           region_b=owners[b], road_edges_in_group=inventory[pair(visits[0])],
                           walk_start=visits[0]['start_m'], walk_end=visits[0]['end_m'],
                           drive_start=drive['start_m'], drive_end=drive['end_m'],
                           via=drive['to'] if drive['to'] != b else ''))
    assert len(routes) == len(inventory) == 32
    for drive in '01':
        assert {pair(r) for r in rows if r['drive'] == drive} == set(inventory)
    save(out / 'routes.csv', routes)
    save(out / 'travel.csv', rows)

    returns = read(root / 'returns-final.csv')
    for old in read(DOCS / 'g57/returns.csv'):
        offset = '0.32' if old['side'] == 'left' else '-0.32'
        matches = [r for r in returns if r['link'] == old['link'] and r['start_m'] == old['start_metres']
                   and r['outer_enabled'] == old['outer_enabled'] and r['kerb_offset'] == offset
                   and r['omitted_site'] == '-1']
        assert len(matches) == 1
        for k, original in [('steps', 'steps'), ('end_m', 'end_metres'), ('turn', 'turn_step'),
                            ('first_off_paving', 'first_step_off_paving')]:
            assert matches[0][k] == old[original], (old, matches)
    assert len(returns) == 65
    controls = [r for r in returns if r['omitted_site'] != '-1']
    assert len(controls) == 7 and all(r['pass_at_cap'] == '1' for r in controls)
    for r in controls:
        offset = '0.2' if r['link'] == '114431' else '0.44'
        assert any(other['link'] == r['link'] and other['start_m'] == r['start_m'] and
                   other['kerb_offset'] == offset and other['outer_enabled'] == '1' and
                   other['pass_at_cap'] == '1' and other['omitted_site'] == '-1' for other in returns)
    save(out / 'returns.csv', returns)


def cameras(root, out):
    fixed = read(DOCS / 'g34/cameras.csv')
    assert len(fixed) == 16
    records = []
    for profile in ('high', 'm4'):
        for condition in ('day', 'rain'):
            current = read(root / profile / condition / f'{condition}.csv')
            for r, old in zip(current, [v for v in fixed if v['condition'] == condition], strict=True):
                assert all(r[k] == old[k] for k in r), (r, old)
                records.append(dict(profile=profile, condition=condition, **r))
    save(out / 'fixed.csv', records)
    poses = []
    for condition in ('day', 'rain'):
        views = read(root / 'lenses' / condition / f'{condition}.csv')
        assert len(views) == 64
        for i, row in enumerate(views):
            assert int(row['frame']) == i + 1
            assert row['district'] == ('Reverse' if i % 2 else 'Forward')
            assert int(row['minute']) == (480 if condition == 'day' else 67210)
            assert float(row['rain']) == (condition == 'rain')
            assert int(row['traffic']) or (condition == 'day' and i in (8, 9))
            if i % 2:
                # Catch views aimed at the endpoints with the eye pulled
                # behind the path, as in the first inspection build.
                a, b = views[i-1], row
                dist = math.dist([float(a[k]) for k in 'xyz'], [float(b[k]) for k in 'xyz'])
                assert abs(dist / .08 - 26) < .08
                assert all(abs(float(a[k]) + float(b[k])) < .0001 for k in ('fx', 'fz'))
            if condition == 'rain':
                assert all(row[k] == poses[i][k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz'))
        poses.extend(dict(condition=condition, **r) for r in views)
    save(out / 'cameras.csv', poses)


def state(rows):
    return [{k: v for k, v in row.items() if k not in ('ms', 'peak_bytes')} for row in rows]


def digest(rows):
    data = json.dumps(state(rows), sort_keys=True, separators=(',', ':'))
    return hashlib.sha256(data.encode()).hexdigest()


def replay(root, out, prior):
    perf, matches, stalls, checks, peaks, samples = [], [], [], [], [], []
    reference = read(DOCS / 'g57/replay.csv')
    history = read(DOCS / 'g35/checkpoints.csv')
    for series in ('road5', 'timing', 'loaded'):
        for take in ([''] if series == 'road5' else ['run-01', 'run-02']):
            for profile, condition in ([('High', 'rain')] if series == 'loaded' else
                                       product(G1['PROFILES'], G1['CONDITIONS'])):
                folder = root / series / take / f'{profile}-{condition}'
                old_mode = 'loaded' if series == 'loaded' else 'timing'
                raw = read(folder / 'frames.csv')
                old = read(prior / old_mode / (take or 'run-01') / folder.name / 'frames.csv')
                key = dict(series=series, take=take or 'visual', profile=profile, condition=condition)
                baseline = next(r for r in reference if r['series'] == ('G57 loaded' if series == 'loaded' else 'G57 standard')
                                and r['take'] == (take or 'run-01') and r['profile'] == profile and r['condition'] == condition)
                assert digest(old) == baseline['g57_state_sha256']
                assert state(raw) == state(old), folder
                shots = [r for r in raw if r['shot']]
                assert len(shots) == 12
                matches.append(dict(**key, frames=len(raw), shots=len(shots), g57_sha256=digest(old), g58_sha256=digest(raw)))
                result = G1['summarize'](folder, profile, condition, True, timing_only=bool(take))
                peak = max(raw, key=lambda r: int(r['peak_bytes']))
                over = next((r for r in raw if int(r['peak_bytes']) > 4096 * 2**20), {})
                mib = round(int(peak['peak_bytes']) / 2**20, 2)
                peaks.append(dict(**key, peak_mib=mib, frame=peak['frame'], leg=peak['leg'], first_over=over.get('frame', '')))
                for leg in ('walk', 'drive', 'route'):
                    def stats(data):
                        if leg == 'route':
                            return G1['stats'](data)
                        legs = G1['ON_FOOT'] if leg == 'walk' else {'drive'}
                        return G1['stats']([r for r in data if r['leg'] in legs])
                    then = stats(old)
                    perf.append(dict(**key, leg=leg, **stats(raw), peak_mib=mib,
                                     background_pct=result.get('load', {}).get('background_pct', ''),
                                     reductions=result.get('reduced_effects_intervals', ''),
                                     budget_misses=' | '.join(result['budget_misses']) if take else 'visual only',
                                     g57_p95=then['p95_ms'], g57_stalls=then['stalls_over_50ms']))
                stalls.extend(dict(**key, **s) for s in result['slow_frames'])
                if profile == 'High' and condition == 'rain':
                    for a, b in zip(raw, old):
                        if int(a['frame']) in (266, 267, 268, 551, 695, 1391, 1443) or max(float(r['ms'] or 0) for r in (a,b)) > 50:
                            samples.append(dict(**key, frame=a['frame'], leg=a['leg'], people=a['people'],
                                                traffic=a['traffic'], ms=a['ms'], g57_ms=b['ms']))
                if series == 'road5':
                    schedule = G35['schedule'](folder / 'frames.csv')
                    times = G35['chapters'](schedule)
                    for r in history:
                        if r['condition'] != condition or r['profile'] != profile:
                            continue
                        # The older G19 drive can reach a named shot on a different tick.
                        now = next(v for v in schedule if v['shot'] == r['shot'])
                        diff = [k for k in now if k in r and now[k] != r[k]]
                        checks.append(dict(reference=r['build'], profile=profile, condition=condition,
                                           reference_frame=r['frame'], reference_second=r['second'],
                                           second=times[r['shot']], changes=' '.join(diff), **state([now])[0]))
    assert len(checks) == len(history) == 156
    for name, rows in [('performance', perf), ('replay', matches), ('stalls', stalls), ('memory', peaks),
                       ('rain', samples), ('checkpoints', checks)]:
        if rows:
            save(out / (name + '.csv'), rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--prior', type=Path, default=ROOT / 'Saved/G57')
    parser.add_argument('--section', choices=('native', 'cameras', 'replay'))
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.section in (None, 'native'):
        native(args.root, args.out)
    if args.section in (None, 'cameras'):
        cameras(args.root, args.out)
    if args.section in (None, 'replay'):
        replay(args.root, args.out, args.prior)
