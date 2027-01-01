"""Record campus, retail and freight in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Nilkhet fence', 'Nilkhet walk', 'New Market cloth', 'New Market row',
    'Karwan Bazar bay', 'Karwan Bazar cart', 'Karwan Bazar lane', 'Tejgaon',
    'Tejgaon Industrial Area', 'Nabisco', 'Shahbagh', 'Ramna',
    'Elephant Road', 'Katabon', 'Hatirpul', 'Panthapath',
    'Farmgate', 'Monipuripara', 'Banglamotor', 'Eskaton',
    'Moghbazar', 'Indira Road approach', 'Indira Road turn', 'Indira Road return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Campus, retail and freight', 'G52', VIEWS,
                  ('-DhakaOriginalShopping', '-DhakaOriginalFreight'), '-DhakaCentralStudy')
