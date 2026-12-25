"""Render the wardrobe, hand poses and facial expressions from a staged Mac game."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from capture_views import CONTAINER, ROOT, capture


def lineup(*poses):
    return [f'{pose}-{index:02d}' for pose in poses for index in range(0, 58, 4)]


def gallery(out):
    html = (ROOT / 'G3.html').read_text()
    encoder = shutil.which('ffmpeg')
    video = out / 'motion.mp4'
    if (out / 'Motion').is_dir() and encoder and not video.exists():
        try:
            subprocess.run([encoder, '-loglevel', 'error', '-nostdin', '-framerate', '30',
                            '-i', str(out / 'Motion/Frame-%03d.png'), '-c:v', 'libx264',
                            '-pix_fmt', 'yuv420p', '-preset', 'fast', '-crf', '17',
                            '-movflags', '+faststart', str(video)], check=True)
        except subprocess.CalledProcessError:
            video.unlink(missing_ok=True)
            print('FFmpeg could not encode the video. Individual frames are in Motion/.')
    if video.is_file():
        html = html.replace('<!-- motion -->', '''
<details>
  <summary>Watch the movement test · 8 seconds</summary>
  <video controls playsinline preload="none" poster="Motion/Frame-020.png" src="motion.mp4"
    aria-label="Walking, sprinting and sitting down to read"></video>
</details>''')
    (out / 'index.html').write_text(html)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='New folder for the gallery and logs')
    parser.add_argument('--motion', action='store_true', help='Also keep the 240-frame walk, sprint and reading test')
    args = parser.parse_args()
    CONTAINER.mkdir(parents=True, exist_ok=True)
    base = ROOT / 'Saved/G3'
    base.mkdir(parents=True, exist_ok=True)
    out = args.output or Path(tempfile.mkdtemp(dir=base, prefix='cast-'))
    if args.output:
        out.mkdir(parents=True)
    print(out.resolve(), flush=True)
    capture(out, 'lineup', ['-DhakaLineup'], lineup('Lineup'))
    capture(out, 'fitting', ['-DhakaFitting'], lineup('Walk', 'Sit', 'Order'))
    capture(out, 'character', ['-DhakaCharacterSmoke', '-DhakaDetailSmoke'],
            [f'Character-{i:03d}' for i in range(59, 580, 20)])
    capture(out, 'expressions', ['-DhakaPortraits', '-DhakaCasting', '-DhakaExpressions'],
            [f'Expression-{i:02d}-{j}' for i in range(2) for j in range(4)])
    capture(out, 'dyes', ['-DhakaPortraits'],
            [f'Portrait-{i:02d}-{dye}' for i in range(4) for dye in ('original', 'teal')])
    if args.motion:
        capture(out, 'motion', ['-DhakaMotion'], [f'Motion/Frame-{i:03d}' for i in range(240)])
    gallery(out)


if __name__ == '__main__':
    main()
