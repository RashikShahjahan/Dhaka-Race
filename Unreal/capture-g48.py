"""Record the eastern streets in a fresh isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Road 5 row', 'Tea corner', 'Aftabnagar occupied', 'Aftabnagar open',
    'Aftabnagar lane', 'Aftabnagar gap', 'Aftabnagar return', 'Road 7 row',
    'Rampura', 'Merul Badda', 'Badda', 'Sabujbagh', 'Dakkhingaon', 'Mugda',
    'Maniknagar', 'Nasirabad', 'Dasherkandi', 'Trimohani',
    'Khilgaon approach', 'Khilgaon gate', 'Khilgaon return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Eastern homes', 'G48', VIEWS,
                  ('-DhakaOriginalHomes', '-DhakaOriginalPlots'), '-DhakaEasternStudy', g35=True)
