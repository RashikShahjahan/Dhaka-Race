"""Record the working river in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Sadarghat approach', 'Sadarghat stand', 'Sadarghat turn', 'Sadarghat opening',
    'Sadarghat pontoon', 'Keraniganj bank', 'Keraniganj hull', 'Keraniganj quiet',
    'Babubazar', 'Kamrangirchar', 'Zinjira', 'South Keraniganj',
    'Shuvadda', 'Jhilmil Residential', 'Jurain', 'Shyampur',
    'Kadamtali', 'Fatullah', 'Postogola approach', 'Postogola turn',
    'Postogola return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Working river', 'G56', VIEWS,
                  ('-DhakaOriginalLanding', '-DhakaOriginalYard'), '-DhakaRiverStudy')
