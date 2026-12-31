"""District rules for the offline baker. Geometry and gameplay IDs stay in the base layout."""
import buildings
import entrances
import market
import csv
import hashlib
import json
import math
from pathlib import Path
import struct

from models import STREET, number, read

SITE = struct.Struct('<6fi')
MODELS = STREET + ['rickshaw', 'wires']
GROUP = ['buildings'] * 16 + ['trees', 'trees', 'stalls', 'lamps', 'rickshaws', 'wires']
# City map coordinates are metres. The native scene compresses horizontal distances.
UNITS = .08
LIMITS = {'x': [-14720, 17279.99], 'z': [-13920, 18079.99], 'yaw': [-360, 360],
          'width': [.1, 100], 'depth': [.1, 100], 'height': [.1, 250]}
RULES = {'architecture', 'buildings', 'height', 'palms', 'keep', 'footprint', 'facadeMix'}
DEFAULTS = {'height': [1, 1], 'palms': 1/6, 'keep': {}}


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f'Duplicate world key {key!r}')
        result[key] = value
    return result


def fields(data, allowed, label):
    if not isinstance(data, dict) or data.keys() - allowed:
        raise ValueError(f'{label}: expected an object with fields from {sorted(allowed)}')


def bounded(value, low, high, label):
    if type(value) not in (int, float) or not low <= value <= high:
        raise ValueError(f'{label}: expected a number from {low} to {high}')


def validate(rule, label):
    mix = rule.get('facadeMix', {})
    fields(mix, set(buildings.FACADES), label + ' facadeMix')
    for facade, rate in mix.items():
        bounded(rate, 0, 1, label + ' facadeMix ' + facade)
    if math.fsum(mix.values()) > 1:
        raise ValueError(f'{label}: facadeMix rates must sum to at most 1')
    if 'architecture' in rule:
        pair = rule['architecture']
        if (not isinstance(pair, list) or len(pair) != 2 or
                any(not isinstance(k, str) or k not in buildings.FAMILIES for k in pair)):
            raise ValueError(f'{label}: architecture needs two building families')
    palette = rule.get('buildings')
    if 'buildings' in rule:
        if not isinstance(palette, list) or not palette or any(m not in STREET[:16] for m in palette):
            raise ValueError(f'{label}: buildings must list existing building models')
    if 'height' in rule:
        limits = rule['height']
        if not isinstance(limits, list) or len(limits) != 2:
            raise ValueError(f'{label}: height requires two multipliers')
        bounded(limits[0], .5, 2, label + ' minimum height')
        bounded(limits[1], limits[0], 2, label + ' maximum height')
    if 'footprint' in rule:
        limits = rule['footprint']
        if not isinstance(limits, list) or len(limits) != 2:
            raise ValueError(f'{label}: footprint requires minimum width and depth factors')
        for value in limits:
            bounded(value, .6, 1, label + ' footprint')
    if 'palms' in rule:
        bounded(rule['palms'], 0, 1, label + ' palms')
    fields(rule.get('keep', {}), set(GROUP), label + ' keep')
    for group, rate in rule.get('keep', {}).items():
        bounded(rate, 0, 1, label + ' keep ' + group)


def settings(world, places):
    fields(world, {'seed', 'profiles', 'districts'}, 'world')
    seed = world.get('seed')
    if type(seed) is not int or not 0 <= seed < 2**32:
        raise ValueError('world seed must be an unsigned 32-bit integer')
    profiles = world.get('profiles')
    if not isinstance(profiles, dict):
        raise ValueError('Expected world profiles')
    for name, profile in profiles.items():
        fields(profile, RULES, name)
        validate(profile, name)
        if 'buildings' not in profile:
            raise ValueError(f'{name}: missing buildings')
    districts = [p for p in places if p['kind'] == 'district']
    names = {p['name'] for p in districts}
    if len(names) != len(districts):
        raise ValueError('Duplicate district name')
    overrides = world.get('districts', {})
    if not isinstance(overrides, dict) or overrides.keys() - names:
        raise ValueError('Unknown district in world.json. Use names from places.json')
    result = {}
    for place in districts:
        name = place['name']
        edit = overrides.get(name, {})
        fields(edit, RULES | {'profile', 'lots', 'placements', 'apartmentStreets', 'marketLinks'}, name)
        validate(edit, name)
        if type(edit.get('apartmentStreets', False)) is not bool:
            raise ValueError(f'{name}: apartmentStreets must be boolean')
        if 'marketLinks' in edit:
            links = edit['marketLinks']
            if (edit.get('apartmentStreets') or not isinstance(links, list) or not links or
                    any(not isinstance(link, list) or len(link) != 4 or
                        any(type(n) is not int for n in link) for link in links)):
                raise ValueError(f'{name}: expected market links with two map endpoints each')
        style = edit.get('profile', place['style'])
        if not isinstance(style, str) or style not in profiles:
            raise ValueError(f'{name}: unknown profile {style!r}')
        profile = profiles[style]
        if not isinstance(edit.get('lots', {}), dict):
            raise ValueError(f'{name}: lots must be keyed by lot ID')
        placements = edit.get('placements', [])
        if not isinstance(placements, list):
            raise ValueError(f'{name}: placements must be a list')
        for index, item in enumerate(placements):
            label = f'{name} placement {index + 1}'
            fields(item, {'model', *LIMITS}, label)
            if item.get('model') not in MODELS:
                raise ValueError(f'{label}: unknown model')
            for key, limits in LIMITS.items():
                if key in item or key in ('x', 'z'):
                    bounded(item.get(key), *limits, label + ' ' + key)
            # World.cpp renders these two meshes with fixed cross sections.
            if item['model'] in ('rickshaw', 'wires'):
                fixed = {'width', 'height', 'depth'} if item['model'] == 'rickshaw' else {'width', 'height'}
                if fixed.intersection(item):
                    raise ValueError(f'{label}: unsupported size for {item["model"]}')
        result[name] = {**DEFAULTS, **profile, 'profile': style, **edit, 'seed': seed,
                        'keep': {**profile.get('keep', {}), **edit.get('keep', {})}}
    return result


def model_dimensions(sizes):
    """Match layout.cpp's street models, parked rickshaw and overhead wire span."""
    result = {}
    for i, model in enumerate(STREET, 1):
        w, h, d = sizes[i]
        if i <= 16:
            w, d = 1.8, 1.75
        result[model] = (w, h, d)
    result['rickshaw'] = tuple(v * .195 / .27 for v in (.41, .606, .85))
    result['wires'] = (.34, 1.67, 6)
    return {model: dict(zip(('width', 'height', 'depth'), [v / UNITS for v in dims]))
            for model, dims in result.items()}


def placed_sites(name, rule, defaults, spawns):
    result = bytearray()
    for index, item in enumerate(rule.get('placements', [])):
        model = item['model']
        dims = {**defaults[model], **item}
        x, z, yaw = item['x'], item['z'], item.get('yaw', 0)
        w, h, d = dims['width'], dims['height'], dims['depth']
        model_id = MODELS.index(model) + 1
        if model_id <= 16 or model in ('stall', 'rickshaw'):
            # Pad the rotated collision footprint by a metre for the player.
            c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
            for px, pz in spawns:
                dx, dz = px - x, pz - z
                if abs(dx*c + dz*s) < w/2 + 1 and abs(dz*c - dx*s) < d/2 + 1:
                    raise ValueError(f'{name} placement {index + 1} blocks a spawn at {px:.1f}, {pz:.1f}')
        result.extend(SITE.pack(x*UNITS, z*UNITS, yaw, w*UNITS, h*UNITS, d*UNITS, model_id))
    return bytes(result)


def generate(name, rule, parcels, sizes, rows=None):
    """Choose independently per lot so edits never advance another lot's random stream."""
    palette = [STREET.index(model) + 1 for model in rule['buildings']]
    lo, hi = rule['height']
    keep = rule['keep']
    edits = dict(rule.get('lots', {}))
    prefix = struct.pack('<I', rule['seed']) + name.encode()
    result = bytearray()
    seen = set()
    for x, z, yaw, w, h, d, model in SITE.iter_unpack(parcels):
        group = GROUP[model - 1]
        # Position, direction and kind survive reordering, restyling and thinning.
        identity = struct.pack('<3f', x, z, yaw) + group.encode()
        lot = hashlib.blake2b(identity, digest_size=8).hexdigest()
        if lot in seen:
            raise ValueError(f'{name}: duplicate lot {lot}')
        seen.add(lot)
        random = hashlib.blake2b(prefix + identity, digest_size=12).digest()
        choice, scale, inclusion = struct.unpack('<3I', random)
        enabled = inclusion < keep.get(group, 1) * 2**32
        if model <= 16:
            # Shrink inside the reserved parcel, preserving the shop address,
            # lot hash, spawn clearance and the original model/height draws.
            if 'footprint' in rule:
                a, b = rule['footprint']
                w *= 1 - (1-a) * (inclusion & 65535) / 65535
                d *= 1 - (1-b) * (inclusion >> 16) / 65535
            model = palette[choice % len(palette)]
            h = sizes[model][1] * (lo + (hi - lo) * scale / 2**32)
        elif model in (17, 18):
            palm = choice < rule['palms'] * 2**32
            if palm != (model == 18):
                w = d = h * (.53 if palm else .69 + .4 * scale / 2**32)
                model = 18 if palm else 17
        if rows is not None:
            # Export the underlying choices so the editor can reset a pinned lot.
            rows.append((lot, round(x / UNITS, 2), round(z / UNITS, 2), group, MODELS[model - 1],
                         round(yaw, 2), round(w / UNITS, 2), round(d / UNITS, 2), enabled))
        if lot in edits:
            edit = edits.pop(lot)
            label = f'{name} lot {lot}'
            fields(edit, {'enabled', 'model', 'height', 'widthScale', 'facade', 'entrance', 'street', 'market'}, label)
            if 'market' in edit and (not rule.get('marketLinks') or not 1 <= model <= 4 or
                                     edit['market'] not in market.STYLES):
                raise ValueError(f'{label}: invalid market frontage')
            if 'street' in edit or 'entrance' in edit:
                if not rule.get('apartmentStreets') or model > 16 or edit.get('entrance') not in (*entrances.STYLES, 'shop'):
                    raise ValueError(f'{label}: expected an apartment entrance or shop')
            if 'facade' in edit and (model > 16 or edit['facade'] not in buildings.OPTIONS):
                raise ValueError(f'{label}: expected a building facade from {buildings.OPTIONS}')
            enabled = edit.get('enabled', True)
            if type(enabled) is not bool:
                raise ValueError(f'{label}: expected a boolean for enabled')
            if 'model' in edit:
                if edit['model'] not in MODELS or GROUP[MODELS.index(edit['model'])] != group:
                    raise ValueError(f'{label}: expected a model in {group}')
                new = MODELS.index(edit['model']) + 1
                if new <= 16:
                    h = sizes[new][1]
                elif model != new:
                    w = d = h * (.53 if new == 18 else .89)
                model = new
            if 'height' in edit:
                if model > 16:
                    raise ValueError(f'{label}: height is only valid for buildings')
                bounded(edit['height'], .5, 2, label + ' height')
                h = sizes[model][1] * edit['height']
            if 'widthScale' in edit:
                if model > 16:
                    raise ValueError(f'{label}: widthScale is only valid for buildings')
                bounded(edit['widthScale'], .6, 1, label + ' widthScale')
                w *= edit['widthScale']
        if enabled:
            result.extend(SITE.pack(x, z, yaw, w, h, d, model))
    if edits and rows is None:
        raise ValueError(f'{name}: unknown lot {next(iter(edits))}. Check the district inventory.')
    return bytes(result)


def groups(layout, rules):
    for name, rule in rules.items():
        count = number(layout)
        if count > 2000000:
            raise ValueError('Invalid district size')
        yield name, rule, read(layout, SITE.size * count)


def scenery(layout, rules, sizes, cached, spawns, graph):
    dimensions = list(struct.iter_unpack('<3f', sizes[4:]))
    defaults = model_dimensions(dimensions)
    sites = bytearray()
    rebuilt = []
    summary = {}
    architecture = bytearray()
    for i, (name, rule, parcels) in enumerate(groups(layout, rules)):
        # Check spawn clearance even on cache hits after a shared layout change.
        manual = placed_sites(name, rule, defaults, spawns)
        key = json.dumps([name, rule], sort_keys=True).encode()

        def make():
            rebuilt.append(name)
            return generate(name, rule, parcels, dimensions) + manual
        data = cached(f'district-{i}', [key, sizes, parcels], make)
        plans = buildings.plans(name, rule, SITE.iter_unpack(data))
        records = entrances.street_sides(SITE.iter_unpack(data), plans, rule, graph) if rule.get('apartmentStreets') else []
        if 'marketLinks' in rule:
            records = market.plan(SITE.iter_unpack(data), plans, rule, graph)
        architecture.extend(plans)
        summary[name] = dict(architecture=buildings.district(name, rule), facades=buildings.facade_counts(plans),
                             buildings_sha256=hashlib.sha256(plans).hexdigest(), profile=rule['profile'],
                             lots=len(parcels) // SITE.size, sites=len(data) // SITE.size,
                             placements=len(manual) // SITE.size, sha256=hashlib.sha256(data).hexdigest())
        if records:
            summary[name]['market' if 'marketLinks' in rule else 'entrances'] = records
        sites.extend(data)
    if not 0 < len(sites) // SITE.size <= 2000000:
        raise ValueError('Invalid site count')
    print(f'Generated {len(rebuilt)}/{len(rules)} districts, {len(sites) // SITE.size} sites' +
          (' (' + ', '.join(rebuilt) + ')' if 0 < len(rebuilt) < 10 else ''), flush=True)
    return sites, summary, architecture


def export(work, district, config, rules, layout, sizes, nodes, edges, spawns, places):
    dimensions = list(struct.iter_unpack('<3f', sizes[4:]))
    rows = []
    for name, rule, parcels in groups(layout, rules):
        if name == district:
            generate(name, rule, parcels, dimensions, rows)
            break
    manual = rules[district].get('placements', [])
    if not rows and not manual:
        raise ValueError(f'No lots in {district}')
    with (work / 'lots.csv').open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(['lot', 'x_m', 'z_m', 'group', 'base_model', 'yaw', 'width_m', 'depth_m', 'base_enabled'])
        writer.writerows(rows)

    # Include only road links intersecting the inventory bounds. The editor is
    # self contained, including on machines without an installed Python server.
    xs, zs = [r[1] for r in rows], [r[2] for r in rows]
    xs.extend(item['x'] for item in manual)
    zs.extend(item['z'] for item in manual)
    left, top, right, bottom = min(xs)-50, min(zs)-50, max(xs)+50, max(zs)+50
    points = list(struct.iter_unpack('<ff', nodes))
    roads = []
    for a, b, flags in struct.iter_unpack('<III', edges):
        x, z = points[a]
        u, v = points[b]
        if max(x, u) >= left and min(x, u) <= right and max(z, v) >= top and min(z, v) <= bottom:
            roads.append([round(x), round(z), round(u), round(v), flags & 7])
    anchors = [[p['name'], p['x'], p['z']] for p in places if p['kind'] == 'district']
    data = dict(anchors=anchors, config=config, district=district, lots=rows, roads=roads, models=MODELS,
                facades=buildings.OPTIONS,
                defaults=model_dimensions(dimensions), limits=LIMITS, spawns=spawns,
                groups=GROUP, bounds=[left, top, right, bottom])
    template = Path(__file__).with_name('world.html').read_text()
    payload = json.dumps(data, separators=(',', ':')).replace('<', r'\u003c')
    (work / 'editor.html').write_text(template.replace('/*WORLD_DATA*/', payload))
