"""Checks for the packaged replay report that do not require Unreal or a GPU."""
import csv
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

capture = runpy.run_path(str(Path(__file__).resolve().parents[1] / 'capture-g1.py'))


class CaptureTest(unittest.TestCase):
    def test_original_heads_are_opt_in(self):
        def replay(command, **options):
            user = next(arg.split('=', 1)[1] for arg in command if arg.startswith('-UserDir='))
            folder = Path(user) / 'Saved/G1'
            folder.mkdir(parents=True)
            (folder / 'frames.csv').touch()

        with TemporaryDirectory() as tmp, patch.object(Path, 'home', return_value=Path(tmp)), \
                patch('subprocess.run', side_effect=replay) as run:
            for originals in (False, True):
                capture['capture'](Path(tmp) / str(originals), 'M4', 'day', True, originals)
                command = run.call_args.args[0]
                self.assertEqual('-DhakaOriginals' in command, originals)
                self.assertIn('-DhakaShoulders', command)

    def test_profile_budgets(self):
        check = capture['budget_misses']
        route = dict(median_ms=25, p95_ms=33.33, stalls_over_50ms=8)
        peak = 4096 * 2**20
        self.assertEqual(check('M4', route, route, peak), {})
        self.assertEqual(check('M4', route, dict(p95_ms=33.34), peak), {'drive_p95': '33.33 ms'})
        slower = dict(median_ms=40, p95_ms=50)
        self.assertEqual(check('High', slower, slower, peak), {})
        self.assertEqual(check('M4', slower, route, peak + 1),
                         {'median': '25 ms', 'route_p95': '33.33 ms', 'memory': '4096 MiB'})

    def test_frame_times(self):
        rows = [{'ms': str(n)} for n in range(1, 20)]
        rows.extend([{'ms': ''}, {'ms': '50.01'}])
        self.assertEqual(capture['stats'](rows), {
            'samples': 20, 'median_ms': 10.5, 'p95_ms': 19,
            'max_ms': 50.01, 'stalls_over_50ms': 1,
        })
        for value in ('', '0', 'nan', 'inf'):
            with self.assertRaises(ValueError):
                capture['stats']([{'ms': value}])

    def test_shoulder_checkpoints(self):
        with (capture['ROOT'].parent / 'docs/g1-checkpoints.csv').open() as file:
            views = [row for row in csv.DictReader(file) if row['condition'] == 'day']
        self.assertEqual(tuple(r['shot'] for r in views), capture['SHOTS'])
        views[0]['x'] = '1.5'  # the apartment is reframed
        views.insert(0, dict(shot='portrait'))
        compare = capture['baseline_changes']
        self.assertEqual(compare(views, 'day'), {})
        views[2]['traffic'] = '0'
        views[-1]['x'] = '0'
        self.assertEqual(compare(views, 'day'), {'gate': ['traffic'], 'drive': ['x']})

    def test_same_scene(self):
        first = dict(shot='gate', x='12.5', moving='110', percent='75.0', ms='', peak_bytes='100')
        second = dict(first, percent='100.0', peak_bytes='120')
        runs = [dict(condition='day', views=[view]) for view in (first, second)]
        with TemporaryDirectory() as folder:
            out = Path(folder)
            second['moving'] = '112'
            with self.assertRaisesRegex(ValueError, 'Unmatched day views at gate'):
                capture['report'](out, runs)
            self.assertFalse((out / 'index.html').exists())
            second['moving'] = first['moving']
            capture['report'](out, runs)
            with (out / 'checkpoints.csv').open() as file:
                self.assertEqual(list(csv.DictReader(file)), [
                    dict(condition='day', shot='gate', x='12.5', moving='110'),
                ])
            self.assertNotIn('/*RUN_DATA*/', (out / 'index.html').read_text())

    def test_before_after_requires_same_camera_and_profile(self):
        runs = []
        for profile, (percent, mode) in capture['PROFILES'].items():
            view = dict(shot='portrait', x='1.1', percent=percent, performance=mode)
            runs.append(dict(profile=profile, condition='day', views=[view]))
        def previous(folder, profile, condition, shoulders):
            self.assertTrue(shoulders)
            current = next(run for run in runs if run['profile'] == profile)
            return dict(current, views=[dict(current['views'][0], **changes)])

        report = capture['report']
        with TemporaryDirectory() as folder, patch.dict(report.__globals__, summarize=previous):
            out = Path(folder)
            before = out / 'old #1'
            for changes in ({'x': '1.2'}, {'percent': '100.0'}):
                with self.assertRaisesRegex(ValueError, 'Unmatched day views at portrait'):
                    report(out, runs, before)
            self.assertFalse((out / 'index.html').exists())
            changes = {}
            report(out, runs, before)
            page = (out / 'index.html').read_text()
            self.assertIn('old%20%231/M4-day', page)
            self.assertIn('old%20%231/High-day', page)


if __name__ == '__main__':
    unittest.main()
