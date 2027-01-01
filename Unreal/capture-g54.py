"""Record centre and southeast in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Motijheel front', 'Motijheel lane', 'Motijheel midway', 'Motijheel corner',
    'Motijheel shutters', 'Jatrabari shade', 'Jatrabari interchange', 'Jatrabari counter',
    'Kamalapur junction', 'Kamalapur approach', 'Arambagh', 'Shahjahanpur',
    'Kakrail', 'Shantinagar', 'Malibagh', 'Gulistan',
    'Sayedabad', 'Dholairpar', 'Shanir Akhra', 'Rayerbag',
    'Matuail', 'Paltan approach', 'Paltan turn', 'Paltan return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Centre and southeast', 'G54', VIEWS,
                  ('-DhakaOriginalOffices', '-DhakaOriginalInterchange'), '-DhakaSoutheastStudy')
