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


class BakeTest(unittest.TestCase):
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
            subprocess.run(['clang++', '-std=c++20', '-I', src, src / 'City.cpp', '-x', 'c++', '-', '-lz',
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
