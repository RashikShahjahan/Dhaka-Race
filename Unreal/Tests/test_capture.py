"""Checks for the packaged replay report that do not require Unreal or a GPU."""
import csv
import json
from pathlib import Path
import runpy
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock, patch

capture = runpy.run_path(str(Path(__file__).resolve().parents[1] / 'capture-g1.py'))
with patch.object(sys, 'path', [str(capture['ROOT']), *sys.path]):
    transport = runpy.run_path(str(capture['ROOT'] / 'capture-g5.py'))
    streets = runpy.run_path(str(capture['ROOT'] / 'capture-g6.py'))
    interiors = runpy.run_path(str(capture['ROOT'] / 'capture-g7.py'))
    from capture_views import district_records, verify_cameras
    distance = runpy.run_path(str(capture['ROOT'] / 'capture-g22.py'))
    night = runpy.run_path(str(capture['ROOT'] / 'capture-g31.py'))
    crowd = runpy.run_path(str(capture['ROOT'] / 'capture-g32.py'))
    water = runpy.run_path(str(capture['ROOT'] / 'capture-g30.py'))
    air = runpy.run_path(str(capture['ROOT'] / 'capture-g18.py'))
    life = runpy.run_path(str(capture['ROOT'] / 'capture-g17.py'))
    skyline = runpy.run_path(str(capture['ROOT'] / 'capture-g16.py'))
    identity = runpy.run_path(str(capture['ROOT'] / 'capture-g15.py'))
    rollout = runpy.run_path(str(capture['ROOT'] / 'compare-g34.py'))
    guide = runpy.run_path(str(capture['ROOT'] / 'capture-g10.py'))
    animation = runpy.run_path(str(capture['ROOT'] / 'capture-g8.py'))
    rig = runpy.run_path(str(capture['ROOT'] / 'capture-g26.py'))
    camera = runpy.run_path(str(capture['ROOT'] / 'capture-g33.py'))
    showcase = runpy.run_path(str(capture['ROOT'] / 'capture-g19.py'))
    polish = runpy.run_path(str(capture['ROOT'] / 'capture-g35.py'))
    clothes = runpy.run_path(str(capture['ROOT'] / 'capture-g41.py'))
    people = runpy.run_path(str(capture['ROOT'] / 'capture-g40.py'))
    utilities = runpy.run_path(str(capture['ROOT'] / 'capture-g39.py'))
    pilot = runpy.run_path(str(capture['ROOT'] / 'capture-g47.py'))


class CaptureTest(unittest.TestCase):
    def test_clothing_comparison(self):
        rows = []
        for shot, actors in enumerate(clothes['CAST'], 1):
            for actor in actors:
                design = clothes['DESIGNS'][actor]
                phase = {6: .71, 9: .18, 10: .68, 12: .71}.get(shot, .21)
                bag = actor == 59 or (shot == 6 and actor == 22)
                umbrella = shot in (11, 12) and actor == 76
                rows.append(f'G41 view {shot} actor {actor} design {design} layers {int(design != 11)} '
                            f'bag {int(bag)} umbrella {int(umbrella)} phase {phase:.2f}')
        with TemporaryDirectory() as folder:
            path = Path(folder) / 'test.log'
            path.write_text('\n'.join(rows))
            clothes['check'](path, False, True)
            for before, after in [('design 21', 'design 9'), ('layers 1', 'layers 0'), ('bag 1', 'bag 0'),
                                  ('umbrella 1', 'umbrella 0'), ('phase 0.68', 'phase 0.18')]:
                path.write_text('\n'.join(rows).replace(before, after, 1))
                with self.assertRaises(ValueError):
                    clothes['check'](path, False, True)

    def test_neighbour_identity_and_detail(self):
        trio = ['0 8 31', '69 11 48', '45 49 74']
        other = ['59 9 62', '138 48 67', '9 25 62']
        groups = [trio, trio[1:] + trio[:1], trio[2:] + trio[:2], other, other, trio[2:] + trio[:2]]
        groups.extend([[trio[1]]] * 5)
        rows = []
        for i, group in enumerate(groups):
            for actor in group:
                who, design, age = actor.split()
                size = [600]*6 + [90, 150, 280, 2100, 2100]
                weight = [1]*6 + [0, .33, 1, 1, 1]
                lod = [0]*9 + [2, 1]
                rows.append(f'G40 view {i+1} resident {who} design {design} age {age} pixels {size[i]} '
                            f'detail {weight[i]:.3f} LOD {lod[i]} seated {int(i == 5)}')
        with TemporaryDirectory() as folder:
            path = Path(folder) / 'test.log'
            path.write_text('\n'.join(rows))
            self.assertEqual(len(people['neighbours'](path)), 23)
            for before, after in [('design 8 ', 'design 9 '), ('seated 1', 'seated 0'),
                                  ('LOD 2', 'LOD 1'), ('pixels 150', 'pixels 110')]:
                path.write_text('\n'.join(rows).replace(before, after, 1))
                with self.assertRaises(ValueError):
                    people['neighbours'](path)

    def test_utility_comparison_checks_both_driver_views(self):
        shots = utilities['SHOTS']
        self.assertEqual(list(shots.values())[-2:], ['Drive east', 'Drive west'])
        benchmark = {'G1': {'PROFILES': ['High']}, 'build_id': lambda: {'game': 'same'}}

        def record(folder, name, flags, views, profile):
            wet = name.endswith('Rain')
            self.assertEqual('-DhakaOriginalUtilities' in flags, name.startswith('Original'))
            self.assertIn('-DhakaG39', flags)
            self.assertIn('-DhakaG1=rain' if wet else '-DhakaG1=day', flags)
            rows = []
            for i, view in enumerate(views.values(), 1):
                x = 2 if changed and name == 'Rain' and view == 'Drive west' else 1
                rows.append(f'District {view} frame {i} minute {67210 if wet else 480} rain {int(wet)} '
                            f'traffic 3 eye {x} 2 3 forward 1 0 0\n')
            (folder / f'{name}.log').write_text(''.join(rows))

        def compare():
            utilities['comparison_gallery']('G39', 'Utilities', shots, '-DhakaOriginalUtilities', '')

        for changed in (False, True):
            with TemporaryDirectory() as folder, patch.object(sys, 'argv', ['test', str(Path(folder) / 'gallery')]), \
                    patch('capture_views.capture', record), patch('runpy.run_path', return_value=benchmark):
                if changed:
                    with self.assertRaisesRegex(ValueError, 'traffic changed in Rain'):
                        compare()
                else:
                    compare()
                    self.assertTrue((Path(folder) / 'gallery/build.json').is_file())

    def test_regional_pass_keeps_proposals_and_controls_separate(self):
        def record(root, name, flags, shots, profile, *, engine_csv):
            self.assertFalse(engine_csv)
            self.assertIn('-DhakaHideSigns', flags)
            self.assertIn('-Dhaka' + series, flags)
            self.assertEqual('original' == mode, originals.issubset(flags))
            self.assertEqual('study' == mode, study in flags)
            self.assertEqual(list(shots), [f'{series}-{i:02}' for i in range(1, len(shots)+1)])
            minute = 1350 if series == 'G53' else 480
            self.assertIn('-DhakaG1=night' if series == 'G53' else '-DhakaG1=day', flags)
            lines = [f'District {view} frame {i} minute {minute} rain 0 traffic 9 eye 1 2 3 forward 1 0 0\n'
                     for i, view in enumerate(shots.values(), 1)]
            if changed:
                lines[-1] = lines[-1].replace('traffic 9', 'traffic 8')
            (root / 'views.log').write_text(''.join(lines))

        for script, series, layers, study in (
                ('capture-g48.py', 'G46', ('Homes', 'Plots'), '-DhakaEasternStudy'),
                ('capture-g48.py', 'G48', ('Homes', 'Plots'), '-DhakaEasternStudy'),
                ('capture-g56.py', 'G56', ('Landing', 'Yard'), '-DhakaRiverStudy'),
                ('capture-g57.py', 'G57', ('Lane', 'Horizon'), '-DhakaOuterStudy'),
                ('capture-g55.py', 'G55', ('Planting', 'Highway'), '-DhakaNorthernStudy'),
                ('capture-g54.py', 'G54', ('Offices', 'Interchange'), '-DhakaSoutheastStudy'),
                ('capture-g53.py', 'G53', ('Lobbies', 'Rail'), '-DhakaLakesideStudy'),
                ('capture-g52.py', 'G52', ('Shopping', 'Freight'), '-DhakaCentralStudy'),
                ('capture-g51.py', 'G51', ('Gardens', 'Trading'), '-DhakaWesternStudy'),
                ('capture-g50.py', 'G50', ('Balconies', 'Spans'), '-DhakaNorthwestStudy'),
                ('capture-g49.py', 'G49', ('Lanes', 'Workshops'), '-DhakaHistoricStudy')):
            originals = {'-DhakaOriginal' + layer for layer in layers}
            with TemporaryDirectory() as tmp, patch('capture_views.CONTAINER', Path(tmp)), \
                    patch('capture_views.capture', record), patch('capture_views.gallery'), \
                    patch('capture_views.runpy', run_path=Mock(return_value={'build_id': lambda: {}})):
                modes = ['g35'] if series == 'G46' else ['original', 'release', 'study', 'study']
                for i, mode in enumerate(modes):
                    changed = i == 3
                    args = [script, str(Path(tmp)/str(i)), '--mode', mode]
                    if series == 'G53':
                        args.extend(('--weather', 'night'))
                    if i:
                        args.extend(('--before', str(Path(tmp)/'0/views.csv')))
                    with patch.object(sys, 'argv', args):
                        if changed:
                            with self.assertRaisesRegex(ValueError, 'differs from the control'):
                                runpy.run_path(str(capture['ROOT']/script), run_name='__main__')
                        else:
                            runpy.run_path(str(capture['ROOT']/script), run_name='__main__')

    def test_crowd_takes_include_school_and_evening_tea_with_traffic(self):
        with TemporaryDirectory() as folder:
            log = Path(folder) / 'crowd.log'
            rows = ('District Banasree school frame 1 minute 460 rain 0 traffic 3 eye 1 2 3 forward 1 0 0\n'
                    'District Old Dhaka tea frame 2 minute 1100 rain 0 traffic 7 eye 2 3 4 forward 0 0 1\n')
            log.write_text(rows)
            self.assertEqual(len(crowd['crowd_records'](log)), 2)
            for old, new in [('460', '510'), ('1100', '480'), ('traffic 7', 'traffic 0'),
                             ('Old Dhaka tea', 'Banasree school'), ('rain 0', 'rain 1')]:
                log.write_text(rows.replace(old, new))
                with self.assertRaises(ValueError):
                    crowd['crowd_records'](log)

    def test_closing_uses_same_camera_and_ends_service_before_dimming(self):
        with TemporaryDirectory() as folder:
            log = Path(folder) / 'night.log'
            rows = ''
            for i, name in enumerate(night['VIEWS']):
                minute = night['MINUTES'][i//2]
                rows += (f'District {name} frame {i+1} minute {minute} rain 0 traffic 3 eye 1 2 3 forward 1 0 0\n'
                         f'G31 view {i+1} open {int(minute <= 1310)} power {(1, .5, 0, 1, 1)[i//2]}\n')
            log.write_text(rows)
            self.assertEqual(len(night['night_records'](log)), 10)
            for wrong in (rows.replace('open 0', 'open 1'), rows.replace('power 0.5', 'power 0.1'),
                          rows.replace('eye 1', 'eye 2', 1), rows.replace('view 6', 'view 5')):
                log.write_text(wrong)
                with self.assertRaises(ValueError):
                    night['night_records'](log)

    def test_water_checks_depth_runoff_and_dry_views(self):
        read = water['water_records']
        dry = ''.join(f'G30 view {i} depth 0.00 cm streams 0\n' for i in range(1, 9))
        flood = dry.replace('3 depth 0.00', '3 depth 12.00')
        rain = flood.replace('4 depth 0.00 cm streams 0', '4 depth 0.00 cm streams 2')
        self.assertEqual(read(dry, 'day')['Zindabahar Lane'], (0, 0))
        self.assertEqual(read(rain, 'rain')['Road 5 awning'], (0, 2))
        for log, condition in [(rain, 'day'), (flood, 'rain'), (rain.replace('12.00', '11.99'), 'rain'),
                               (rain + rain, 'rain')]:
            with self.assertRaises(ValueError):
                read(log, condition)

    def test_resident_approach_checks_identity_blend_and_lods(self):
        with TemporaryDirectory() as folder:
            log = Path(folder) / 'Resident.log'
            rows = ''.join(f'Dhaka G26 shot {i} resident 0 design 12 pixels {px} detail {weight} LOD {lod}\n'
                           for i, (px, weight, lod) in enumerate(zip(
                               (95, 160, 290, 750, 2000, 2000), (0, .42, 1, 1, 1, 1), '000021')))
            log.write_text(rows)
            self.assertEqual(len(rig['resident_records'](log)), 6)
            for old, new in [('design 12', 'design 13'), ('detail 0.42', 'detail 0'),
                             ('LOD 2', 'LOD 1'), ('pixels 2000', 'pixels 1999')]:
                log.write_text(rows.replace(old, new, 1))
                with self.assertRaises(ValueError):
                    rig['resident_records'](log)

    def test_showcase_uses_simulated_time_and_reports_camera_changes(self):
        row = dict(leg='corner', minute='480', width='1440', height='900', percent='100.0',
                   performance='0', rain='0', wetness='0', puddles='0', fog='0', x='10', people='23')
        before = [dict(row, frame='1', shot='', step_s='0.1000'),
                  dict(row, frame='2', shot='junction', step_s='0.0500')]
        after = [dict(before[0], people='24'), dict(before[1], x='11')]
        result = showcase['compare'](before, after)
        self.assertEqual(result['chapters']['junction'], .1)
        self.assertEqual(result['seconds'], .15)
        self.assertEqual(result['camera_positions_changed'], 1)
        self.assertEqual(result['differences'], {'people': 1, 'x': 1})
        for key in ('frame', 'leg', 'step_s', 'minute', 'rain', 'shot', 'percent'):
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, 'mismatch'):
                showcase['compare'](before, [after[0], dict(after[1], **{key: 'changed'})])
        with self.assertRaisesRegex(ValueError, 'lengths'):
            showcase['compare'](before, after[:1])

    def test_stream_retains_no_jpeg_backlog_and_rejects_missing_frames(self):
        game = Mock()
        game.poll.return_value = 0

        def encode(folder, rows, *, source, **options):
            return [source(i) for i in rows]

        with TemporaryDirectory() as tmp, patch.dict(polish['G19'], encode=encode):
            folder = Path(tmp)
            for i in (1, 2):
                (folder / f'{i:04d}.jpg').write_bytes(bytes([i]))
            with patch('shutil.disk_usage') as usage:
                usage.return_value.free = 0
                with self.assertRaisesRegex(RuntimeError, 'space'):
                    polish['stream_movie'](game, folder, folder, [1])
                self.assertTrue((folder / '0001.jpg').exists())
                usage.return_value.free = 1024**3
                (folder / '0101.jpg').touch()
                with self.assertRaisesRegex(RuntimeError, 'Slow encoder'):
                    polish['stream_movie'](game, folder, folder, [1])
                (folder / '0101.jpg').unlink()
                self.assertEqual(polish['stream_movie'](game, folder, folder, [1, 2]),
                                 [bytes([1]), bytes([2])])
                self.assertFalse(list(folder.iterdir()))
                with self.assertRaisesRegex(RuntimeError, 'Missing frame'):
                    polish['stream_movie'](game, folder, folder, [3])

    def test_movie_schedule_uses_previous_leg_and_rejects_missing_steps(self):
        with TemporaryDirectory() as tmp, patch.dict(polish['G19'], SHOTS=['junction', 'driver']):
            timing = Path(tmp) / 'frames.csv'
            corner = ''.join(f'{i},corner,\n' for i in range(1, 157))
            timing.write_text('frame,leg,shot\n' + corner + '157,drive,driver\n158,drive,\n')
            rows = polish['schedule'](timing)
            self.assertEqual(rows[155]['shot'], 'junction')
            self.assertEqual([rows[i]['step_s'] for i in (0, 155, 156, 157)],
                             ['0.0500', '0.1000', '0.1000', '0.0500'])
            timing.write_text('frame,leg,shot\n' + corner + '158,drive,driver\n')
            with self.assertRaisesRegex(ValueError, 'Unexpected frame'):
                polish['schedule'](timing)

    def test_comparison_realigns_each_cut_after_a_longer_walk(self):
        walk = dict(step_s='0.1000', shot='')
        gate = dict(walk, shot='gate')
        seat = dict(step_s='0.0500', shot='driver')
        turn = dict(seat, shot='drive')
        chapters = polish['chapters']
        self.assertEqual(chapters([gate, walk, seat, turn]), dict(gate=0, driver=.2, drive=.25))
        self.assertEqual(chapters([gate, seat, turn]), dict(gate=0, driver=.1, drive=.15))

    def test_camera_allows_shoulder_motion_and_rejects_hud_or_route_drift(self):
        verify = camera['verify']
        right = dict(leg='corner', minute='480', width='1440', height='900', percent='100.0',
                     performance='0', rain='0', wetness='0', puddles='0', fog='0', x='10', people='23',
                     frame='1', shot='', step_s='0.1000', shoulder='1', hud='0', yaw='40', traffic='4')
        left = dict(right, x='11', people='21', shoulder='-1')
        self.assertEqual(verify([left], 'left', False, [right])['camera_positions_changed'], 1)
        verify([dict(left, hud='1')], 'left', True, [left])
        for field in ('x', 'yaw', 'traffic', 'hud', 'shoulder'):
            with self.subTest(field=field), self.assertRaises(ValueError):
                verify([dict(dict(left, hud='1'), **{field: 'changed'})], 'left', True, [left])
        with self.assertRaises(ValueError):
            verify([dict(left, yaw='42')], 'left', False, [right])

    def test_repeat_keeps_workers_running_across_launches(self):
        main = capture['main']
        with TemporaryDirectory() as tmp, patch('builtins.print'):
            root = Path(tmp)
            out = root / 'series'
            archive = root / 'Content/Runtime/Dhaka.dhk'
            archive.parent.mkdir(parents=True)
            archive.write_bytes(b'city')
            runs = []

            def record(args, folder):
                self.assertFalse((out / 'background.json').exists())
                self.assertTrue((folder / 'map.json').is_file())
                runs.append(folder.name)

            with patch.dict(main.__globals__, ROOT=root, map_reference=dict, run_replays=record), \
                    patch.object(sys, 'argv', ['capture-g1.py', '--cpu-workers', '1', '--repeat', '3',
                                               '--output', str(out)]):
                main()
            self.assertEqual(runs, ['run-01', 'run-02', 'run-03'])
            self.assertEqual(len(json.loads((out / 'background.json').read_text())['compressions']), 1)

    def test_outdoor_tail_pools_measured_street_frames(self):
        rows = [dict(leg='drive', ms='18') for _ in range(98)]
        rows.extend(dict(leg=leg, ms=ms) for leg, ms in [
            ('gate', ''), ('corner', '50'), ('board', '74'), ('dining', '115'), ('done', '150')])
        self.assertEqual(capture['outdoor_stats'](rows), {
            'samples': 100, 'median_ms': 18, 'p95_ms': 18, 'p99_ms': 50,
            'max_ms': 74, 'over_16_67_ms': 100, 'over_33_33_ms': 2, 'stalls_over_50ms': 1,
        })
        self.assertEqual(capture['stats'](rows)['stalls_over_50ms'], 3)
        self.assertEqual(capture['outdoor_stats'](rows, on_foot=True), {
            'samples': 2, 'median_ms': 62, 'p95_ms': 74, 'p99_ms': 74,
            'max_ms': 74, 'over_16_67_ms': 2, 'over_33_33_ms': 2, 'stalls_over_50ms': 1,
        })

    def test_slow_frames_keep_bursts_and_shutdown_separate(self):
        rows = [dict(frame=str(i), leg=leg, ms=ms) for i, (leg, ms) in enumerate([
            ('gate', ''), ('board', '50'), ('drive', '50.001'), ('drive', '64'), ('done', '52')])]
        spikes = capture['slow_frames'](rows)
        self.assertEqual(len(spikes), capture['stats'](rows)['stalls_over_50ms'])
        self.assertEqual(spikes, [dict(frame=2, leg='drive', ms=50.001),
                                  dict(frame=3, leg='drive', ms=64),
                                  dict(frame=4, leg='done', ms=52)])

    def test_background_work_stops_on_capture_failure(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            city = root / 'city'
            with capture['background_work'](0, city, root):
                self.assertFalse((root / 'background.json').exists())
            city.write_bytes(b'x' * 300000)
            with self.assertRaisesRegex(RuntimeError, 'launch failed'):
                with capture['background_work'](2, city, root):
                    raise RuntimeError('launch failed')
            report = json.loads((root / 'background.json').read_text())
            self.assertEqual(report['block_bytes'], 256 * 1024)
            self.assertEqual(len(report['compressions']), 2)

    def test_neighbourhood_views(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            read = district_records
            shots = identity['SHOTS']
            self.assertEqual(len(shots), 8)
            for condition, clock, rain in [('day', 431, 0), ('rain', 67149, 1)]:
                folder = root / condition
                folder.mkdir()
                log = folder / f'{condition}.log'
                lines = [f'District {name} frame {i} minute {clock} rain {rain} traffic 70 '
                         f'eye {i} 0.6 2 forward 1 0 0\n' for i, name in enumerate(shots.values(), 1)]
                log.write_text(''.join(lines))
                self.assertEqual(read(log, shots).keys(), shots.keys())
            verify_cameras(root)
            rows = rollout['compare'](root, root, root)
            self.assertEqual([int(r['frame']) for r in rows if r['playtest']], [1, 4, 5, 8, 2, 3, 6, 7])
            with TemporaryDirectory() as other:
                other = Path(other)
                for weather in ('day', 'rain'):
                    (other / weather).mkdir()
                    name = f'{weather}/{weather}.csv'
                    (other / name).write_text((root / name).read_text().replace(',70,', ',71,'))
                with self.assertRaisesRegex(ValueError, 'Unmatched day view'):
                    rollout['compare'](root, root, other)
            for bad in ['', lines[0]*2, ''.join(lines).replace('Gulshan', 'Banasree'),
                        ''.join(lines).replace('traffic 70', 'traffic 0')]:
                log.write_text(bad)
                with self.assertRaises(ValueError):
                    read(log, shots)
            for before, after in [('eye 1 0.6', 'eye 3 0.6'), ('rain 1', 'rain 0'), ('minute 67149', 'minute 431')]:
                log.write_text(''.join(lines).replace(before, after))
                read(log, shots)
                with self.assertRaises(ValueError):
                    verify_cameras(root)

    def test_boundary_quiet_link_keeps_real_zero_and_checks_other_views(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'views.log'
            for series, frame, minute in [('G58', 9, 480), ('G58', 10, 480), ('G58', 9, 67210),
                                          ('G58', 11, 480), ('G57', 9, 480)]:
                with self.subTest(series=series, frame=frame, minute=minute):
                    name = 'Forward' if frame % 2 else 'Reverse'
                    key = f'{series}-{frame:02d}'
                    log.write_text(f'District {name} frame {frame} minute {minute} rain {int(minute != 480)} '
                                   'traffic 0 eye 1 0.51 2 forward 1 0 0\n')
                    if series == 'G58' and frame in (9, 10) and minute == 480:
                        self.assertIn('0 vehicles', district_records(log, {key: name}, series)[key])
                        with self.assertRaises(ValueError):
                            district_records(log, {key: 'Wrong direction'}, series)
                    else:
                        with self.assertRaises(ValueError):
                            district_records(log, {key: name}, series)

    def test_street_life_hours(self):
        self.check_hours(life, 'G17')

    def test_atmosphere_hours(self):
        self.check_hours(air, 'G18')
        for dry, wet in zip(air['MINUTES']['day'], air['MINUTES']['rain']):
            self.assertEqual(dry % 1440, wet % 1440)

    def test_distance_hours(self):
        self.check_hours(distance, 'G22')
        for dry, wet in zip(distance['MINUTES']['day'], distance['MINUTES']['rain']):
            self.assertEqual(dry % 1440, wet % 1440)

    def check_hours(self, gallery, series):
        shots, minutes = gallery['SHOTS'], gallery['MINUTES']
        with TemporaryDirectory() as tmp:
            for condition, rain in [('day', 0), ('rain', 1)]:
                folder = Path(tmp) / condition
                folder.mkdir()
                log = folder / f'{condition}.log'
                log.write_text(''.join(
                    f'District {name} frame {i} minute {minutes[condition][(i-1)//2]} rain {rain} traffic 25 '
                    f'eye {i} 0.23 3 forward 1 0 0\n' for i, name in enumerate(shots.values(), 1)))
                self.assertEqual(len(district_records(log, shots, series)), 2 * len(minutes[condition]))
            verify_cameras(Path(tmp), minutes)
            log.write_text(log.read_text().replace(f"minute {minutes['rain'][0]}", f"minute {minutes['rain'][1]}"))
            district_records(log, shots, series)
            with self.assertRaises(ValueError):
                verify_cameras(Path(tmp), minutes)

    def test_skyline_views(self):
        shots = skyline['SHOTS']
        self.assertEqual(len(shots), 11)
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'day.log'
            log.write_text(''.join(f'District {name} frame {i} minute 431 rain 0.000 traffic 12 '
                                   f'eye {i} 0.29 2 forward 1 0 0\n'
                                   for i, name in enumerate(shots.values(), 1)))
            self.assertEqual(district_records(log, shots, 'G16').keys(), shots.keys())
            with self.assertRaises(ValueError):
                district_records(log, shots, 'G15')

    def test_guide_records(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Tea.log'
            line = 'G10 Old Dhaka minute 480 actors 2 rain 0.000 traffic 55 eye -12 0.6 5 forward 1 0 0\n'
            log.write_text(line)
            read = guide['service_records']
            self.assertIn('2/2 at counter', read(log, ['Old Dhaka'], 480)['Tea-000'])
            self.assertIn('Tea-000,Old Dhaka,480,2', log.with_suffix('.csv').read_text())
            for bad in ['', line * 2, line.replace('480', '810'), line.replace('1 0 0', '0 0 0'),
                        line.replace('actors 2', 'actors 1')]:
                log.write_text(bad)
                with self.assertRaises(ValueError):
                    read(log, ['Old Dhaka'], 480)

    def test_animation_contacts(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Animation.log'
            shots = [name for scene in animation['SCENES'].values() for name in scene]
            indices = [156, 160, 204, 207, 211, 391, 401, 412, 431, 440, 451, 483, 503, 531, 551]
            frames = ''.join(f'Dhaka G8 {name} frame {n} minute 480\n' for name, n in zip(shots, indices))
            frames += 'Dhaka walk: pelvis 84.3 cm\nDhaka walk: pelvis 88.6 cm\n' * 10
            frames += ''.join(f'Dhaka tread: foot {i // 6 % 2}, centre {800 + i // 6 * 55} cm, miss 0.01 cm\n'
                              for i in range(60))
            frames += ''.join(f'Dhaka saucer: beat {beat/100}, miss 0.02 cm, up 1.0000\n'
                              for beat in range(95, 126, 5))
            frames += 'Dhaka cycle seat: pelvis 60.3 cm, ankle X=-35\n' * 40
            log.write_text(frames)
            self.assertEqual(len(animation['animation_records'](log)), 15)
            movie = log.parent / 'Motion'
            movie.mkdir()
            for n in [*range(150, 174), *range(203, 229), *range(380, 460), *range(469, 569)]:
                (movie / f'Frame-{n:03d}.png').write_text(str(n))
            with patch('shutil.which', return_value=None):
                animation['animation_records'](log, motion=True)
                self.assertEqual((log.parent / 'Animation-Saucer.png').read_text(), '401')
                (movie / 'Frame-400.png').rename(movie / 'Frame-460.png')
                with self.assertRaisesRegex(ValueError, '230'):
                    animation['animation_records'](log, motion=True)
            for before, after in [('G8 Plant', 'G8 Lift'), ('84.3 cm', '87 cm'), ('800 cm', '803 cm'),
                                  ('miss 0.01', 'miss 1.1'), ('up 1.0000', 'up 0.9000'),
                                  ('beat 1.25', 'beat 1.20'), ('60.3 cm', '54 cm')]:
                with self.subTest(before=before):
                    log.write_text(frames.replace(before, after, 1 if before in ('800 cm', '60.3 cm') else -1))
                    with self.assertRaises(ValueError):
                        animation['animation_records'](log)

    def test_foot_drift_and_listener_timing(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Animation.log'
            rows = 'Dhaka G8 Glance frame 483\nDhaka G8 Reply frame 531\n'
            for n in range(20):
                rows += f'Dhaka level: frame {n} foot {n//5%2} xy 10 -8 miss 0.02 cm\n'
            for turn in (0, 1):
                for n in range(48):
                    frame = 471 + turn * 48 + n
                    rows += (f'Dhaka dinner: frame {frame} guest {turn} voice {int(3<n<38)} '
                             f'brow {int(n==15)} nod 0 hand {95 if n==19 else 72}\n')
                    rows += (f'Dhaka dinner: frame {frame} guest {1-turn} voice 0 '
                             f'brow {int(n==24)} nod {int(n==32)} hand 72\n')
            log.write_text(rows)
            animation['acting_records'](log)
            for before, after in [('xy 10', 'xy 12'), ('miss 0.02', 'miss 1.2'),
                                  ('guest 1 voice 0 brow 1', 'guest 1 voice 0 brow 0'),
                                  ('brow 1 nod 0 hand 72', 'brow 0 nod 0 hand 72'), ('nod 1', 'nod 0'),
                                  ('hand 95', 'hand 72'), ('guest 1 voice 0', 'guest 1 voice 1'),
                                  ('frame 552', 'frame 570')]:
                log.write_text(rows.replace(before, after, 1))
                with self.assertRaises(ValueError):
                    animation['acting_records'](log)

    def test_room_gallery(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Interior.log'
            prompts = {'Kitchen': 8, 'Dinner': 2, 'Counter': 1, 'Bazaar': 1}
            frames = ''.join(
                f'Interior {name} minute {1140 if name in ("Bed", "Dinner") else 555} '
                f'prompt {prompts.get(name, 0)} seat {-1 if name == "Dinner" else 0} eye 0.5 1.5 -3.2\n'
                for name in [*interiors['ROOMS'], *interiors['PLATES']])
            log.write_text(frames)
            records = interiors['room_records'](log)
            self.assertEqual(len(records), 24)
            self.assertIn('19:00', records['Interior-Dinner'])
            for before, after in [('Flowers', 'Missing'), ('prompt 8', 'prompt 0'), ('1140', '555'),
                                  ('seat -1', 'seat 0'), ('eye 0.5 1.5', 'eye 0.5 -1.5')]:
                log.write_text(frames.replace(before, after))
                with self.assertRaises(ValueError):
                    interiors['room_records'](log)

    def test_background_cpu(self):
        load = capture['cpu_load']
        # Ten seconds on four cores. The game consumes one core on average,
        # the host is 60% busy and the user tick counter wraps.
        start = ((2**32 - 100, 0, 0, 0), 120, 4)
        end = ((100, 40, 160, 0), 130, 14)
        self.assertEqual(load(start, end, 4), dict(cores=4, elapsed_s=10, host_busy_pct=60,
                                                  game_pct=25, background_pct=35))
        self.assertIsNone(load(None, end, 4))
        self.assertIsNone(load(start, start, 4))

    def test_timeout_keeps_cpu_sample(self):
        replay = capture['capture']
        samples = iter([((0, 0, 0, 0), 0, 0), ((600, 200, 200, 0), 300, 120)])
        with TemporaryDirectory() as tmp, patch.object(Path, 'home', return_value=Path(tmp)), \
                patch.dict(replay.__globals__, cpu_sample=lambda: next(samples)), \
                patch('os.cpu_count', return_value=4), \
                patch('subprocess.run', side_effect=subprocess.TimeoutExpired('game', 300)):
            folder = Path(tmp) / 'night'
            with self.assertRaises(subprocess.TimeoutExpired):
                replay(folder, 'M4', 'night')
            self.assertEqual(json.loads((folder / 'load.json').read_text())['background_pct'], 70)
            self.assertFalse((folder / 'frames.csv').exists())

    def test_weather_gallery(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Weather.log'
            frames = ('Dhaka Fair rain 0.00 puddles 0.00 fog 0.00 flash 0.00\n'
                      'Dhaka Monsoon rain 0.97 puddles 1.00 fog 0.00 flash 0.00\n'
                      'Dhaka Lightning rain 0.94 puddles 1.00 fog 0.00 flash 0.61\n'
                      'Dhaka Fog rain 0.00 puddles 0.00 fog 0.97 flash 0.00\n')
            log.write_text(frames)
            self.assertIn('pools 1.00', streets['weather_records'](log)['Weather-Monsoon'])
            for old, new in [('Fair', 'Missing'), ('Monsoon rain 0.97', 'Monsoon rain 0.00'),
                             ('puddles 1.00', 'puddles 0.00'), ('flash 0.61', 'flash 0.00'),
                             ('fog 0.97', 'fog 0.00')]:
                log.write_text(frames.replace(old, new))
                with self.assertRaises(ValueError):
                    streets['weather_records'](log)

    def test_transport_gallery_checks_the_trip(self):
        with TemporaryDirectory() as tmp:
            log = Path(tmp) / 'Transport.log'
            lines = []
            for i in transport['TRIP']:
                cash = 2500 - 63 * (i >= 163) - 10 * (i >= 237)
                bus = 0 if 237 <= i <= 267 else -1
                lines.append(f'Transport {i} drive={int(i == 53)} speed={8.1 if i == 53 else 0} '
                             f'hire={max(0, i - 145)} bus={bus} cash={cash}')
            trip = '\n'.join(lines)
            log.write_text(trip)
            records = transport['trip_records'](log)
            self.assertEqual(records['Transport-053'], '29 km/h · Tk 2500')
            self.assertEqual(records['Transport-175'], '30.0 m · Tk 2437')
            self.assertEqual(records['Transport-302'], 'Tk 2427')
            for old, new in [('Transport 141', 'missing'), ('speed=8.1', 'speed=0'), ('hire=30', 'hire=18'),
                             ('cash=2437', 'cash=2500'), ('bus=0', 'bus=-1'), ('cash=2427', 'cash=2437')]:
                with self.subTest(old=old), self.assertRaises(ValueError):
                    log.write_text(trip.replace(old, new))
                    transport['trip_records'](log)

    def test_replay_controls_are_opt_in(self):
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
                self.assertNotIn('-DhakaOriginalHomes', command)
                self.assertNotIn('-DhakaOriginalPlots', command)
                self.assertNotIn('-DhakaOriginalLanes', command)
                self.assertNotIn('-DhakaOriginalWorkshops', command)
                self.assertIn('-DhakaShoulders', command)
                self.assertNotIn('-DhakaFullPoses', command)
                self.assertFalse(any(arg.startswith('-csv') for arg in command))
            capture['capture'](Path(tmp) / 'control', 'High', 'rain', full_poses=True)
            self.assertIn('-DhakaFullPoses', run.call_args.args[0])
            capture['capture'](Path(tmp) / 'eastern', 'High', 'night', original_eastern=True)
            command = run.call_args.args[0]
            self.assertIn('-DhakaOriginalHomes', command)
            self.assertIn('-DhakaOriginalPlots', command)
            self.assertNotIn('-DhakaOriginals', command)

            capture['capture'](Path(tmp) / 'historic', 'M4', 'day', original_historic=True)
            command = run.call_args.args[0]
            self.assertIn('-DhakaOriginalLanes', command)
            self.assertIn('-DhakaOriginalWorkshops', command)
            self.assertNotIn('-DhakaOriginalHomes', command)
            self.assertNotIn('-DhakaOriginalPlots', command)

    def test_walker_profile(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / 'engine.csv'
            path.write_text('FrameTime,GameThreadTime,RenderThreadTime,GPUTime,GPU/ShadowDepths,'
                            'GameThread/DhakaDrawPerson,DhakaSharedPoses\n'
                            '12,3,6,8,1,1.2,\n14,4,8,9,1,1.6,64\n')
            rows = [dict(frame=1, leg='walk', ms=12), dict(frame=2, leg='walk', ms=14)]
            walk = capture['engine_stats'](path, rows)['legs']['walk']
            self.assertEqual(walk['shared_walkers_median'], 32)
            self.assertEqual(walk['GameThread/DhakaDrawPerson'], dict(median_ms=1.4, p95_ms=1.6))

    def test_pilot_profile_separates_camera_cut_and_settled_frames(self):
        fields = ('DhakaPilotView', 'DhakaPilotFrame', *pilot['RENDER'], *pilot['RHI_COUNTS'],
                  *pilot['FRUSTUM_COUNTS'], 'GameThread/DhakaDrawPerson', 'DhakaRoadTiles')
        rows = [(view, frame, 15, 2, 0, 0, 2000 + frame, 500000, 1, 3 if frame == 1 else '')
                for view in pilot['CHECKS'] for frame in range(1, pilot['VIEW_FRAMES'] + 1)]
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / 'engine.csv'
            with path.open('w', newline='') as stream:
                csv.writer(stream).writerows([fields, *rows, fields])
            report = pilot['read_profile'](path, capture['percentiles'], geometry=True)['Mirpur junction']
            self.assertEqual(report['render']['GPU/ShadowDepths']['samples'], 20)
            self.assertEqual(report['frustum']['DhakaFrustumSections']['median'], 2022.5)
            self.assertIsNone(report['rhi']['RHI/DrawCalls'])
            self.assertEqual(report['cut']['DhakaRoadTiles']['total'], 3)
            self.assertEqual(report['settled']['DhakaRoadTiles']['total'], 0)
            self.assertIn('GameThread/DhakaBuildRoadTile', report['missing_counters'])
            with path.open('w', newline='') as stream:
                csv.writer(stream).writerows([fields, *rows[1:]])
            with self.assertRaisesRegex(ValueError, 'Incomplete timing window'):
                pilot['read_profile'](path, capture['percentiles'])

    def test_gpu_stats_capture(self):
        header = 'EVENTS,FrameTime,GameThreadTime,RenderThreadTime,GPUTime,GPU/ShadowDepths\n'
        # Two startup rows, an oversized event, a missing sample and a short tail.
        profile = header + 'x' * 150000 + ',300,0,0,0,0\n,200,0,0,0,0\n'
        profile += ''.join(f',{i}.02,1,2,{i},0\n' if i != 5 else ',5.02,1,2,,0\n'
                           for i in range(1, 24))
        profile += header + '[HasHeaderRowAtEnd],1,[platform],Mac\n'

        def replay(command, stdout, **options):
            user = next(arg.split('=', 1)[1] for arg in command if arg.startswith('-UserDir='))
            folder = Path(user) / 'Saved/G1'
            folder.mkdir(parents=True)
            profiler = folder.parent / 'Profiling/CSV'
            profiler.mkdir(parents=True)
            (profiler / 'Profile(123).csv').write_text(profile)
            stdout.write(f'G1 hardware test\nG1 complete {condition}, tea Tk 20\n')
            with (folder / 'frames.csv').open('w') as file:
                file.write('frame,leg,shot,percent,performance,width,height,moving,rain,peak_bytes,ms\n')
                for i in range(1, 25):
                    shot = capture['SHOTS'][i - 1] if i <= len(capture['SHOTS']) else ''
                    if shot:
                        (folder / f'{shot}.png').write_bytes(
                            b'\x89PNG\r\n\x1a\n' + bytes(8) + struct.pack('>II', 1440, 900))
                    leg = 'corner' if i < 12 else 'drive' if i < 24 else 'done'
                    file.write(f'{i},{leg},{shot},75.0,1,1440,900,1,1,1024,{i if i > 1 else ""}\n')

        main = capture['main']
        limit = csv.field_size_limit()
        with TemporaryDirectory() as tmp, patch.object(Path, 'home', return_value=Path(tmp)), \
                patch.dict(main.__globals__, ROOT=Path(tmp), map_reference=dict), \
                patch('subprocess.run', side_effect=replay) as run, patch('builtins.print'):
            for condition, frames in [('night', 1570), ('rain', 1775)]:
                out = Path(tmp) / condition
                with patch.object(sys, 'argv', ['capture-g1.py', '--profile', 'M4', '--condition', condition,
                                                '--output', str(out), '--gpu-stats']):
                    main()
                command = run.call_args.args[0]
                self.assertIn(f'-csvCaptureFrames={frames}', command)
                self.assertIn('-csvGpuStats', command)
                self.assertIn('-csvCompression=0', command)
                self.assertEqual((out / f'M4-{condition}/engine.csv').read_text(), profile)
                engine = json.loads((out / 'summary.json').read_text())[0]['engine']
                self.assertEqual(engine['frame_offset'], 2)
                self.assertEqual(engine['median_error_ms'], .02)
                self.assertEqual(engine['legs']['corner']['samples'], 9)
                self.assertEqual(engine['legs']['drive']['GPUTime'], dict(median_ms=17.5, p95_ms=23))
                self.assertEqual(engine['legs']['drive']['GPU/ShadowDepths']['median_ms'], 0)
                self.assertNotIn('done', engine['legs'])
                self.assertEqual(csv.field_size_limit(), limit)

    def test_outdoor_shadow_timing(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / 'engine.csv'
            path.write_text('FrameTime,GameThreadTime,RenderThreadTime,GPUTime,GPU/ShadowDepths\n'
                            '11,1,2,10,9\n12,1,2,10,8\n13,1,2,10,2\n14,1,2,10,3\n15,1,2,10,6\n16,1,2,10,10\n')
            rows = [dict(frame=i, leg=leg, ms=i + 10 if i != 2 else '')
                    for i, leg in enumerate(('apartment', 'gate', 'drive', 'drive', 'return', 'done'), 1)]
            engine = capture['engine_stats'](path, rows)
            self.assertEqual(engine['outdoor_shadow_depth'], dict(samples=3, median_ms=3, p95_ms=6))

    def test_engine_stats_reject_mismatched_profile(self):
        rows = [dict(frame=str(i), leg='drive', ms='11') for i in range(1, 25)]
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / 'engine.csv'
            for ms in (99, 11):  # mismatched intervals or multiple indistinguishable offsets
                path.write_text('FrameTime,GameThreadTime,RenderThreadTime,GPUTime,GPU/ShadowDepths\n'
                                + f'{ms},1,2,3,4\n' * 24)
                with self.assertRaisesRegex(ValueError, 'Cannot align'):
                    capture['engine_stats'](path, rows)
            path.write_text('FrameTime\n11\n')
            with self.assertRaisesRegex(ValueError, 'Missing Unreal'):
                capture['engine_stats'](path, rows)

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
            'max_ms': 50.01, 'over_16_67_ms': 4, 'over_33_33_ms': 1, 'stalls_over_50ms': 1,
        })
        for value in ('', '0', 'nan', 'inf'):
            with self.assertRaises(ValueError):
                capture['stats']([{'ms': value}])

    def test_leg_times(self):
        rows = [dict(leg=leg, ms=ms, frame=str(i)) for i, (leg, ms) in enumerate(
                [('gate', ''), ('corner', '10'), ('corner', ''), ('drive', '50'), ('corner', '103')])]
        legs = capture['leg_stats'](rows)
        self.assertEqual(list(legs), ['corner', 'drive'])
        self.assertEqual(legs['corner'], dict(samples=2, median_ms=56.5, p95_ms=103,
                                              max_ms=103, over_16_67_ms=1, over_33_33_ms=1,
                                              stalls_over_50ms=1, worst_frame=4))
        self.assertEqual(legs['drive']['stalls_over_50ms'], 0)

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
