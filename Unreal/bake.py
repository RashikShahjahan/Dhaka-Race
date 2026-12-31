"""Build Content/Runtime/Dhaka.dhk from the offline city and art sources."""
import argparse
import fcntl
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

import world
import skyline
from palette import SWATCHES, paint as P
from models import STREET, STRIDES, TRAFFIC, block, models, number, read, text

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent / 'Tools'))
import seed_city

FIRST = ('Runa Arman Farah Imran Shila Tuhin Nadia Sohan Nabila Kamal Afsana Raihan Lamia '
         'Ishaan Rina Tamim Nusrat Joy Tithi Hasan Mousumi Sajid Keya Shuvo').split()
LAST = 'Islam Hasan Rahman Das Sarker Khan Ahmed Roy Chowdhury Haque Karim Bose Hossain Ali Akter Biswas'.split()
# Keep the original order of the seeded outfit choices.
FABRICS = (P.Hibiscus, P.River, P.Bottle, P.Saffron, P.Plum, P.Mango, P.Peacock, P.Leaf,
           0x933d50, P.Butter, 0x365963, 0x685087, P.Indigo, P.Coral, P.Lagoon, P.Rose,
           P.Sky, P.Ink, P.Jade, 0xac355a, P.Peach, P.Chai, P.Lilac, 0x284767)
TRIM = (P.Mango, P.Cream, P.Lagoon, P.Hibiscus, P.Plum, P.Indigo, P.Papaya, P.Mint)


def table(city, name):
    return json.loads((city / (name + '.json')).read_bytes())


def appearance(i, age):
    def mix(value):
        x = value + 0x9e3779b9
        x = ((x ^ (x >> 16)) * 0x7feb352d) & 0xffffffff
        x = ((x ^ (x >> 15)) * 0x846ca68b) & 0xffffffff
        return x ^ (x >> 16)

    key = mix(i)
    pair = 16 + key % 5 if age < 16 else 21 + key % 5 if age >= 65 else key % 16
    color = mix(i ^ 0x253a9)
    cloth = FABRICS[color % len(FABRICS)]
    trim = TRIM[(color >> 8) % len(TRIM)]
    return struct.pack('<i3sB3sB', 4 + 2 * pair + i % 2, cloth.to_bytes(3, 'big'), 255, trim.to_bytes(3, 'big'), 255)


def routines(city, work):
    # A hand-edited DAY1 file takes precedence over automatic sampling. Never
    # write a generated population over the author's city sources.
    bundled = city / 'routines.bin'
    original_key, original_hash = (city / 'routines.sha256').read_text().split()
    key = seed_city.input_key(city)
    if bundled.exists() and (key == original_key or digest(bundled) != original_hash):
        return bundled
    cached = work.parent / 'routines.bin'
    stamp = cached.with_suffix('.sha256')
    if cached.exists() and stamp.exists() and stamp.read_text().split() == [key, digest(cached)]:
        return cached
    print('Sampling households and routing residents…', flush=True)
    seed_city.generate(city, work)
    if (work / stamp.name).read_text().split()[0] != key:
        raise RuntimeError('Population inputs changed during generation')
    os.replace(work / cached.name, cached)
    os.replace(work / stamp.name, stamp)
    return cached


def residents(city, routes_path, districts, node_count):
    venues = table(city, 'venues')['venues']
    people, stops = [], bytearray()
    family = None
    with routes_path.open('rb') as f:
        if read(f, 4) != b'DAY1':
            raise ValueError('Expected DAY1 routines.bin')
        count = number(f)
        if not 0 < count <= 200000:
            raise ValueError('Invalid resident count')
        for i in range(count):
            group, zone, age, role, leisure = struct.unpack('<HBBBB', read(f, 6))
            if group != family:
                family, adult = group, i
                if age < 18:
                    raise ValueError(f'Family {family} needs an adult first')
            companion = adult if age < 5 else -1
            name = FIRST[i % len(FIRST)] + ' ' + LAST[group % len(LAST)]
            person = text(name) + struct.pack('<6i', group, age, role, leisure, districts[zone], companion)
            routes = bytearray()
            ends = []
            for leg in range(2):
                venue, size = struct.unpack('<HH', read(f, 4))
                v = venues[venue]
                path = read(f, size * 4)
                indices = struct.unpack(f'<{size}I', path)
                if size < 2 or max(indices) >= node_count or (leg and indices[0] != home):
                    raise ValueError(f'Invalid route for resident {i}. Regenerate routines.bin with Tools/seed_city.py')
                home = indices[0]
                ends.append(indices[-1])
                routes.extend(text(v['name'] or v['category']) + text(v['category']) + block(path, 4))
            people.append((person + appearance(i, age), routes))
            stops.extend(struct.pack('<4i', home, *ends, companion))
        if f.read(1):
            raise ValueError('Unexpected trailing data in routines.bin')
    return people, block(stops, 16)


def pastime(p):
    if any(k in p['name'] for k in ('Park', 'Garden', 'Lake', 'Udyan')):
        return 'Picnic'
    if any(k in p['name'] for k in ('University', 'Book', 'Academy')):
        return 'Book club'
    return 'Sketching' if p['kind'] == 'landmark' else 'Tea with friends'


def destinations(city, places, spawns):
    contacts = table(city, 'contacts')
    anchors = {p['name']: (p['x'], p['z']) for p in places}
    if len(contacts) != 10 or 'Sadarghat' not in anchors:
        raise ValueError('The game requires ten contacts and the Sadarghat home anchor')
    population = seed_city.full_population(city)
    traffic = table(city, 'congestion')
    samples = [(x, z, area['mci']) for area in traffic['areas']
               for x, z in zip(area['xy'][::2], area['xy'][1::2])]
    result = bytearray(struct.pack('<I', len(places)))
    for i, p in enumerate(places):
        x, z = p['x'], p['z']

        def distance(point):
            return (x - point[0]) ** 2 + (z - point[1]) ** 2

        friend = min(range(len(contacts)), key=lambda j: distance(anchors[contacts[j]['area']]))
        nearest = min(samples, key=distance, default=None)
        local = nearest[2] if nearest and distance(nearest) < 1500**2 else traffic['city']
        if len(local) != 96 or len(traffic['city']) != 96:
            raise ValueError('Expected 96 congestion samples per profile')
        result.extend(text(p['name']) + text(p['kind']) + text(p['style']) + text(pastime(p)))
        result.extend(struct.pack('<ffi', x, z, friend) + spawns[i*12:i*12+12])
        count, surveyed = population[p['name']] if p['kind'] == 'district' else (0, False)
        result.extend(struct.pack('<ii', count, surveyed))
        result.extend(struct.pack('<96f', *((a + b) / 2000 for a, b in zip(local, traffic['city']))))
    items = table(city, 'catalog')['items']
    if not 0 < len(items) <= 1000:
        raise ValueError('Invalid catalog size')
    result.extend(struct.pack('<I', len(items)))
    for item in items:
        result.extend(text(item['name']) + text(item['category']) + text(item['id']) + struct.pack('<i', item['price']))
    # Signs are positioned in the same local X coordinates as the imported meshes.
    signs, stock = table(city, 'shops'), table(city, 'stock')
    ids = {item['id']: i for i, item in enumerate(items)}
    if len(ids) != len(items) or any(not 0 <= item['price'] <= 1000000 for item in items):
        raise ValueError('Invalid catalog ids or prices')
    for products in stock.values():
        if len(products) > 5 or any(key not in ids for key in products):
            raise ValueError('Expected at most five known catalog ids per shop')
    for name in STREET:
        shops = signs[name]
        if name == 'stall':
            shops = [dict(en='Fruit stall', type='stall', offset=0)]
        result.extend(struct.pack('<I', len(shops)))
        for sign in shops:
            kind = sign['type'] or ('work' if name.startswith('mill') else 'home')
            products = stock.get(sign['en'], stock.get(kind, []))
            result.extend(text(sign['en']) + text(kind) + struct.pack('<fI', sign['offset'], len(products)))
            for key in products:
                result.extend(struct.pack('<I', ids[key]))
    for c in contacts:
        result.extend(text(c['name']) + text(c['line']) + text(c['reply']) + text(c['activity'])
                      + struct.pack('<i', c['voice']))
    return result


def graph(city):
    with (city / 'dhaka.bin').open('rb') as f:
        if read(f, 4) != b'DHK1':
            raise ValueError('Expected DHK1 city database')
        header = json.loads(read(f, number(f)))
        names = header['names']
        nodes, edges = read(f, number(f)), read(f, number(f))
        if not nodes or not edges or len(nodes) % 8 or len(edges) % 12:
            raise ValueError('Invalid graph dimensions')
        for a, b, flags in struct.iter_unpack('<III', edges):
            if max(a, b) >= len(nodes) // 8 or flags >> 8 >= len(names):
                raise ValueError('Invalid graph edge')
        for _ in range(5):
            f.seek(number(f), 1)  # historical game metadata
        return names, nodes, edges, f.read(), {p[0]: p[4] for p in header['places'] if p[3] == 'district'}


def cached_stage(work, name, inputs, generate):
    """One replaceable, checksummed entry per stage. Never trust a partial cache."""
    path = work.parent / (name + '.bin')
    h = hashlib.sha256()
    for part in inputs:
        h.update(struct.pack('<Q', len(part)))
        h.update(part)
    key = h.digest()
    if path.is_file():
        with path.open('rb') as f:
            if f.read(32) == key:
                checksum = f.read(32)
                data = f.read()
                if checksum == hashlib.sha256(data).digest():
                    return data
    data = generate()
    with (work / path.name).open('wb') as f:
        f.write(key)
        f.write(hashlib.sha256(data).digest())
        f.write(data)
    os.replace(work / path.name, path)
    return data


def studio_assets(path):
    """Keep the remaining Studio meshes and animation. Homes now build on demand."""
    result = io.BytesIO()
    with gzip.open(path) as source, gzip.GzipFile(fileobj=result, mode='wb', compresslevel=3, mtime=0) as out:
        while model := number(source):
            name = read(source, number(source))
            keep = model not in TRAFFIC and not 500 <= model < 548
            if keep:
                out.write(struct.pack('<I', model) + block(name))
            for stride in STRIDES:
                array = read(source, number(source)*stride)
                if keep:
                    out.write(block(array, stride))
        out.write(struct.pack('<I', 0))
        shutil.copyfileobj(source, out)
    return result.getvalue()


def build(data, work, output, inspect=None, *, place_key=None):
    city = data / 'City'
    names, nodes, edges, polygons, original = graph(city)
    places = table(city, 'places')['places']
    districts = [i for i, p in enumerate(places) if p['kind'] == 'district']
    if not districts or len(places) > 300:
        raise ValueError('Invalid place table')
    config = json.loads((city / 'world.json').read_bytes(), object_pairs_hook=world.unique)
    rules = world.settings(config, places)
    if inspect and inspect not in rules:
        raise ValueError(f'Unknown district {inspect!r}')
    code = [Path(__file__).read_bytes(), (ROOT / 'models.py').read_bytes()]

    def cached(name, inputs, generate):
        return cached_stage(work, name, code + inputs, generate)

    # The runtime place table can be reordered independently of layout seeds
    # and DAY1's original district numbers. Keep the matching spawn per place.
    order = list(range(len(places)))
    if place_key:
        order.sort(key=lambda i: place_key(places[i]))
    runtime_index = {old: new for new, old in enumerate(order)}
    people, stops = residents(city, routines(city, work), [runtime_index[i] for i in districts], len(nodes) // 8)
    landmarks = [(i, p['style']) for i, p in enumerate(places) if p['kind'] == 'landmark']
    sources = [data / 'Art/Details.gz', data / 'Art/Transit.png', data / 'Art/Shopfronts.png',
               data / 'Art/Trades.json', ROOT / 'shopfronts.py',
               ROOT / 'atmosphere.py', ROOT / 'streetlife.py', ROOT / 'skyline.py', ROOT / 'streetscape.py', ROOT / 'entrances.py', ROOT / 'market.py', ROOT / 'facades.py', ROOT / 'buildings.py', ROOT / 'rooftops.py', ROOT / 'palette.py', SWATCHES]
    sources.extend(sorted((city / 'Models').glob('*.glb')))
    sources.extend(sorted((data / 'Art/PolyHaven').glob('*.glb')))
    sources.extend(sorted((data / 'Art/Blender').glob('*.glb')))
    model_key = [(path.name, digest(path)) for path in sources]

    def convert():
        meshes, sizes = models(data, places)
        return sizes + meshes

    assets = cached('models', [json.dumps([landmarks, model_key]).encode()], convert)
    split = 4 + struct.unpack_from('<I', assets)[0] * 12
    sizes, meshes = assets[:split], assets[split:]
    grid = table(city, 'density')
    w, h, values = grid['width'], grid['height'], grid['peoplePerKm2']
    if not (1 < w <= 10000 and 1 < h <= 10000 and w*h == len(values) and grid['dx'] > 0 and grid['dz'] > 0):
        raise ValueError('Invalid density grid')
    density = struct.pack('<4f3I', grid['x'], grid['z'], grid['dx'], grid['dz'], w, h, len(values))
    density += struct.pack(f'<{len(values)}i', *values)
    anchors = bytearray()
    for place in places:
        style = -1 if place['kind'] == 'landmark' else 0
        if place['kind'] == 'district':
            # Preserve the historical sequence of placement draws, including
            # the extra random draw for office/luxury parcels. Only the district
            # pass uses edited styles, so they cannot perturb other footprints.
            style = {'old': 1, 'office': 8, 'luxury': 11, 'mill': 14}.get(original.get(place['name']), 5)
            place['style'] = rules[place['name']]['profile']
        anchors.extend(struct.pack('<ffi', place['x'], place['z'], style))
    # The helper consumes length-prefixed arrays and the original DHK1 polygon section.
    inputs = block(nodes, 8) + block(edges, 12) + block(anchors, 12) + density + sizes + polygons + stops

    def place_lots():
        binary = work / 'layout'
        subprocess.run(['clang++', '-std=c++20', '-O2', '-ffp-contract=off', '-I', ROOT / 'Source/DhakaLife',
                        ROOT / 'layout.cpp', '-o', binary], check=True)
        return subprocess.check_output([binary], input=inputs)

    layout = io.BytesIO(cached('layout', [inputs, (ROOT / 'layout.cpp').read_bytes(),
                                         (ROOT / 'Source/DhakaLife/LifeTypes.h').read_bytes()], place_lots))
    if number(layout) != len(places):
        raise ValueError('Missing place spawns')
    spawns = read(layout, 12 * len(places))
    if number(layout) != 3 * len(people):
        raise ValueError('Missing resident seats')
    seats = read(layout, 24 * len(people))
    spawn_points = [(x / world.UNITS, z / world.UNITS) for x, z, _ in struct.iter_unpack('<3f', spawns)]
    if inspect:
        world.export(work, inspect, config, rules, layout, sizes, nodes, edges, spawn_points, places)
        return

    code.append((ROOT / 'world.py').read_bytes())
    sites, summary, architecture = world.scenery(layout, rules, sizes, cached, spawn_points, (names, nodes, edges))
    skyline.mosque_roofs(table(city, 'venues')['venues'], world.SITE.iter_unpack(sites), architecture, world.UNITS)
    (work / 'districts.json').write_text(json.dumps(summary, indent=2, ensure_ascii=False) + '\n')

    # gzread transparently continues into the second gzip member. Studio.gz holds
    # the original custom meshes, sampled bones and END1, with no city tables.
    with output.open('wb') as raw:
        with gzip.GzipFile(filename='', fileobj=raw, mode='wb', compresslevel=3, mtime=0) as archive:
            archive.write(b'DHK6' + block(nodes, 8) + block(edges, 4))
            archive.write(struct.pack('<I', len(names)) + b''.join(map(text, names)))
            archive.write(destinations(city, [places[i] for i in order],
                                       b''.join(spawns[i*12:i*12+12] for i in order)))
            archive.write(density + struct.pack('<I', len(people)))
            for i, (person, routes) in enumerate(people):
                archive.write(person + seats[24*i:24*i+24] + routes)
            archive.write(block(sites, world.SITE.size))
            archive.write(architecture)
            shutil.copyfileobj(layout, archive)  # city map and ground mask
            with gzip.open(data / 'Art/Portraits.gz') as portraits:
                shutil.copyfileobj(portraits, archive)
            archive.write(meshes)
        studio = data / 'Art/Studio.gz'
        raw.write(cached('studio', [digest(studio).encode()], lambda: studio_assets(studio)))
    with gzip.open(output) as check:
        tail = b''
        while chunk := check.read(1024 * 1024):
            tail = (tail + chunk)[-4:]
        if tail != b'END1':
            raise ValueError('Missing DHK6 end marker')


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()


def fingerprint(data):
    city = data / 'City'
    files = [ROOT / name for name in ('bake.py', 'world.py', 'models.py', 'entrances.py', 'market.py', 'facades.py', 'buildings.py', 'streetscape.py', 'streetlife.py', 'atmosphere.py', 'skyline.py', 'shopfronts.py', 'layout.cpp', 'Source/DhakaLife/LifeTypes.h')]
    files.extend((ROOT / 'palette.py', ROOT / 'rooftops.py', SWATCHES))
    files.extend(city / name for name in ('dhaka.bin', 'routines.sha256', 'census.json',
                                          'places.json', 'world.json', 'contacts.json',
                                          'catalog.json', 'shops.json', 'stock.json', 'congestion.json', 'density.json', 'venues.json'))
    if (city / 'routines.bin').exists():
        files.append(city / 'routines.bin')
    files.extend((city / 'Models').glob('*.glb'))
    files.extend((data / 'Art').glob('*.gz'))
    files.extend((data / 'Art/PolyHaven').glob('*.glb'))
    files.extend((data / 'Art/Blender').glob('*.glb'))
    files.extend(data / 'Art' / name for name in ('Shopfronts.png', 'Trades.json', 'Transit.png'))
    h = hashlib.sha256(Path(seed_city.__file__).read_bytes())
    for path in sorted(files):
        h.update(path.relative_to(data if data in path.parents else ROOT).as_posix().encode() + b'\0')
        h.update(digest(path).encode())
    return h.hexdigest()


def bake(root=ROOT, inspect=None):
    data = root / 'Data'
    target = root / 'Content/Runtime/Dhaka.dhk'
    cache = root / 'Intermediate/Dhaka'
    target.parent.mkdir(parents=True, exist_ok=True)
    cache.mkdir(parents=True, exist_ok=True)
    stamp = cache / 'inputs.sha256'
    report = cache / 'districts.json'
    with (cache / 'lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        source = fingerprint(data)
        if (not inspect and target.is_file() and stamp.is_file() and report.is_file()
                and stamp.read_text().split() == [source, digest(target), digest(report)]):
            return False
        print(f'Preparing {inspect}…' if inspect else 'Baking Dhaka.dhk from city data and models…', flush=True)
        with tempfile.TemporaryDirectory(dir=cache) as folder:
            work = Path(folder)
            output = work / target.name
            build(data, work, output, inspect)
            if fingerprint(data) != source:
                raise RuntimeError('Sources changed during bake. Run preparation again.')
            if inspect:
                for name in ('lots.csv', 'editor.html'):
                    os.replace(work / name, cache / name)
                print(f"Open {cache / 'editor.html'} to edit {inspect}. Inventory in {cache / 'lots.csv'}")
                return False
            (work / stamp.name).write_text(f'{source} {digest(output)} {digest(work / report.name)}\n')
            os.replace(output, target)
            os.replace(work / report.name, report)
            os.replace(work / stamp.name, stamp)
        return True


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inspect', metavar='DISTRICT', help='Export a local map editor and lot inventory')
    bake(inspect=parser.parse_args().inspect)
