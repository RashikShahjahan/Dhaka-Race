"""Record western compounds in an isolated Mac user directory."""
from capture_views import regional_pass

VIEWS = (
    'Dhanmondi wall', 'Dhanmondi lane', 'Mohammadpur corner', 'Mohammadpur counter',
    'Mohammadpur approach', 'Bosila frame', 'Bosila produce', 'Bosila return',
    'Kalabagan', 'Lalmatia', 'Asad Gate', 'Shankar',
    'Rayer Bazar', 'Hazaribagh', 'Dhaka Uddyan', 'Ghatarchar',
    'Adabar approach', 'Adabar turn', 'Adabar return',
)


if __name__ == '__main__':
    regional_pass(__doc__, 'Western compounds', 'G51', VIEWS,
                  ('-DhakaOriginalGardens', '-DhakaOriginalTrading'), '-DhakaWesternStudy')
