"""Bake selected CC0 glTF models for Dhaka Life. Needs NumPy and ImageMagick.
Run from the project root with a directory of source GLBs (see MODEL_CREDITS.md).
"""
import json
from pathlib import Path
import struct
import subprocess
import sys

import numpy as np


def read(file):
    data = (source / (file + '.glb')).read_bytes()
    size = struct.unpack_from('<I', data, 12)[0]
    doc = json.loads(data[20:20+size])
    binary = memoryview(data)[28+size:]

    # The Universal Base hair files are meshopt-compressed. Decode their
    # fallback buffer once, without requiring a decoder in the game.
    if 'EXT_meshopt_compression' in doc.get('extensionsUsed', []):
        decoded = subprocess.check_output(['node','-e', """
const {MeshoptDecoder: decoder} = require("meshoptimizer");
const file = require("fs").readFileSync(process.argv[1]);
const n = file.readUInt32LE(12);
const doc = JSON.parse(file.subarray(20,20+n));
const data = Buffer.alloc(doc.buffers[1].byteLength);
decoder.ready.then(() => {
    for (const view of doc.bufferViews) {
        const e = view.extensions?.EXT_meshopt_compression;
        if (!e) continue;
        const i = 28+n+(e.byteOffset || 0);
        decoder.decodeGltfBuffer(data.subarray(view.byteOffset, view.byteOffset+view.byteLength),
            e.count, e.byteStride, file.subarray(i, i+e.byteLength), e.mode, e.filter);
    }
    process.stdout.write(data);
});
""", file+'.glb'], cwd=source)

    def array(i):
        a = doc['accessors'][i]
        v = doc['bufferViews'][a['bufferView']]
        offset = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        dtype = np.dtype({5126:'<f4', 5123:'<u2', 5125:'<u4', 5121:'u1'}[a['componentType']])
        d = {'VEC2':2, 'VEC3':3, 'VEC4':4, 'SCALAR':1}[a['type']]
        return np.ndarray((a['count'], d), dtype, buffer=decoded if v.get("buffer",0) else binary, offset=offset,
                          strides=(v.get('byteStride', d*dtype.itemsize), dtype.itemsize))

    return doc, array, binary


def save(name, parts, prop=False):
    vertices, paint, triangles = [], [], []
    count = 0
    for points, colors, faces in parts:
        vertices.append(points)
        triangles.append(faces.astype(int).reshape(-1, 3)[:, ::-1] + count)
        paint.append(colors)
        count += len(points)
    xyz = np.concatenate(vertices)
    rgb = np.concatenate(paint)
    faces = np.concatenate(triangles)
    assert len(xyz) == len(rgb) and np.isfinite(xyz).all()
    assert faces.max() < len(xyz) < 65536 and faces.min() >= 0
    if prop:
        xyz -= xyz.min(0)
        xyz /= xyz.max(0)
        xyz -= [.5, 0, .5]
    output.write(struct.pack('<B', len(name)) + name.encode())
    output.write(struct.pack('<II', count, faces.size))
    output.write(xyz.astype('<f4').tobytes())
    output.write(rgb.astype('u1').tobytes())
    output.write(faces.astype('<u2').tobytes())


def prop(name):
    doc, a, binary = read(name)
    if doc.get('images'):
        v = doc['bufferViews'][doc['images'][0]['bufferView']]
        offset = v.get('byteOffset', 0)
        png = binary[offset:offset+v['byteLength']]
        pixels = subprocess.check_output(['magick', 'png:-', '-resize', '512x512!', '-depth', '8', 'rgb:-'], input=png)
        image = np.frombuffer(pixels, np.uint8).reshape(512, 512, 3)

    def visit(index, parent):
        node = doc['nodes'][index]
        x, y, z, w = node.get('rotation', [0, 0, 0, 1])
        cross = np.array([[0,-z,y], [z,0,-x], [-y,x,0]])
        matrix = np.eye(4)
        matrix[:3,:3] = (np.eye(3) + 2*w*cross + 2*cross@cross) * node.get('scale', [1]*3)
        matrix[:3,3] = node.get('translation', [0]*3)
        world = parent @ matrix
        for child in node.get('children', []):
            yield from visit(child, world)
        if 'mesh' not in node:
            return
        for p in doc['meshes'][node['mesh']]['primitives']:
            at = p['attributes']
            pts = a(at['POSITION']) @ world[:3,:3].T + world[:3,3]
            mat = doc['materials'][p['material']]
            material = mat['pbrMetallicRoughness']
            if 'baseColorTexture' in material:
                u, v = np.clip(a(at['TEXCOORD_0'])*512, 0, 511).astype(int).T
                colors = image[v,u]
            else:
                color = np.array(material['baseColorFactor'][:3])*255
                if name=='survival_pack':
                    color = np.sqrt(color/255)*255
                if mat['name'] in ('grass', 'plant'):
                    color = [66,139,73]
                colors = np.tile(color, (len(pts),1))
            yield pts*[1,1,-1], colors, a(p['indices'])

    parts = [p for i in doc['scenes'][0]['nodes'] for p in visit(i, np.eye(4))]
    save(name, parts, True)


def clothes(name):
    doc, a, _ = read(name)
    female = 'women' in name
    parts = []
    for node in doc['nodes']:
        if 'mesh' not in node or node['name'].endswith('_Head'):
            continue
        mesh = doc['meshes'][node['mesh']]
        body = mesh['name'].endswith('_Body')
        feet = mesh['name'].endswith('_Feet')
        joints = [doc['nodes'][j]['name'] for j in doc['skins'][node['skin']]['joints']]
        # Convert the modular pack's Z-up T pose to the game's relaxed pose.
        # Blend the arm rotation with the original weights across the shoulder.
        arm = np.array([('.' in j and 'Leg' not in j and 'Shoulder' not in j and 'Foot' not in j)
                        for j in joints])
        for p in mesh['primitives']:
            at = p['attributes']
            x, z, y = a(at['POSITION']).astype(float).T*100000
            y += node['translation'][1]*1000
            pos = np.array([x*(1.1 if female else 1), y*.951, z+58]).T
            blend = np.zeros(len(x))
            if body:
                blend = (arm[a(at['JOINTS_0'])] * a(at['WEIGHTS_0'])).sum(1).clip(0,1)
                across = np.sign(x)*(191+(y-(1443 if female else 1432))*.9)
                down = np.interp(abs(x), [0,150,340,590,850], [1510,1394,1090,830,648])
                bent = np.array([across, down, z+63]).T
                pos += (bent-pos)*blend[:,None]
            if name=='modular_womenWorker' and body:
                pos[:,1] -= 76*np.clip((1260-pos[:,1])/158,0,1)
            # RGB becomes a compact dye slot, arm influence and part index.
            mat = doc['materials'][p['material']]['name']
            slot = 0 if mat == 'Skin' else 1 if body else 3 if feet else 2
            if mat in ('White', 'Beige') and not name.endswith('womenCasual'):
                slot = 4
            if mat in ('Tie','Gold','Worker_Yellow','Worker_Vest','Red_Dark'):
                slot = 5 if mat!='Worker_Vest' else 4
            if mat == 'LimeGreen' or (mat=='LightBlue' and 'Farmer' in name):
                slot = 1
            if mat == 'Brown' and 'Farmer' in name and body:
                slot = 3
            if mat == 'Suit' and not body:
                slot = 1
            part = 1 if body else 2 if feet else 0
            dye = np.column_stack((np.full(len(x),slot), np.rint(255*blend), np.full(len(x),part)))
            # Collapse duplicate vertices at the FBX's hard edges, preserving
            # material seams. This lets Unity smooth the elbows and hands.
            _, keep, remap = np.unique(pos.round(2),axis=0,return_index=True,return_inverse=True)
            parts.append((pos[keep], dye[keep], remap.ravel()[a(p['indices'])]))
    save(name, parts)


def hairstyles():
    # Both sets use the same scalp template, with a different origin.
    for sex, origin in [('man',1.7), ('woman',1.649)]:
        doc, a, _ = read(sex)
        for m in doc['meshes']:
            name = m['name']
            if 'Beard' in name or (sex=='woman' and name!='Hair_Woman_Long'):
                continue
            p = m['primitives'][0]
            xyz = (a(p['attributes']['POSITION']) - [0, origin, .005 if sex=='woman' else 0])*[1260,1120,-1220]
            xyz += [0,1613,2]
            save(name, [(xyz, np.zeros_like(xyz), a(p['indices']) )])


source = Path(sys.argv[1])
with open('Assets/StreamingAssets/Dhaka/art.bin','wb') as output:
    output.write(b'ART1')
    for name in ('taxi sedan van suv hatchback-sports delivery apple banana grapes pineapple pear bowl plate '
                 'cup-tea pot-stew bread egg-cooked watermelon pumpkin cabbage eggplant tomato '
                 'pottedplant plantsmall2 plantsmall3 chaircushion chairdesk laptop books kitchenblender '
                 'kitchencoffeemachine bench plant-bushdetailed flower-redb flower-yellowa survival_pack').split():
        prop(name)
    for outfit in ('menCasual','menCasual2','menSuit','menWorker',
                   'womenCasual','womenSuit','womenWorker'):
        clothes('modular_'+outfit)
    hairstyles()
