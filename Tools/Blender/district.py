"""Preview a baked neighbourhood as a separate, editable Blender block."""
import argparse
import hashlib
import json
import math
import struct

import bpy
from mathutils import Vector
from buildings_export import SCENE, collection
from export import UE, OUT, build_mesh
from models import STREET, glb
import buildings
import world


def lots(name, limit):
    city = UE/'Data/City'
    cache = UE/'Intermediate/Dhaka'
    places = json.loads((city/'places.json').read_text())['places']
    rules = world.settings(json.loads((city/'world.json').read_text()), places)
    if name not in rules:
        raise ValueError('Choose a district from places.json')
    report = json.loads((cache/'districts.json').read_text())[name]
    data = (cache/f'district-{list(rules).index(name)}.bin').read_bytes()[64:]
    plans = buildings.plans(name, rules[name], world.SITE.iter_unpack(data))
    if (hashlib.sha256(data).hexdigest() != report['sha256'] or
            hashlib.sha256(plans).hexdigest() != report['buildings_sha256']):
        raise ValueError('District cache changed. Run python3 Unreal/bake.py first.')
    anchor = next(p for p in places if p['name']==name and p['kind']=='district')
    x, z = anchor['x']*world.UNITS, anchor['z']*world.UNITS
    sites = [s for s in world.SITE.iter_unpack(data) if s[-1]<=16]
    rows = zip(sites,struct.iter_unpack('4B',plans),strict=True)
    return sorted(rows,key=lambda r: math.hypot(r[0][0]-x,r[0][1]-z))[:limit]


def preview(name, limit):
    rows = lots(name, limit)
    if not rows:
        raise ValueError(f'No building sites in {name}')
    bpy.ops.wm.open_mainfile(filepath=str(SCENE))
    for family in buildings.FAMILIES:
        bpy.data.collections[family].hide_viewport = True
        bpy.data.collections[family].hide_render = True
    group = collection(name)
    # Share the exact batched, recoloured GLB rows that the game instances.
    needed = {buildings.row_id(row, 0, i) for _,(_,row,_,count) in rows for i in range(count)}
    needed.update(buildings.roof_detail(plan[1], 0) for _,plan in rows)
    floors = {}
    for index,label,mesh in buildings.modules(lambda n: glb(OUT/(n+'.glb'),workshop=True)):
        if index in needed:
            obj = build_mesh('Course '+label,[mesh])
            floors[index] = obj.data
            bpy.context.scene.collection.objects.unlink(obj)
    x0, z0 = rows[0][0][:2]
    scene = bpy.context.scene
    bounds = []
    for (x,z,yaw,w,h,d,model),(_,row,crown,count) in rows:
        if row in buildings.SPECIAL_ROWS:
            family = buildings.SPECIAL_ROWS[row][0]
        else:
            family = 'Garden' if row >= buildings.PLANTED else list(buildings.FAMILIES)[row//4]
        root = bpy.data.objects.new(family+' • '+STREET[model-1],None)
        group.objects.link(root)
        root['map_x'], root['map_z'] = x/world.UNITS, z/world.UNITS
        root.location = ((x-x0)/.135,(z0-z)/.135,0)
        root.rotation_euler.z = -math.radians(yaw)
        base = bpy.data.objects['Base_'+STREET[model-1]].data
        roof = bpy.data.objects[list(buildings.FAMILIES)[crown&15]+'Roof'].data
        start = max(v.co.z for v in base.vertices)
        deck = start+count*3.2
        top = deck+max(v.co.z for v in roof.vertices)
        root.scale = (w/15/.135,d/15/.135,h/top/.135)

        def attach(mesh, height, width=1):
            part = bpy.data.objects.new(mesh.name,mesh)
            group.objects.link(part)
            part.parent = root
            part.location.z = height
            part.scale = (width,width,1)
        attach(base,0)
        width = 1
        for i in range(count):
            y = start+3.2*i
            if count>=4 and i==count*3//4 and crown>=16:
                attach(bpy.data.objects['Slab'].data,y-.01)
                width -= .1*(crown>>4)
            attach(floors[buildings.row_id(row, 0, i)],y,width)
        if row != 40:
            attach(roof,deck,width)
        if detail := buildings.roof_detail(row, 0):
            attach(floors[detail],deck if row == 40 else deck+.22,width)
        radius = math.hypot(w,d)/.27
        for dx in (-radius,radius):
            for dy in (-radius,radius):
                for dz in (0,h/.135):
                    bounds.append(root.location+Vector((dx,dy,dz)))
    lo, hi = (Vector([fn(axis) for axis in zip(*bounds)]) for fn in (min,max))
    center = (lo+hi)*.5
    camera = scene.camera
    rotation = camera.rotation_euler.to_quaternion()
    half = [rotation.inverted() @ (p-center) for p in bounds]
    span = max(max(abs(p.x),abs(p.y)*scene.render.resolution_x/scene.render.resolution_y) for p in half)
    camera.data.ortho_scale = span*2.05
    camera.location = center + rotation @ Vector((0,0,3*span))
    camera.data.clip_end = 6*span
    bpy.data.objects['Ground'].scale = (span/60,span/60,1)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                view = area.spaces.active.region_3d
                view.view_location, view.view_distance = center, span*2.2
                area.spaces.active.clip_end = 10*span
    bpy.ops.object.select_all(action='DESELECT')
    output = UE.parent/'build'/('Buildings-'+name.replace('/','-')+'.blend')
    output.parent.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(output),compress=True)
    print(f'{len(rows)} buildings in {output}')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('district')
    parser.add_argument('--count',type=int,default=24)
    args = parser.parse_args()
    preview(args.district,args.count)
