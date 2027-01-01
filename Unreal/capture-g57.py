"""Record the outer east in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Demra lane', 'Demra shade', 'Demra bend', 'Demra return',
    'Purbachal road', 'Purbachal setback', 'Purbachal opening', 'Purbachal horizon',
    'Sarulia', 'Tarabo', 'Shiddhirganj', 'Amulia',
    'Dumni', 'Satarkul', 'Beraid approach', 'Beraid turn',
    'Beraid return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Outer east', 'G57', VIEWS,
                  ('-DhakaOriginalLane', '-DhakaOriginalHorizon'), '-DhakaOuterStudy')
