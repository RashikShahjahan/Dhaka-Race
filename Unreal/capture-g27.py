"""Record the rotating wardrobe and inspect the hanging cloth in a crosswind."""
import argparse
from pathlib import Path
import shutil
import subprocess

from capture_views import CONTAINER, capture, gallery


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--profile', choices=('M4', 'High'), default='High')
    args = parser.parse_args()
    out = args.output
    CONTAINER.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True)
    capture(out, 'Clothing', ['-DhakaG27'], [f'Turn-{n:03d}' for n in range(120)], args.profile)
    if encoder := shutil.which('ffmpeg'):
        subprocess.run([encoder, '-nostdin', '-loglevel', 'error', '-framerate', '20',
                        '-i', str(out / 'Turn-%03d.png'), '-c:v', 'libx264', '-pix_fmt', 'yuv420p',
                        '-preset', 'fast', '-crf', '17', '-movflags', '+faststart', str(out / 'motion.mp4')],
                       check=True)
    shots = {'Turn-000': 'Front', 'Turn-019': 'Turning', 'Turn-040': 'Back before the gust',
             'Turn-055': 'Crosswind', 'Turn-073': 'Settling', 'Turn-095': 'Returning'}
    gallery(out, [('Saree, panjabi and scarf', 'Clothing', shots)], {}, args.profile, 'Clothing')
    print(out.resolve() / 'index.html')


if __name__ == '__main__':
    main()
