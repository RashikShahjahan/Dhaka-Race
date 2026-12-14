"""Exercise the baker and native reader against edited copies of the real sources."""
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from bake import bake, digest
from facades import dress
from models import STREET, details, glb, street_lods


class BakeTest(unittest.TestCase):
    def test_facade_bounds(self):
        extras = dict(details(ROOT / 'Data/Art/Details.gz'))
        for name in STREET[:16]:
            with self.subTest(name=name):
                arrays = glb(ROOT / 'Data/City/Models' / (name + '.glb'), extras.get(name))
                def bounds():
                    axes = zip(*struct.iter_unpack('<3f', arrays[0]))
                    return [(min(axis), max(axis)) for axis in axes]
                before = bounds()
                start = len(arrays[0]) // 12
                dress(name, arrays)
                self.assertEqual(bounds(), before)
                n = len(arrays[0]) // 12
                self.assertGreater(n, start)
                self.assertEqual([len(a) for a in arrays[1:4]], [12*n, 4*n, 8*n])
                self.assertTrue(all(u < -1 for u, v in struct.iter_unpack('<2f', arrays[3][start*8:])))
                self.assertTrue(all(i < n for i, in struct.iter_unpack('<I', arrays[5])))

    def test_street_lods(self):
        # Small trim at a UV seam belongs to the main wall. Two isolated
        # details of different widths should disappear one level at a time.
        points = [(0, 0, 0), (10, 0, 0), (0, 10, 0),
                  (6, 1, 1), (6.3, 1, 1), (6, 1.3, 1),
                  (0, 0, 0), (.1, .2, 0), (.1, .3, 0),
                  (3, 2, 2), (4, 2, 2), (3, 3, 2)]
        xyz = b''.join(struct.pack('<3f', *p) for p in points)
        colors = bytes(range(48))
        uv = bytes(range(96))
        full = (xyz, xyz, colors, uv, b'', struct.pack('<12I', *range(12)), b'atlas', b'')
        levels = dict(street_lods(full))
        self.assertEqual(set(levels), {1, 2})
        for level, count in ((1, 9), (2, 6)):
            lod = levels[level]
            for i, stride in enumerate((12, 12, 4, 8)):
                self.assertEqual(lod[i], full[i][:3*stride] + full[i][6*stride:(count+3)*stride])
            self.assertEqual(lod[5], struct.pack(f'<{count}I', *range(count)))
            self.assertFalse(lod[6])
        self.assertEqual(list(street_lods(levels[2])), [])

    def test_source_edits(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = Path(tmp)
            city = project / 'Data/City'
            shutil.copytree(ROOT / 'Data/City', city)
            shutil.copytree(ROOT / 'Data/Art', project / 'Data/Art')
            archive = project / 'Content/Runtime/Dhaka.dhk'
            self.assertTrue(bake(project))
            initial = digest(archive)
            modified = archive.stat().st_mtime_ns
            self.assertFalse(bake(project))
            self.assertEqual(archive.stat().st_mtime_ns, modified)

            def edit(path, data):
                # Same size and timestamps as before. Only content hashes can detect this edit.
                stat = path.stat()
                self.assertEqual(len(data), stat.st_size)
                path.write_bytes(data)
                os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns))

            catalog = city / 'catalog.json'
            edit(catalog, catalog.read_bytes().replace(b'Milk tea', b'Test tea', 1))
            self.assertTrue(bake(project))
            changed = digest(archive)
            self.assertNotEqual(initial, changed)

            model = city / 'Models/old_1.glb'
            glb = bytearray(model.read_bytes())
            size, = struct.unpack_from('<I', glb, 12)
            doc = json.loads(glb[20:20+size])
            index = doc['meshes'][0]['primitives'][0]['attributes']['POSITION']
            a = doc['accessors'][index]
            offset = doc['bufferViews'][a['bufferView']].get('byteOffset', 0) + a.get('byteOffset', 0)
            struct.pack_into('<f', glb, 28 + size + offset, -9.25)
            edit(model, glb)
            self.assertTrue(bake(project))
            good = digest(archive)
            self.assertNotEqual(changed, good)

            # Verify the game sees the changed fields, not merely different compressed bytes.
            src = ROOT / 'Source/DhakaLife'
            probe = project / 'probe'
            modules = ('City', 'Navigation', 'Traffic', 'Household', 'Residents', 'Animation', 'World', 'Controls', 'Interface')
            sources = [src / (name + '.cpp') for name in modules]
            subprocess.run(['clang++', '-std=c++20', '-I', src, *sources, '-x', 'c++', '-', '-lz',
                            '-o', probe], check=True, input=b"""
#include "Life.h"
#include <cassert>
int main(int argc, char** argv) {
    Dhaka::Game game;
    game.loadData(argv[1]);
    assert(game.catalog.at(0).name == "Test tea");
    assert(game.meshes.at(2).verts.at(0).X == -9.25f);
    assert(game.meshes.at(50).weights.size() > 0);
}
""")
            subprocess.run([probe, archive], check=True)
            model.write_bytes(b'invalid')
            with self.assertRaisesRegex(ValueError, 'old_1.glb'):
                bake(project)
            self.assertEqual(digest(archive), good)
            model.write_bytes(glb)
            archive.write_bytes(b'truncated')
            self.assertTrue(bake(project))
            self.assertEqual(digest(archive), good)


if __name__ == '__main__':
    unittest.main()
