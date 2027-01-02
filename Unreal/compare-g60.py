"""Audit fresh Mac release outputs against the retained G35 and G58 records."""
import argparse
import csv
import json
import runpy
import shutil
from collections import Counter
from itertools import product
from pathlib import Path

ROOT = Path(__file__).resolve().parent
DOCS = ROOT.parent / 'docs'
G58 = runpy.run_path(str(ROOT / 'compare-g58.py'))
G35 = G58['G35']
G19 = G35['G19']
G1 = G35['G1']
read, save = G58['read'], G58['save']


def load(path):
    return json.loads(path.read_text())


def coverage(root, out):
    # Exact equality includes the diagnostic failures and omission controls.
    for source, target in [('Boundaries', 'travel'), ('repeat', 'travel'), ('Returns', 'returns')]:
        assert (root / (source + '.csv')).read_bytes() == (DOCS / 'g58' / (target + '.csv')).read_bytes()
    fixed = []
    for profile, light in product(('high', 'm4'), ('day', 'rain')):
        for row in read(root / profile / light / (light + '.csv')):
            fixed.append(dict(profile=profile, condition=light, **row))
    assert fixed == read(DOCS / 'g58/fixed.csv') and len(fixed) == 32
    save(out / 'fixed.csv', fixed)

    trips = read(root / 'Boundaries.csv')
    visited = {r[k] for r in trips for k in ('from', 'to')}
    pairs = read(DOCS / 'g59/pairs.csv')[:10]
    districts = []
    for n, pair in enumerate(pairs, 48):
        assert pair['source'] == f'G{n}'
        name = 'lots.csv' if n <= 49 else 'districts.csv'
        for row in read(DOCS / f'g{n}' / name):
            district = row['district']
            held = pair['view'].rsplit(' ', 1)[0] == district
            districts.append(dict(district=district, regional_pass=f'G{n}', mode=row['mode'],
                                  crossing_sample=int(district in visited), held_pair=pair['pair'] if held else '',
                                  evidence=f'../g{n}/README.md'))
    assert len(set(r['district'] for r in districts)) == len(districts) == 150
    assert sum(r['crossing_sample'] for r in districts) == len(visited) == 53
    assert sum(bool(r['held_pair']) for r in districts) == 10
    print(Counter(r['mode'] for r in districts))
    save(out / 'districts.csv', districts)


def runs(root):
    for series in ('timing', 'loaded'):
        for take in ('run-01', 'run-02'):
            for light, profile in (product(G1['CONDITIONS'], G1['PROFILES']) if series == 'timing'
                                   else [('rain', 'High')]):
                yield series, take, profile, light, root / series / take / f'{profile}-{light}'
    for stage, take in [('before', 'run-01'), ('after', 'run-01'), ('after', 'run-02'), ('before', 'run-02')]:
        yield stage, take, 'High', 'rain', root / 'profile' / stage / take / 'High-rain'
    for light, order in [('sunset', ('before', 'after')), ('night', ('after', 'before'))]:
        for stage in order:
            yield stage, 'run-01', 'High', light, root / 'gate' / stage / f'High-{light}'


def counters(folder, key, raw, trace):
    # Keep adjacent engine rows too. The GPU and game timers can overlap.
    fields = ('FrameTime', *G1['ENGINE_TIMES'], *G1['DETAIL_TIMES'], *G1['DETAIL_COUNTS'])
    shift = trace['frame_offset']
    limit = csv.field_size_limit(16 * 1024**2)
    try:
        with (folder / 'engine.csv').open(encoding='utf-8-sig') as f:
            for i, engine in enumerate(csv.DictReader(f), 1):
                if engine['FrameTime'] == 'FrameTime':
                    break
                frame = i - shift
                if 1 <= frame <= len(raw):
                    row = raw[frame - 1]
                    yield dict(**key, frame=frame, engine_frame=i, leg=row['leg'], ms=row['ms'],
                               people=row['people'], traffic=row['traffic'],
                               **{k: engine.get(k, '') for k in fields})
    finally:
        csv.field_size_limit(limit)


def timing(root, out, prior):
    perf, matches, stalls, intervals, traces, sections = [], [], [], [], [], []
    gallery = []
    references = read(DOCS / 'g58/replay.csv')
    for series, take, profile, light, folder in runs(root):
        diagnostic = series in ('before', 'after')
        mode = ('loaded' if light == 'rain' else 'timing') if diagnostic else series
        key = dict(series=series, take=take, profile=profile, condition=light)
        reference = next(r for r in references if r['series'] == mode and r['take'] == take
                         and r['profile'] == profile and r['condition'] == light)
        old = read(prior / mode / take / folder.name / 'frames.csv')
        raw = read(folder / 'frames.csv')
        assert G58['digest'](old) == reference['g58_sha256']
        assert G58['state'](raw) == G58['state'](old), folder
        summary = G1['summarize'](folder, profile, light, True, timing_only=True)
        assert 'Apple M4' in summary['hardware'] and '17179869184 bytes' in summary['hardware']
        assert not summary['originals'] and not summary['full_poses']
        assert ('engine' in summary) == diagnostic
        trace = summary.get('engine', {})
        if diagnostic:
            traces.extend(counters(folder, key, raw, trace))
        peak = max(raw, key=lambda r: int(r['peak_bytes']))
        matches.append(dict(**key, frames=len(raw), shots=len(summary['views']),
                            g58_state_sha256=reference['g58_sha256'], state_sha256=G58['digest'](raw),
                            alignment_error_ms=trace.get('median_error_ms', '')))
        for row, other in zip(raw, old, strict=True):
            intervals.append(dict(**key, frame=row['frame'], leg=row['leg'], ms=row['ms'],
                                  g58_ms=other['ms'], peak_bytes=row['peak_bytes']))
        stalls.extend(dict(**key, **s) for s in summary['slow_frames'])
        for leg, names in [('walk', G1['ON_FOOT']), ('drive', {'drive'}), ('route', None)]:
            def stats(data):
                return G1['stats']([r for r in data if names is None or r['leg'] in names])
            before = stats(old)
            perf.append(dict(**key, leg=leg, **stats(raw), peak_mib=round(int(peak['peak_bytes']) / 2**20, 2),
                             peak_frame=peak['frame'], peak_leg=peak['leg'],
                             background_pct=summary['load']['background_pct'],
                             reductions=summary.get('reduced_effects_intervals', 0),
                             budget_misses=' '.join(summary['budget_misses']),
                             g58_p95=before['p95_ms'], g58_stalls=before['stalls_over_50ms']))
        for leg, data in summary['legs'].items():
            sections.append(dict(**key, leg=leg, **data))
        if not diagnostic:
            phases = [(int(r['frame']), r['leg']) for i, r in enumerate(raw)
                      if not i or r['leg'] != raw[i-1]['leg']]
            gallery.append(dict(**perf[-1], phases=phases, ms=[float(r['ms'] or 0) for r in raw],
                                legs={r['leg']: r for r in perf[-3:]}))
    assert sum(m['frames'] for m in matches[:18]) == 29628
    assert sum(m['shots'] for m in matches[:18]) == 216
    for name, data in [('performance', perf), ('replay', matches), ('stalls', stalls),
                       ('intervals', intervals), ('counters', traces), ('legs', sections)]:
        if data:
            save(out / (name + '.csv'), data)
    with (out / 'timing.js').open('x') as f:
        f.write('const timings = [\n')
        f.write(',\n'.join(json.dumps(r, separators=(',', ':')) for r in gallery))
        f.write('\n]\n')


def films(root, out, motion, baseline):
    """Match by event, validating every step of each clean take before cutting."""
    current = G19['build_id']()
    original = load(DOCS / 'g35/builds.json')['G35']
    control = load(DOCS / 'g58/builds.json')['final']
    assert current.keys() == control.keys() and all(current[k] == control[k] for k in control if k != 'DhakaLife')
    history = [r for r in read(DOCS / 'g35/checkpoints.csv') if r['build'] == 'G35']
    events, comparisons = [], []
    for light in G1['CONDITIONS']:
        sources = []
        for profile in G1['PROFILES']:
            name = f'{profile}-{light}'
            earlier, now = baseline / name / 'right', motion / name / 'right'
            previous = G19['read_route'](earlier, profile, light)
            rows = G19['read_route'](now, profile, light)
            expected = G35['schedule'](root / 'timing/run-01' / name / 'frames.csv')
            assert G58['state'](rows) == G58['state'](expected), now
            assert load(earlier / 'record.json')['package_sha256'] == original
            assert load(now / 'record.json')['package_sha256'] == current
            diff = G19['compare'](previous, rows)
            assert set(diff['differences']) <= {'x', 'y', 'z', 'people'}
            comparisons.append(dict(profile=profile, condition=light, frames=len(rows),
                                    seconds=diff['seconds'], camera_positions_changed=diff['camera_positions_changed'],
                                    people_changed=diff['differences'].get('people', 0),
                                    reduced_intervals=(now / 'game.log').read_text().count('Dhaka reduced effects on'),
                                    g60_movie_sha256=G19['digest'](now / 'road5.mp4'),
                                    g35_movie_sha256=G19['digest'](earlier / 'road5.mp4')))
            if profile == 'High':
                sources.insert(0, (earlier, G35['chapters'](previous)))
            sources.append((now, diff['chapters']))
            for old, row in zip(G58['state'](previous), G58['state'](rows), strict=True):
                if not row['shot']:
                    continue
                anchor = next(h for h in history if h['condition'] == light and h['profile'] == profile
                              and h['shot'] == row['shot'])
                assert all(anchor[k] == old[k] for k in old)
                changes = ' '.join(k for k in row if old[k] != row[k])
                events.append(dict(profile=profile, condition=light, second=diff['chapters'][row['shot']],
                                   changes_since_g35=changes, **row))
        target = out / f'{light}.mp4'
        assert not target.exists()
        G35['movie'](sources, target)
    assert len(events) == len(history) == 104
    for profile, light, shot in [('High', 'rain', 'handoff'), ('M4', 'day', 'drive')]:
        folder = motion / f'{profile}-{light}' / 'hud'
        assert load(folder / 'record.json')['package_sha256'] == current
        rows = G19['read_route'](folder, profile, light)
        assert all(r['hud'] == '1' and r['shoulder'] == '1' for r in rows)
        shutil.copyfile(folder / f'{shot}.jpg', out / f'hud-{light}.jpg')
    save(out / 'checkpoints.csv', events)
    save(out / 'films.csv', comparisons)
    with (out / 'builds.json').open('x') as f:
        json.dump(dict(G35=original, G58=control, G60=current), f, indent=2)
        f.write('\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--prior', type=Path, default=ROOT / 'Saved/G58')
    parser.add_argument('--baseline', type=Path, default=ROOT / 'Saved/G35/motion')
    parser.add_argument('--motion', type=Path)
    parser.add_argument('--section', choices=['coverage', 'timing', 'films'])
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.section in (None, 'coverage'):
        coverage(args.root, args.out)
    if args.section in (None, 'timing'):
        timing(args.root, args.out, args.prior)
    if args.section in (None, 'films'):
        films(args.root, args.out, args.motion or args.root / 'motion', args.baseline)
