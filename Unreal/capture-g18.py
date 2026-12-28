"""Compare winter fog, spring flowers, street wildlife, runoff and shop closing with the same lenses in monsoon rain."""
from capture_views import street_gallery

VIEWS = ('Gulshan at dawn', 'Hatirjheel at dawn', 'Banasree garden', 'Hatirjheel rail',
         'Gulshan krishnachura', 'Gulshan bench', 'Banasree bench', 'Banasree gutter',
         'Old Dhaka evening', 'Old Dhaka market', 'Old Dhaka after closing', 'Closed market')
SHOTS = {f'G18-{i:02d}': name for i, name in enumerate(VIEWS, 1)}
MINUTES = {'day': (353200, 460, 660, 970, 1180, 1350),
           'rain': (69520, 56620, 84180, 67210, 47260, 47430)}


if __name__ == '__main__':
    out = street_gallery('G18', 'Atmosphere and sound', SHOTS, __doc__, MINUTES)
    print(out.resolve() / 'index.html')
