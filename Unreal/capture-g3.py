"""Render the wardrobe, hand poses and facial expressions from a staged Mac game."""
import argparse
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
CONTAINER = Path.home() / 'Library/Containers/com.YourCompany.DhakaLife/Data/Library/Application Support/Epic/DhakaLife'


def lineup(*poses):
    return [f'{pose}-{index:02d}' for pose in poses for index in range(0, 58, 4)]


def capture(out, name, flags, shots):
    print(name, flush=True)
    with tempfile.TemporaryDirectory(dir=CONTAINER, prefix='G3-') as userdir:
        command = [str(ROOT / 'PlayPackaged.command'), f'-UserDir={userdir}', *flags, '-DhakaProfile=High',
                   '-ResX=1440', '-ResY=900', '-RenderOffscreen', '-unattended', '-nosound', '-NoVSync', '-stdout']
        log = out / f'{name}.log'
        with log.open('w') as stream:
            subprocess.run(command, stdout=stream, stderr=subprocess.STDOUT, check=True, timeout=300)
        text = log.read_text(errors='replace')
        checks = ('Dhaka loaded 58 skeletal designs', 'Dhaka ABP test:', 'Dhaka gestures:',
                  'Dhaka body:', 'Dhaka expression:')
        if 'LogTemp: Error:' in text or 'Failed to compile Material' in text or not all(c in text for c in checks):
            raise ValueError(f'Check character and animation setup in {log}')
        if '-DhakaPortraits' in flags or '-DhakaLineup' in flags or '-DhakaFitting' in flags:
            if any(Path(userdir).rglob('*.sav')):
                raise ValueError(f'Wardrobe run wrote a save. See {log}')
        for shot in shots:
            path = Path(userdir) / 'Saved' / f'{shot}.png'
            with path.open('rb') as image:
                header = image.read(24)
            if header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', header[16:24]) != (1440, 900):
                raise ValueError(f'Unexpected screenshot for {shot}')
            dest = out / f'{shot}.png'
            dest.parent.mkdir(exist_ok=True)
            shutil.move(path, dest)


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
