"""Record offices, homes and lake in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Gulshan portico', 'Gulshan towers', 'Banani avenue', 'Banani compound',
    'Banani lane', 'Hatirjheel rail', 'Hatirjheel bank', 'Gulshan 1',
    'Hatirjheel promenade', 'Banani 11', 'Baridhara', 'Mohakhali',
    'Bhatara', 'Shahjadpur', 'Notun Bazar', 'Bashundhara',
    'Kuril', 'Nikunja', 'Joar Sahara', 'Khilkhet',
    'Cantonment', 'Niketan approach', 'Niketan turn', 'Niketan return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Offices, homes and lake', 'G53', VIEWS,
                  ('-DhakaOriginalLobbies', '-DhakaOriginalRail'), '-DhakaLakesideStudy')
