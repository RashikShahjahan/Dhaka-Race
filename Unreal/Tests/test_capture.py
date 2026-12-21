"""Checks for the packaged replay report that do not require Unreal or a GPU."""
import csv
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory
import unittest

capture = runpy.run_path(str(Path(__file__).resolve().parents[1] / 'capture-g1.py'))


class CaptureTest(unittest.TestCase):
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


if __name__ == '__main__':
    unittest.main()
