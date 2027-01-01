"""Record northwest transport in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Mirpur 11 shade', 'Mirpur 11 corner', 'Central Mirpur', 'Kafrul steps',
    'Kafrul crossing', 'Mirpur junction', 'Kazipara girders', 'Gabtoli apron',
    'Gabtoli departures', 'Mirpur 1', 'Mirpur 2', 'Mirpur 12',
    'Mirpur DOHS', 'Pallabi', 'Rupnagar', 'Shah Ali',
    'Darus Salam', 'Bhashantek', 'Kallyanpur', 'Shyamoli',
    'Aminbazar', 'Agargaon', 'Sher-e-Bangla Nagar', 'Sher-e-Bangla Nagar deck',
    'Aminbazar return', 'Shewrapara approach', 'Shewrapara turn', 'Shewrapara return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Northwest transport', 'G50', VIEWS,
                  ('-DhakaOriginalBalconies', '-DhakaOriginalSpans'), '-DhakaNorthwestStudy')
