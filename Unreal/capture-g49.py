"""Record the historic core in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Shankhari row', 'Shankhari trays', 'Shankhari opposite', 'Nawabpur row',
    'Nawabpur bench', 'Nawabpur racks', 'Nawabpur approach', 'Gandaria return',
    'Old Dhaka', 'Bangshal', 'Chawkbazar', 'Kotwali',
    'Lalbagh', 'Sutrapur', 'Islampur', 'Armanitola',
    'Bakshibazar', 'Dholaikhal', 'Tikatuli', 'Gandaria',
    'Azimpur', 'Wari approach', 'Wari turn', 'Wari return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Historic core', 'G49', VIEWS,
                  ('-DhakaOriginalLanes', '-DhakaOriginalWorkshops'), '-DhakaHistoricStudy')
