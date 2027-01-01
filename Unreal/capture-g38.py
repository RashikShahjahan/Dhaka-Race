"""Compare Road 5 entrance surfaces at matching daylight and monsoon cameras."""
from capture_views import comparison_gallery

VIEWS = ('Gate west', 'Gate east', 'Gate step', 'Drain join', 'Screened stair', 'Planted shoulder',
         'Tea approach', 'Tea return', 'Walk east', 'Walk west', 'Cross to tea', 'Cross home',
         'Ramp contact', 'Lid contact', 'Brick contact')
SHOTS = {f'G38-{i:02d}': name for i, name in enumerate(VIEWS, 1)}


if __name__ == '__main__':
    comparison_gallery('G38', 'Road 5 entrances', SHOTS, '-DhakaOriginalEdges', __doc__)
