"""Review G9 at play size using the packaged Mac game and isolated saves."""
import argparse
from pathlib import Path
import tempfile

from capture_views import CONTAINER, ROOT, capture, gallery

CREATOR = ('Identity', 'Wardrobe', 'Home pin and rent', 'Apartment HUD', 'Street HUD', 'Settings', 'City map')
PHONE = ('Street', 'Launcher', 'Maps', 'Messages', 'Wallet', 'Transport', 'Careers', 'Marketplace',
         'Calendar', 'Contacts', 'Camera', 'Residents')
GUIDE = {21: 'Canopies and prices', 46: 'Banasree tea', 86: 'Rampura lunch',
         126: 'Old Dhaka dinner', 166: 'After closing'}
SHOP = {28: 'Dishes and stock', 43: 'Meal order', 59: 'Dinner', 79: 'Groceries', 99: 'Bag',
        113: 'Stove', 129: 'Pantry', 150: 'Cooking'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    parser.add_argument('--output', type=Path, help='New directory for screenshots and logs')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G9'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix=args.profile+'-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    groups = []
    for heading, name, flags, shots in [
        ('Starting out', 'Creator', ['-DhakaCreatorSmoke', '-DhakaG9'],
         {f'Creator-{39 + 30*i:03d}': title for i, title in enumerate(CREATOR)}),
        ('Phone', 'Phone', ['-DhakaPhoneSmoke'],
         {f'Phone-{i:02d}': title for i, title in enumerate(PHONE)}),
        ('Following a pin', 'LocalGuide', ['-DhakaCreatorSmoke', '-DhakaLocalGuide'],
         {f'LocalGuide-{i:03d}': title for i, title in GUIDE.items()}),
        ('Shopping and inventory', 'Food', ['-DhakaCreatorSmoke', '-DhakaFood'],
         {f'Food-{i:03d}': title for i, title in SHOP.items()}),
    ]:
        capture(out, name, flags, shots, args.profile)
        groups.append((heading, name, shots))
    gallery(out, groups, {}, args.profile, 'Interface')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
