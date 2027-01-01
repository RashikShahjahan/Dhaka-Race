"""Compare adult cast details at the gate, tea counter and bus stop."""
import re

from capture_views import comparison_gallery

VIEWS = ('Tiled gate', 'Shital counter', 'Uttara stop', 'In conversation', 'Under the awning',
         'Waiting seated', 'Down the street', 'Approaching', 'Nearby', 'Distant mesh',
         'Detailed mesh', 'Old Dhaka tea', 'Gulshan gate', 'Hatirjheel gate')
SHOTS = {f'G40-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


def neighbours(log):
    rows = re.findall(r'G40 view (\d+) resident (\d+) design (\d+) age (\d+) pixels ([\d.]+) '
                      r'detail ([\d.]+) LOD (\d+) seated (\d+)', log.read_text(errors='replace'))
    groups = [[r[1:] for r in rows if int(r[0]) == i] for i in range(1, 12)]
    trio = [('0', '8', '31'), ('69', '11', '48'), ('45', '49', '74')]
    others = [('59', '9', '62'), ('138', '48', '67'), ('9', '25', '62')]
    for i, group in enumerate(groups):
        start = i % 3
        expected = [trio[1]] if i >= 6 else others if i in (3, 4) else trio[start:] + trio[:start]
        if [r[:3] for r in group] != expected or any(int(r[-1]) != (i == 5) for r in group):
            raise ValueError(f'Check neighbour identities or seating for {VIEWS[i]} in {log}')
    pixels, weights, lod = zip(*(r[0][3:6] for r in groups[6:]))
    a, b, c, d, e = map(float, pixels)
    if not (a < 112 < b < 224 < c < d == e and ''.join(lod) == '00021'
            and weights[0] == '0.000' and 0 < float(weights[1]) < 1 and set(weights[2:]) == {'1.000'}):
        raise ValueError(f'Check the detail transition in {log}')
    return rows


if __name__ == '__main__':
    root = comparison_gallery('G40', 'Neighbours', SHOTS, '-DhakaOriginalPeople', __doc__)
    reference = neighbours(root / 'Day/Day.log')
    for name in ('Rain', 'OriginalDay', 'OriginalRain'):
        if neighbours(root / name / f'{name}.log') != reference:
            raise ValueError(f'Changed cast or detail selection in {name}')
