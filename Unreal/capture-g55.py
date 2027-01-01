"""Record northern approaches in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Uttara drive', 'Uttara rail', 'Uttara shade', 'Uttara gap',
    'Tongi drive', 'Tongi barrier', 'Tongi delivery', 'Tongi parcels',
    'Uttara East', 'Uttara West', 'Diabari', 'Abdullahpur',
    'Tongi Bazar', 'Bimanbandar', 'Ashkona', 'Kawla',
    'Dakshinkhan', 'Uttarkhan', 'Kanchkura', 'Turag',
    'Dhour', 'Ashulia', 'Birulia', 'Azampur approach',
    'Azampur turn', 'Azampur return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Northern approaches', 'G55', VIEWS,
                  ('-DhakaOriginalPlanting', '-DhakaOriginalHighway'), '-DhakaNorthernStudy')
