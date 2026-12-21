"""Read the game's sRGB swatches for the offline mesh and wardrobe bake."""
from pathlib import Path
import re
from types import SimpleNamespace

SWATCHES = Path(__file__).parent / 'Source/DhakaLife/Swatches.inl'


def read_swatches(path):
    colours = {}
    for line in path.read_text().splitlines():
        line = line.partition('//')[0].strip()
        if not line:
            continue
        match = re.fullmatch(r'DHAKA_RGB\((\w+),\s*(0x[\da-fA-F]{6})\)', line)
        if not match or match[1] in colours:
            raise ValueError(f'Invalid or duplicate swatch in {path}: {line}')
        colours[match[1]] = int(match[2], 16)
    return SimpleNamespace(**colours)


paint = read_swatches(SWATCHES)


def repaint(colours, replacements, finish=None):
    """Replace authored vertex swatches in place, keeping the surface tag in alpha."""
    table = {key.to_bytes(3, 'big'): value.to_bytes(3, 'big') for key, value in replacements.items()}
    for i in range(0, len(colours), 4):
        if finish is None or colours[i+3] == finish:
            target = table.get(bytes(colours[i:i+3]))
            if target:
                colours[i:i+3] = target
