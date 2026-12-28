"""Photograph the four G15 streets without the HUD in daylight and rain."""
from capture_views import ROOT, street_gallery


AREAS = ('Banasree', 'Old Dhaka', 'Gulshan', 'Hatirjheel')
SHOTS = {f'G15-{2*i+j:02d}': area for i, area in enumerate(AREAS) for j in (1, 2)}


def main():
    out = street_gallery('G15', 'Neighbourhood identity', SHOTS, __doc__)
    # Match the checked-in playtest. Use each camera once and balance
    # both weather conditions across all four districts.
    test = (ROOT.parent / 'docs/g15.html').read_text()
    for i, shot in enumerate(SHOTS):
        condition = 'day' if i % 4 in (0, 3) else 'rain'
        test = test.replace(shot.lower()+'.jpg', f'{condition}/{shot}.png')
    (out / 'playtest.html').write_text(test)
    print(out.resolve() / 'playtest.html')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
