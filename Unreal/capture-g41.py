"""Review provisional everyday layers against the original G40 outfits."""
import re

from capture_views import comparison_gallery

VIEWS = ('Four neighbours', 'From behind', 'Turning with groceries', 'Orna and headscarf',
         'Back folds', 'Opposite stride', 'Seated hems', 'Sari and panjabi', 'Pedal up',
         'Pedal down', 'One canopy', 'Canopy turn', 'Sandal and shoe', 'Old Dhaka tea',
         'Gulshan gate', 'Hatirjheel gate')
SHOTS = {f'G41-{i:02d}': title for i, title in enumerate(VIEWS, 1)}
DESIGNS = {29: 21, 19: 15, 66: 10, 59: 9, 76: 18, 22: 22, 55: 5, 94: 24, 119: 29, 69: 11, -1: 5}
CAST = [(29, 19, 66, 59)] * 3 + [(66, 76, 22)] * 3 + [(55, 22, 94), (119, 69, 94),
        (-1, 94), (-1, 94), (76, 29), (76, 29), (19, 29)]


def check(log, original, rain):
    rows = re.findall(r'G41 view (\d+) actor (-?\d+) design (\d+) layers (\d) bag (\d) umbrella (\d) phase ([\d.]+)',
                      log.read_text(errors='replace'))
    for i, group in enumerate(CAST, 1):
        expected = []
        for actor in group:
            layered = not original and actor != 69
            bag = actor == 59 or (i == 6 and actor == 22)
            umbrella = rain and i in (11, 12) and actor == 76
            phase = (.18 if i == 9 else .68) if actor == -1 else .71 if i in (6, 12) else .21
            expected.append((actor, DESIGNS[actor], int(layered), int(bag), int(umbrella),
                             None if i in (9, 10) and actor == 94 else phase))
        actual = [(*map(int, r[1:6]), None if i in (9, 10) and r[1] == '94' else float(r[6]))
                  for r in rows if int(r[0]) == i]
        if actual != expected:
            raise ValueError(f'{log} {VIEWS[i-1]} expected {expected}, got {actual}')
    # Group order in the ordinary street views is immaterial. Compare all
    # logged actors, including the passenger's clock-driven idle phase.
    return sorted(r[:3] + r[4:] for r in rows if int(r[0]) > 0)


def compare(root):
    for light in ('Day', 'Rain'):
        original = 'Original' + light
        before = check(root / original / f'{original}.log', True, light == 'Rain')
        after = check(root / light / f'{light}.log', False, light == 'Rain')
        if before != after:
            raise ValueError(f'Cast, props or movement changed in {light}')


if __name__ == '__main__':
    compare(comparison_gallery('G41', 'Everyday clothes', SHOTS, '-DhakaOriginalClothes', __doc__))
