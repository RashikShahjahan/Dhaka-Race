"""Prepare Mint's two CC0 GLBs for the DhakaRig commandlet and player material."""
import hashlib
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'Intermediate' / 'Leads'
# The fit and face shading are specific to these mesh revisions.
SOURCES = (
    ('woman', 'ae1109e3671a140e2952eb6a9d2ad0ee2b504a6604b4b02b4c3229e5a9a51062'),
    ('man', '717e571d91c95506f880901e356960cb526a140a6b63cb267bb3d7c359e64f2c'),
)


def unpack(data):
    length, = struct.unpack_from('<I', data, 12)
    doc = json.loads(data[20:20+length])
    binary = memoryview(data)[28+length:]

    def view(index):
        v = doc['bufferViews'][index]
        start = v.get('byteOffset', 0)
        return binary[start:start+v['byteLength']]

    def stream(index):
        return view(doc['accessors'][index]['bufferView'])

    primitive = doc['meshes'][0]['primitives'][0]
    attributes = primitive['attributes']
    material = doc['materials'][primitive['material']]['pbrMetallicRoughness']
    texture = doc['textures'][material['baseColorTexture']['index']]
    jpeg = view(doc['images'][texture['source']]['bufferView'])
    return (stream(attributes['POSITION']), stream(attributes['NORMAL']),
            stream(attributes['TEXCOORD_0']), stream(primitive['indices']), jpeg)


def prepare():
    OUT.mkdir(parents=True, exist_ok=True)
    for name, digest in SOURCES:
        source = ROOT / 'Data' / 'Art' / 'Mint' / f'south-asian-{name}-head.glb'
        raw = source.read_bytes()
        if hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f'Unexpected head revision in {source}. Recheck the fit and eye landmarks.')
        positions, normals, uv, indices, jpeg = unpack(raw)
        with (OUT / (name+'.bin')).open('wb') as file:
            file.write(struct.pack('<II', len(positions)//12, len(indices)//4))
            for block in (positions, normals, uv, indices):
                file.write(block)
        (OUT / ('T_Lead' + name.title() + '.jpg')).write_bytes(jpeg)


if __name__ == '__main__':
    prepare()
