"""Compare Road 5 utilities and shade in daylight and monsoon rain."""
from capture_views import comparison_gallery

VIEWS = ('West pole', 'Stair drop', 'Four meters', 'Gate roofline', 'Open span', 'Garden meters',
         'Planted grille', 'Tea sign', 'Waiting shade', 'East pole', 'Drive east', 'Drive west')
SHOTS = {f'G39-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


if __name__ == '__main__':
    comparison_gallery('G39', 'Road 5 utilities and planting', SHOTS, '-DhakaOriginalUtilities', __doc__)
