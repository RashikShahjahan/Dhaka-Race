"""Stage offline content for the native Unreal runtime."""
from pathlib import Path
import array
import math
import random
import shutil
import subprocess
import sys
from bake import bake
from soundscape import bake_soundscape

root = Path(__file__).resolve().parent
data = root / 'Data'
resources = data / 'Media'
runtime = root / 'Content' / 'Runtime'
bake()
bake_soundscape()
for path in (root.parent / 'MODEL_CREDITS.md', resources / 'Lettering.png', data / 'Art/Interface.png',
             root.parent / 'ATTRIBUTION.txt', resources / 'Dialogue/CREDITS.txt'):
    target = runtime / (path.relative_to(resources) if path.parent.name == 'Dialogue' else path.name)
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or path.stat().st_mtime_ns != target.stat().st_mtime_ns:
        shutil.copy2(path, target)
for path in resources.rglob('*'):
    if path.suffix not in ('.mp3', '.wav', '.ogg'):
        continue
    out = runtime / path.relative_to(resources).with_suffix('.pcm')
    out.parent.mkdir(parents=True, exist_ok=True)
    channels = '2' if path.name == 'music.ogg' else '1'
    if not out.exists() or out.stat().st_mtime_ns < max(path.stat().st_mtime_ns, Path(__file__).stat().st_mtime_ns):
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', path, '-ac', channels,
                        '-ar', '44100', '-f', 's16le', out], check=True)

# A deterministic thunder recording made from layered, filtered noise.
thunder = runtime / 'thunder.pcm'
if not thunder.exists() or thunder.stat().st_mtime < Path(__file__).stat().st_mtime:
    rng = random.Random(89)
    low = mid = 0.
    samples = array.array('h')
    for i in range(44100 * 3):
        t = i / 44100
        noise = rng.uniform(-1., 1.)
        low += .014 * (noise - low)
        mid += .078 * (noise - mid)
        envelope = min(1., t * 48) * (1.35 * math.exp(-t * 2.3) +
                                       .97 * math.exp(-((t - .45) * 2.9) ** 2))
        sound = envelope * (.77 * low + .53 * mid) + .30 * noise * min(t * 170, 1.) * math.exp(-t * 30)
        samples.append(round(max(-1., min(1., sound)) * 32767))
    if sys.byteorder != 'little':
        samples.byteswap()
    thunder.write_bytes(samples.tobytes())
