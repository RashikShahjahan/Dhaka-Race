"""Compare skyline and sedan-height views of G16 in daylight and rain."""
from capture_views import street_gallery


VIEWS = ('Agargaon', 'Farmgate', 'Mohakhali', 'Uttara', 'Malibag', 'Bangshal',
         'Hatirjheel', 'Rokeya', 'Kurmitola', 'Tongi', 'Modhubag')
SHOTS = {f'G16-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


if __name__ == '__main__':
    out = street_gallery('G16', 'Infrastructure and skyline', SHOTS, __doc__)
    print(out.resolve() / 'index.html')
