"""Stage offline content for the native Unreal runtime."""
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parent
data = root / 'Data'
resources = data / 'Media'
runtime = root / 'Content' / 'Runtime'
runtime.mkdir(parents=True, exist_ok=True)
for path in (root.parent / 'MODEL_CREDITS.md', data / 'Dhaka.dhk', resources / 'Lettering.png',
             root.parent / 'ATTRIBUTION.txt'):
    target = runtime / path.name
    if not target.exists() or path.stat().st_mtime_ns != target.stat().st_mtime_ns:
        shutil.copy2(path, target)
for path in resources.rglob('*'):
    if path.suffix not in ('.mp3', '.wav', '.ogg'):
        continue
    out = runtime / path.relative_to(resources).with_suffix('.pcm')
    out.parent.mkdir(parents=True, exist_ok=True)
    if not out.exists() or out.stat().st_mtime < path.stat().st_mtime:
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', path, '-ac', '1',
                        '-ar', '44100', '-f', 's16le', out], check=True)
