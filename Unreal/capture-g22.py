"""Compare Road 5 and Hatirjheel in winter fog, midday light, sunset and night against monsoon rain."""
import csv
from capture_views import street_gallery

VIEWS = ('Road 5', 'Hatirjheel')
SHOTS = {f'G22-{i:02d}': name for i, name in enumerate(VIEWS * 4, 1)}
MINUTES = {'day': (353200, 720, 1098, 1350), 'rain': (69520, 84240, 68778, 47430)}


if __name__ == '__main__':
    out = street_gallery('G22', 'Sky and distance', SHOTS, __doc__, MINUTES)
    poses = {}
    for condition in MINUTES:
        with (out / condition / f'{condition}.csv').open() as stream:
            for row in csv.DictReader(stream):
                pose = tuple(row[k] for k in ('x', 'y', 'z', 'fx', 'fy', 'fz'))
                if poses.setdefault(row['district'], pose) != pose:
                    raise ValueError(f'Camera moved at {row["district"]}')
    print(out.resolve() / 'index.html')
