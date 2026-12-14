"""Import the city's coloured GLB triangle meshes and ART1 vehicles into DHK2."""
import gzip
import json
import math
import struct

from facades import dress


# IDs are shared with layout.cpp and World.cpp. Landmark IDs follow the place table.
STREET = ('old_0 old_1 old_2 old_3 suburb_0 suburb_1 suburb_2 office_0 office_1 office_2 '
          'luxury_0 luxury_1 luxury_2 mill_0 mill_1 mill_2 tree palm stall lamp').split()
CARS = {
    'taxi': (.39, .365, .85), 'sedan': (.393, .33, .88), 'van': (.407, .436, .94),
    'suv': (.41, .391, .893), 'delivery': (.43, .496, 1.02), 'hatchback-sports': (.384, .323, .797),
}
FRUIT_MIN, FRUIT_MAX = struct.unpack('<ff', struct.pack('<ff', 1.08, 1.46))
STRIDES = (12, 12, 4, 8, 8, 4, 1, 8)  # position, normal, tint, UV, dye, indices, image, weights


def block(data, stride=1):
    if len(data) % stride:
        raise ValueError('Misaligned DHK2 block')
    return struct.pack('<I', len(data) // stride) + data


def text(value):
    data = value.encode('utf-8')
    if len(data) > 4096:
        raise ValueError('DHK2 string exceeds 4096 bytes')
    return block(data)


def read(stream, size):
    data = stream.read(size)
    if len(data) != size:
        raise ValueError('Truncated input')
    return data


def number(stream):
    return struct.unpack('<I', read(stream, 4))[0]


def details(path):
    """Standalone untextured storefronts, rooftop gardens and market produce."""
    with gzip.open(path) as stream:
        while model := number(stream):
            name = read(stream, number(stream)).decode()
            if STREET[model - 1] != name:
                raise ValueError(f'Unexpected detail mesh {name}')
            yield name, [read(stream, number(stream) * size) for size in STRIDES]


def gamma(value):
    value = min(1, max(0, value))
    return round(255 * (12.92 * value if value <= .0031308 else 1.055 * value ** (1 / 2.4) - .055))


def glb(path, extra):
    """Use the same local axes, mesh layers and single embedded atlas as the original street kit."""
    with path.open('rb') as f:
        magic, version, length, size, kind = struct.unpack('<4sIII4s', read(f, 20))
        if (magic, version, length, kind) != (b'glTF', 2, path.stat().st_size, b'JSON'):
            raise ValueError('Expected a GLB 2.0 file')
        doc = json.loads(read(f, size))
        size, kind = struct.unpack('<I4s', read(f, 8))
        if kind != b'BIN\0':
            raise ValueError('Expected embedded GLB buffer')
        buffer = read(f, size)

    def view(index):
        v = doc['bufferViews'][index]
        start = v.get('byteOffset', 0)
        end = start + v['byteLength']
        if v.get('buffer', 0) or not 0 <= start <= end <= len(buffer):
            raise ValueError('Invalid embedded buffer view')
        return memoryview(buffer)[start:end]

    def values(index, shape):
        a = doc['accessors'][index]
        if a['type'] != shape or 'sparse' in a:
            raise ValueError(f'Unsupported {shape} accessor')
        components = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[shape]
        code = {5121: 'B', 5123: 'H', 5125: 'I', 5126: 'f'}[a['componentType']]
        item = struct.Struct('<' + code * components)
        data = view(a['bufferView'])
        step = doc['bufferViews'][a['bufferView']].get('byteStride', item.size)
        offset = a.get('byteOffset', 0)
        if offset < 0 or step < item.size or not 0 < a['count'] <= 5000000:
            raise ValueError('Invalid accessor extent')
        for i in range(a['count']):
            row = item.unpack_from(data, offset + step * i)
            if code == 'f' and not all(map(math.isfinite, row)):
                raise ValueError('Non-finite mesh data')
            if a.get('normalized'):
                row = tuple(v / ((1 << (item.size * 8 // components)) - 1) for v in row)
            yield row

    name = path.stem
    positions, normals, colors, uv, triangles = (bytearray() for _ in range(5))
    image = b''
    # Landmark signs and the ferry's decals are separate transformed meshes.
    # The studio's street facades instead share one coordinate system across layers.
    layers = doc['meshes'] if name in STREET[:16] else doc['meshes'][:1]
    if name in STREET and doc.get('images'):
        if len(doc['images']) != 1:
            raise ValueError('DHK2 supports one atlas per street model')
        image = bytes(view(doc['images'][0]['bufferView']))
    for layer, mesh in enumerate(layers):
        for part in mesh['primitives']:
            if part.get('mode', 4) != 4:
                raise ValueError('Expected triangle primitives')
            attributes = part['attributes']
            first = len(positions) // 12
            points = list(values(attributes['POSITION'], 'VEC3'))
            for x, y, z in points:
                positions.extend(struct.pack('<3f', x, y, -z))
            for x, y, z in values(attributes['NORMAL'], 'VEC3'):
                normals.extend(struct.pack('<3f', x, y, -z))
            if 'COLOR_0' in attributes:
                color = attributes['COLOR_0']
                for rgb in values(color, doc['accessors'][color]['type']):
                    colors.extend((*map(gamma, rgb[:3]), 255))
            else:
                colors.extend(b'\xff' * (4 * len(points)))
            if image:
                for u, v in values(attributes['TEXCOORD_0'], 'VEC2'):
                    uv.extend(struct.pack('<ff', u, 1 - v))
            if len(normals) != len(positions) or 3 * len(colors) != len(positions) or (image and len(uv) != 2 * len(colors)):
                raise ValueError('Mismatched vertex attributes')
            indices = ([i for i, in values(part['indices'], 'SCALAR')] if 'indices' in part
                       else list(range(len(points))))
            if len(indices) % 3 or not indices or max(indices) >= len(points):
                raise ValueError('Invalid triangle indices')
            # Reflect Z and reverse winding. Duplicate the balcony foliage for its back face.
            faces = bytearray()
            for j in range(len(indices), 0, -3):
                a, b, c = indices[j-3:j]
                if name == 'stall' and all(FRUIT_MIN < points[i][1] < FRUIT_MAX for i in (a, b, c)):
                    continue  # replaced by the modelled produce
                faces.extend(struct.pack('<3I', first + c, first + b, first + a))
            triangles.extend(faces)
            if layer == 2:
                triangles.extend(struct.pack(f'<{len(indices)}I', *(first + i for i in indices)))
    if not positions or not triangles:
        raise ValueError('Empty mesh')
    if extra:
        first = len(positions) // 12
        if not uv:
            uv.extend(struct.pack('<ff', -2, -2) * first)
        for target, source in zip((positions, normals, colors, uv), extra):
            target.extend(source)
        for i, in struct.iter_unpack('<I', extra[5]):
            triangles.extend(struct.pack('<I', first + i))
    return positions, normals, colors, uv, b'', triangles, image, b''


def street_lods(arrays):
    """Drop whole small parts, never individual faces or UV seams of a retained part."""
    xyz, normals, colors, uv, _, indices, _, _ = arrays
    points = list(struct.iter_unpack('<3f', xyz))
    faces = list(struct.iter_unpack('<3I', indices))
    # Exporters split vertices at hard edges. Weld positions for connectivity
    # only, keeping all original attributes when compacting the index buffer.
    roots = {}
    parent = [roots.setdefault(p, i) for i, p in enumerate(points)]

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for a, b, c in faces:
        first = root(a)
        parent[root(b)] = first
        parent[root(c)] = first
    parts = {}
    for i, point in enumerate(points):
        parts.setdefault(root(i), []).append(point)
    spans = {k: max(max(axis) - min(axis) for axis in zip(*group)) for k, group in parts.items()}
    # Scale by footprint so taller variants retain the same street-level detail.
    footprint = max(max(axis) - min(axis) for axis in list(zip(*points))[::2])
    previous = len(faces)
    for level, fraction in enumerate((.065, .15), 1):
        keep = [face for face in faces if spans[root(face[0])] >= fraction * footprint]
        if not keep or len(keep) >= .95 * previous:
            continue
        previous = len(keep)
        remap = {}
        tris = bytearray()
        for face in keep:
            tris.extend(struct.pack('<3I', *(remap.setdefault(i, len(remap)) for i in face)))
        def compact(data, stride):
            return b''.join(data[i*stride:(i+1)*stride] for i in remap) if data else b''
        # The renderer shares the full model's atlas and placement transform.
        yield level, (compact(xyz, 12), compact(normals, 12), compact(colors, 4),
                       compact(uv, 8), b'', tris, b'', b'')


def vehicles(path):
    cars = {}
    with path.open('rb') as f:
        if read(f, 4) != b'ART1':
            raise ValueError('Expected ART1')
        while length := f.read(1):
            name = read(f, length[0]).decode()
            count, size = number(f), number(f)
            xyz, rgb, faces = read(f, count * 12), read(f, count * 3), read(f, size * 2)
            if name not in CARS:
                continue
            width, height, depth = CARS[name]
            points = [(-x * width, y * height, -z * depth) for x, y, z in struct.iter_unpack('<fff', xyz)]
            normals = [[0., 0., 0.] for _ in points]
            indices = bytearray()
            for a, b, c in struct.iter_unpack('<HHH', faces):
                indices.extend(struct.pack('<III', a, b, c))
                x, y, z = (v - u for u, v in zip(points[a], points[b]))
                i, j, k = (v - u for u, v in zip(points[a], points[c]))
                for vertex in (a, b, c):
                    n = normals[vertex]
                    n[0] += y*k - z*j
                    n[1] += z*i - x*k
                    n[2] += x*j - y*i
            vertices = b''.join(struct.pack('<3f', *p) for p in points)
            directions = b''.join(struct.pack('<3f', *(v / (math.hypot(*n) or 1) for v in n)) for n in normals)
            colors = b''.join(rgb[i:i+3] + b'\xff' for i in range(0, len(rgb), 3))
            cars[name] = vertices, directions, colors, b'', b'', indices, b'', b''
    return cars


def models(data, places):
    city = data / 'City'
    sources = {i: name for i, name in enumerate(STREET, 1)}
    sources[23] = 'ferry'
    for i, place in enumerate(places):
        if place['kind'] == 'landmark':
            sources[200 + i] = place['style']
    extras = dict(details(data / 'Art/Details.gz'))
    sizes = [bytes(12)]  # street IDs start at 1
    meshes = bytearray()

    def append(model, name, arrays):
        meshes.extend(struct.pack('<I', model) + text(name))
        for array, stride in zip(arrays, STRIDES):
            meshes.extend(block(array, stride))

    for model, name in sources.items():
        path = city / 'Models' / (name + '.glb')
        if path.parent != city / 'Models':
            raise ValueError(f'Invalid model name {name}')
        try:
            arrays = glb(path, extras.get(name))
        except Exception as error:
            raise ValueError(f'Cannot bake {path}: {error}') from error
        dress(name, arrays)
        append(model, name, arrays)
        if model <= len(STREET):
            axes = zip(*struct.iter_unpack('<3f', arrays[0]))
            sizes.append(struct.pack('<3f', *((max(axis) - min(axis)) * .195 for axis in axes)))
            for level, lod in street_lods(arrays):
                append(600 + level * 100 + model, f'{name}_lod{level}', lod)
    cars = vehicles(city / 'art.bin')
    for model, name in enumerate(CARS, 37):
        append(model, name, cars[name])
    return meshes, block(b''.join(sizes), 12)
