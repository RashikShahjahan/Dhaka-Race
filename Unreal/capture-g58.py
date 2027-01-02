"""Look across each G58 pavement in both directions from the tested endpoints."""
from capture_views import street_gallery


if __name__ == '__main__':
    shots = {f'G58-{i:02d}': 'Forward' if i % 2 else 'Reverse' for i in range(1, 65)}
    street_gallery('G58', 'District crossings', shots, __doc__, {'day': [480] * 32, 'rain': [67210] * 32})
