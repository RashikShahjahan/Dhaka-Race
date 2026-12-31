"""Import the city's coloured GLB triangle meshes into DHK6."""
import gzip
import json
import math
import struct

import buildings
import entrances
import market
import shopfronts
import skyline
import atmosphere
import streetlife
from palette import paint as P, repaint
from streetscape import additions, bus_door, cycle_lap, transit_cabin


# IDs are shared with layout.cpp and World.cpp. Landmark IDs follow the place table.
STREET = ('old_0 old_1 old_2 old_3 suburb_0 suburb_1 suburb_2 office_0 office_1 office_2 '
          'luxury_0 luxury_1 luxury_2 mill_0 mill_1 mill_2 tree palm stall lamp').split()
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


JOINTS = ('pelvis spine head eyes upperarm_l upperarm_r lowerarm_l lowerarm_r '
          'hand_l hand_r thigh_l thigh_r calf_l calf_r foot_l foot_r').split()


def glb(path, extra=None, *, prop=None, workshop=False, person=False):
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
    weights, dye = bytearray(), bytearray()
    if workshop:
        # These exports are flattened into the project's local space. Never
        # silently drop a second object or a transform added in the editor.
        nodes = [node for node in doc['nodes'] if 'mesh' in node]
        if (len(doc['meshes']) != 1 or len(nodes) != 1 or ('skin' in nodes[0]) != person
                or {'matrix', 'scale', 'rotation', 'translation'}.intersection(nodes[0])):
            raise ValueError(f'Expected a single baked Blender mesh in {path}')
        if person:
            skin = doc['skins'][nodes[0]['skin']]
            names = [doc['nodes'][i]['name'] for i in skin['joints']]
            if sorted(names) != sorted(['root', *JOINTS]):
                raise ValueError(f'Expected the Dhaka skeleton in {path}')
            joint_ids = [-1 if name == 'root' else JOINTS.index(name) for name in names]
    # Landmark signs are separate transformed meshes.
    # The studio's street facades instead share one coordinate system across layers.
    layers = doc['meshes'] if name in STREET[:16] else doc['meshes'][:1]
    if prop:
        layers = [mesh for mesh in doc['meshes'] if mesh.get('name') == prop]
        if len(layers) != 1 or not doc.get('images'):
            raise ValueError(f'Expected one textured {prop} mesh in {path}')
    if (prop or name in STREET) and doc.get('images'):
        if len(doc['images']) != 1:
            raise ValueError('Expected one embedded atlas per textured model')
        image = bytes(view(doc['images'][0]['bufferView']))
    finish = 75 if prop == 'brass' else 245 if prop in ('crate', 'porcelain', 'jug') else 255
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
                # Glazed ceramics and moulded plastic use the smooth finish in M_Dhaka.
                colors.extend(bytes((255, 255, 255, finish)) * len(points))
            if workshop:
                tags = list(values(attributes['_FINISH'], 'SCALAR'))
                if len(tags) != len(points) or 'COLOR_0' not in attributes:
                    raise ValueError(f'Invalid Blender finish data in {path}')
                colors[4*first+3::4] = bytes(round(tag) for tag, in tags)
            if person:
                joints = values(attributes['JOINTS_0'], 'VEC4')
                influences = values(attributes['WEIGHTS_0'], 'VEC4')
                if any(doc['accessors'][attributes[k]]['count'] != len(points)
                       for k in ('JOINTS_0', 'WEIGHTS_0')):
                    raise ValueError('Mismatched skin influences')
                for ids, factors in zip(joints, influences):
                    if abs(sum(factors)-1) > .001 or min(factors) < 0:
                        raise ValueError(f'Invalid skin weights in {path}')
                    for joint, factor in zip(ids, factors):
                        index = joint_ids[joint]
                        if factor and index < 0:
                            raise ValueError('Root cannot deform a Dhaka character')
                        weights.extend(struct.pack('<H', (index << 11) | round(factor*2047) if factor else 0))
                for u, v in values(attributes['TEXCOORD_0'], 'VEC2'):
                    dye.extend(struct.pack('<ff', u, 1-v))
                if len(dye) != len(weights) or len(weights) != 2*len(colors):
                    raise ValueError('Mismatched skin attributes')
            elif image or workshop:
                for u, v in values(attributes['TEXCOORD_0'], 'VEC2'):
                    uv.extend(struct.pack('<ff', u, 1 - v))
            if (len(normals) != len(positions) or 3 * len(colors) != len(positions)
                    or ((image or workshop) and not person and len(uv) != 2 * len(colors))):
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
    return positions, normals, colors, uv, dye, triangles, image, weights


def street_lods(arrays, shell_faces=None):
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
        # A run of adjoining scallops or tall sun fins counts as one large
        # connected part. Drop all baked fittings at the farthest level.
        candidates = faces[:shell_faces] if level == 2 and shell_faces is not None else faces
        keep = [face for face in candidates if spans[root(face[0])] >= fraction * footprint]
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


# IDs match Scene::drawVehicle. Bus liveries share one pair of axles.
TRAFFIC = {21: 'Cycle', **{30+i: f'Bus{i}' for i in range(6)}, 36: 'CNG',
           37: 'Taxi', 38: 'Sedan', 39: 'Van', 40: 'SUV', 41: 'Delivery',
           42: 'Hatchback', 43: 'Motorcycle'}


def combined_vehicle(parts):
    """Batch the same body and wheels into one draw for distance and map views."""
    indices = bytearray()
    offset = 0
    for part in parts:
        for i, in struct.iter_unpack('<I', part[5]):
            indices.extend(struct.pack('<I', offset+i))
        offset += len(part[0]) // 12
    attributes = [b''.join(part[k] for part in parts) for k in range(4)]
    return (*attributes, b'', indices, b'', b'')


# Only painted body panels (finish 245), before splitting near and distant traffic.
LIVERIES = {
    0xffbb28: P.Mango, 0x078457: P.Jade, 0xc52241: P.Hibiscus, 0xb51b3d: P.Coral, 0x107672: P.Peacock,
    0x96c4b1: P.Mint, 0xdaa29f: P.Blush, 0xa1b6c6: P.Sky, 0xf5d392: P.Butter, 0xbda8bf: P.Lilac,
    0xabcaa4: P.Lime, 0xf6af20: P.Mango, 0x32758a: P.Lagoon, 0x245463: P.Peacock, 0xe1e6db: P.Cream,
    0x485466: P.Indigo, 0xeee5d0: P.Peach, 0xb73430: P.Coral, 0xd51d3e: P.Rose,
}


def traffic_parts(data):
    def load(name):
        path = data / 'Art/Blender' / (name + '.glb')
        return glb(path, workshop=True)

    for slot, name in enumerate(('Driver', 'Passenger', 'Rider', 'BrakeLight', 'Indicator'), 44):
        figure = load(name)
        yield slot, name, figure
        if name == 'Rider':
            yield 49, 'CyclePassenger', combined_vehicle((figure, cycle_lap()))

    doors = (bus_door(-1), bus_door(1))
    for i, panel in enumerate(doors):
        yield 907+i, ('BusLeft', 'BusRight')[i], panel
    axles = {}
    for model, name in TRAFFIC.items():
        chassis = 30 if 30 <= model <= 35 else model
        if chassis not in axles:
            prefix = 'Bus' if chassis == 30 else name
            wheels = ('RearWheels', 'FrontWheel') if chassis == 21 else (prefix+'Rear', prefix+'Front')
            axles[chassis] = tuple(load(wheel) for wheel in wheels)
            for i, wheel in enumerate(wheels):
                yield 650 + 2*(chassis-21) + i, wheel, axles[chassis][i]
        body = load(name)
        repaint(body[2], LIVERIES, finish=245)
        if 30 <= model <= 36:
            body = combined_vehicle((body,transit_cabin(model != 36)))
        yield 600+model, name, body
        whole = combined_vehicle((body, *axles[chassis], *(doors if chassis == 30 else ())))
        if model == 30:  # Buses and cars share one print atlas at both distances.
            whole = (*whole[:6], (data / 'Art/Transit.png').read_bytes(), b'')
        yield model, name, whole
        if model == 21:
            # Same frame, axle pivots and seat mounts at both distances.
            river = load('CycleRiver')
            repaint(river[2], LIVERIES, finish=245)
            yield 622, 'CycleRiver', river
            yield 623, 'CycleRiver', combined_vehicle((river, *axles[21]))


# One vertex-painted mesh per serving, with the origin on the table or palm.
SERVINGS = ('EggRice', 'MorogPolao', 'ChuiJhal', 'Kacchi', 'Tehari', 'RezalaPolao',
            'Omelette', 'Paratha', 'Singara', 'Firni', 'Naru', 'Bakarkhani',
            'Payesh', 'MilkToast', 'Lassi', 'Borhani', 'RiceSack', 'MilkCarton', 'BiscuitTin', 'DalRice')


def food_props(folder):
    for slot, name in [*enumerate(SERVINGS, 560), (955, 'FoodBox')]:
        yield slot, name, glb(folder / (name + '.glb'), workshop=True)


def shop_props(folder):
    # IDs match RoomLayout.h. Painted props use the same pivots as their predecessors.
    def painted(name):
        return glb(folder.parent / 'Blender' / (name + '.glb'), workshop=True)

    yield 923, 'chair', painted('CafeChair')
    yield 924, 'crate', glb(folder / 'plastic_crate_01.glb', prop='crate')
    yield 925, 'cup', painted('TeaCup')
    yield 926, 'teapot', painted('Teapot')
    yield 927, 'apple', glb(folder / 'food_apple_01.glb', prop='apple')
    yield 928, 'lemon', glb(folder / 'lemon.glb', prop='lemon')
    yield 929, 'lime', glb(folder / 'food_lime_01.glb', prop='lime')
    yield 930, 'succulent', glb(folder / 'potted_plant_04.glb', prop='succulent')
    yield 931, 'planter', glb(folder / 'potted_plant_02.glb', prop='planter')
    yield 932, 'foliage', glb(folder / 'potted_plant_02_leaves.glb', prop='foliage')
    yield 933, 'settee', painted('Settee')
    yield 934, 'sofa', painted('Sofa')
    yield 935, 'bench', painted('TravelBench')
    yield 936, 'jug', glb(folder / 'jug_01.glb', prop='jug')
    yield 937, 'brass', glb(folder / 'brass_vase_02.glb', prop='brass')
    yield 938, 'porcelain', glb(folder / 'ceramic_vase_01.glb', prop='porcelain')


def facade_props(folder):
    # Wall-mounted assets share the ground floors' local axes, with -Z facing out.
    yield 940, 'condenser', glb(folder / 'exterior_aircon_unit.glb', prop='condenser')
    yield 941, 'weathered', glb(folder / 'exterior_aircon_unit_rusted.glb', prop='weathered')
    yield 942, 'shutter', glb(folder / 'rollershutter_window_01.glb', prop='shutter')
    yield 943, 'blind', glb(folder / 'rollershutter_window_02.glb', prop='blind')
    yield 944, 'service', glb(folder / 'rollershutter_door.glb', prop='service')


def street_modules(folder):
    return {name: glb(folder / (name + '.glb'), workshop=True)
            for name in ('GalleryBay', 'SunScreen', 'BrickScreen', 'ShopBay', 'TradeSign', 'ChaCart',
                         'Builders', 'Bicycle', 'BenchPot', 'FruitCart', 'NoticeBin', 'Pole', 'Lines')}


# Keep 897..899 for construction storeys. Match TreeMeshes in LifeTypes.h.
SPECIES = dict(Mango=882, MastTree=885, Krishnachura=888, FanPalm=891, Coconut=894,
               Banyan=600, Mahogany=603, Bakul=606)


def models(data, places):
    city = data / 'City'
    folder = data / 'Art/Blender'
    sources = {i: name for i, name in enumerate(STREET, 1)}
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

    def building_part(name):
        path = folder / (name + '.glb')
        try:
            mesh = glb(path, workshop=True)
            buildings.classify_joinery(mesh[2])
            return mesh
        except Exception as error:
            raise ValueError(f'Cannot bake {path}: {error}') from error

    for model, name in sources.items():
        path = city / 'Models' / (name + '.glb')
        if path.parent != city / 'Models':
            raise ValueError(f'Invalid model name {name}')
        try:
            arrays = glb(path, extras.get(name))
        except Exception as error:
            raise ValueError(f'Cannot bake {path}: {error}') from error
        shell_faces = len(arrays[5]) // 12
        if model <= len(STREET):
            # Keep the layout's reference dimensions independent of canopy detail.
            axes = zip(*struct.iter_unpack('<3f', arrays[0]))
            sizes.append(struct.pack('<3f', *((max(axis) - min(axis)) * .195 for axis in axes)))
        if model <= 16:
            # Preserve the original address heights and shop artwork only.
            # No triangle from the old building is written to the city archive.
            base = 'Base_'+name
            parts = {base: building_part(base)}
            repaint(parts[base][2], {0xbeac91: P.Peach, 0xf6e5be: P.Cream, 0xf5d89e: P.Butter,
                                     0x127458: P.Bottle, 0xa72d58: P.Rose, 0x2a4482: P.Indigo,
                                     0x94262a: P.Hibiscus, 0x163c70: P.River, 0x72302d: P.Chai, 0x16513b: P.Jade})
            plate = list(parts[base])
            plate[6] = arrays[6]
            append(model, base, plate)
            for level, offset in enumerate((700, 800), 1):
                append(model+offset, base, buildings.assemble(parts, [(base, 0, 0, 0, 1)], level))
            continue
        if name in ('tree', 'palm'):
            tree = 'RainTree' if name == 'tree' else 'Palm'
            for level, offset in enumerate((0, 700, 800)):
                asset = tree+str(level)
                append(model+offset, asset, glb(folder/(asset+'.glb'), workshop=True))
            continue
        append(model, name, arrays)
        if model <= len(STREET):
            for level, lod in street_lods(arrays, shell_faces):
                append(600 + level * 100 + model, f'{name}_lod{level}', lod)

    append(23, 'Launch', glb(folder/'Launch.glb', workshop=True))
    for name, first in SPECIES.items():
        for level in range(3):
            asset = name+str(level)
            append(first+level, asset, glb(folder/(asset+'.glb'), workshop=True))
    for model, name in ((609, 'Verge'), (610, 'Petals')):
        append(model, name, glb(folder/(name+'.glb'), workshop=True))
    for part in buildings.modules(building_part):
        append(*part)
    for part in entrances.modules():
        append(*part)
    for part in market.modules():
        append(*part)
    for model in range(1, 5):
        append(415+model, f'MarketSigns{model}', market.signs(model))
    for part in atmosphere.modules():
        append(*part)
    for part in streetlife.modules():
        append(*part)
    for part in skyline.modules():
        append(*part)
    for part in traffic_parts(data):
        append(*part)
    for part in food_props(folder):
        append(*part)
    for slot, name in ((939, 'TeaTable'), (106, 'Vendor0'), (107, 'Vendor1')):
        append(slot, name, glb(folder/(name+'.glb'), workshop=True, person=slot in (106,107)))
    modules = street_modules(folder)
    for model, name, arrays in additions((data / 'Art/Shopfronts.png').read_bytes(), modules):
        append(model, name, shopfronts.atlas_uv(arrays))
    for model, name, arrays in shopfronts.shops(data / 'Art/Trades.json'):
        append(model, name, shopfronts.atlas_uv(arrays))
    for props in (shop_props, facade_props):
        for part in props(data / 'Art/PolyHaven'):
            append(*part)
    return meshes, block(b''.join(sizes), 12)
