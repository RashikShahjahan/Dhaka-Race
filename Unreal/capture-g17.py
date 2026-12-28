"""Inspect G17 at six local times, then revisit each street in heavy rain."""
from capture_views import street_gallery


VIEWS = ('Gulshan school', 'Banasree school', 'Gulshan office', 'Motijheel office',
         'Gulshan gate', 'Hatirjheel gate', 'Old Dhaka tea', 'Rampura tea',
         'Banasree cricket', 'Old Dhaka cricket', 'Hatirjheel walk', 'Amphitheatre walk')
SHOTS = {f'G17-{i:02d}': name for i, name in enumerate(VIEWS, 1)}
MINUTES = {'day': (460, 535, 680, 1010, 970, 1090),
           'rain': (81100, 81175, 82760, 67250, 67210, 71650)}


if __name__ == '__main__':
    out = street_gallery('G17', 'Everyday street life', SHOTS, __doc__, MINUTES)
    print(out.resolve() / 'index.html')
