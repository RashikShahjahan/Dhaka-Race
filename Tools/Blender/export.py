"""Build a native Blender library and export its assets with Blender 4.5's glTF exporter."""
import gzip
from pathlib import Path
import sys

import bpy
import numpy as np

HERE = Path(__file__).resolve().parent
UE = HERE.parents[1] / 'Unreal'
sys.path[:0] = [str(HERE), str(UE)]
from models import JOINTS, STRIDES, number, read
from transit import motor_axle
import market

ART = UE/'Data/Art'
OUT = ART/'Blender'
PARENTS = [-1,0,1,2,1,1,4,5,6,7,0,0,10,11,12,13]
BIND = [(0,.925,0),(0,1.04,0),(0,1.48,0),(0,1.614,-.107),
        *[(s*x,y,z) for x,y,z in ((.187,1.394,0),(.187,1.082,.013),(.187,.824,-.014),
                                  (.093,.925,0),(.093,.51,-.013),(.093,.089,0)) for s in (-1,1)]]


def build_mesh(name, parts, person=False):
    verts, normals, faces, colors, uv, weights = [], [], [], [], [], []
    start = 0
    for xyz, n, rgb, coords, dye, tris, _, skin in parts:
        points = np.frombuffer(xyz,'<f4').reshape(-1,3)
        verts.append(points[:,[0,2,1]])
        normals.append(np.frombuffer(n,'<f4').reshape(-1,3)[:,[0,2,1]])
        faces.append(start+np.frombuffer(tris,'<u4').reshape(-1,3)[:,::-1])
        colors.append(np.frombuffer(rgb,'u1').reshape(-1,4))
        coords = dye if person else coords
        uv.append(np.frombuffer(coords,'<f4').reshape(-1,2) if coords else
                  np.tile((0,0) if person else (-2,0),(len(points),1)))
        if skin:
            weights.extend(np.frombuffer(skin,'<u2').reshape(-1,4))
        elif person:
            for _,y,_ in points:
                spine = round(max(0,min(1,(y-.94)/.17))*2047)
                weights.append((2047-spine,2048+spine))
        start += len(points)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(np.concatenate(verts).tolist(),[],np.concatenate(faces).tolist())
    mesh.update()
    mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),bool))
    mesh.normals_split_custom_set_from_vertices(np.concatenate(normals).tolist())
    loops = np.empty(len(mesh.loops),np.int32)
    mesh.loops.foreach_get('vertex_index',loops)
    mesh.uv_layers.new(name='Dye' if person else 'Print').data.foreach_set(
        'uv',np.concatenate(uv)[loops].astype('f').ravel())
    rgba = np.concatenate(colors).astype('f')/255
    # Opaque GLBs. Store the game shader's integer finish separately from opacity.
    mesh.attributes.new('_finish','FLOAT','POINT').data.foreach_set('value',(rgba[:,3]*255).copy())
    rgba[:,3] = 1
    rgba = np.where(rgba<.04045,rgba/12.92,((rgba+.055)/1.055)**2.4)
    mesh.color_attributes.new(name='Paint',type='FLOAT_COLOR',domain='POINT').data.foreach_set('color',rgba.ravel())
    mesh.materials.append(bpy.data.materials['Paint'])
    obj = bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    if weights:
        rig(obj,weights)
    return obj


def rig(obj, weights):
    arm = bpy.data.armatures.new(obj.name+' skeleton')
    actor = bpy.data.objects.new(arm.name,arm)
    bpy.context.collection.objects.link(actor)
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    bpy.ops.object.mode_set(mode='EDIT')
    root = arm.edit_bones.new('root')
    root.tail = (0,0,.2)
    for i,(x,y,z) in enumerate(BIND):
        bone = arm.edit_bones.new(JOINTS[i])
        bone.parent = root if i==0 else arm.edit_bones[JOINTS[PARENTS[i]]]
        bone.head = (x,z,y)
        if i in (4,5,6,7,10,11,12,13):
            tx,ty,tz = BIND[i+2]
            bone.tail = (tx,tz,ty)
        else:
            bone.tail = (x,z,y+.1)
    bpy.ops.object.mode_set(mode='OBJECT')
    groups = [obj.vertex_groups.new(name=j) for j in JOINTS]
    for i,row in enumerate(weights):
        for value in row:
            if value & 2047:
                groups[value>>11].add([i],(value&2047)/2047,'REPLACE')
    obj.parent = actor
    obj.modifiers.new('Skin','ARMATURE').object = actor


def people():
    with gzip.open(ART/'Studio.gz') as stream:
        while model := number(stream):
            read(stream,number(stream))
            arrays = [read(stream,number(stream)*stride) for stride in STRIDES]
            if model in (50,51):
                yield arrays
            if model == 51:
                return


def write_glb(obj):
    name = obj.name
    person = obj.parent is not None and obj.parent.type == 'ARMATURE'
    result = bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')),use_selection=True,
        export_format='GLB',export_yup=True,export_attributes=True,export_animations=False,
        export_vertex_color='ACTIVE',export_materials='EXPORT',export_skins=person)
    if 'FINISHED' not in result:
        raise RuntimeError(name)


def from_library(library):
    # Strip display transforms in memory only. Do not overwrite an edited scene.
    bpy.ops.wm.open_mainfile(filepath=str(HERE/library))
    for obj in list(bpy.context.scene.objects):
        if obj.type != 'MESH' or not (OUT/(obj.name+'.glb')).exists():
            continue
        bpy.ops.object.select_all(action='DESELECT')
        root = obj.parent or obj
        root.matrix_world.identity()
        root.select_set(True)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = root
        bpy.context.view_layer.update()
        write_glb(obj)


def export(name, model, position, scale=1, person=False):
    bpy.ops.object.select_all(action='DESELECT')
    parts = model if isinstance(model,tuple) else (model,)
    obj = build_mesh(name,[p.arrays() if hasattr(p,'arrays') else p for p in parts],person)
    write_glb(obj)
    # Move the display copy only. All GLBs use identity nodes and local pivots.
    root = obj.parent or obj
    root.location = position
    root.scale = (scale,)*3


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    OUT.mkdir(exist_ok=True)
    mat = bpy.data.materials.new('Paint')
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    color = nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Paint'
    color.location = (-440,310)
    mat.node_tree.links.new(color.outputs[0],nodes['Principled BSDF'].inputs['Base Color'])
    for name,part in [('Cycle',market.rickshaw()),('FrontWheel',market.wheelset(True)),
                      ('RearWheels',market.wheelset(False))]:
        export(name,part,(-3,0,0),3.6)
    export('CNG',market.auto(),(-5,0,0),4)
    for front in (False,True):
        axle = motor_axle(front)
        export('CNGFront' if front else 'CNGRear',(axle,),(-5,0,0),4)
    export('GalleryBay',market.gallery(),(0,3,3.05))
    export('SunScreen',market.sun_screen(),(-3,3,3.05))
    export('BrickScreen',market.brick_screen(),(3,3,3.05))
    export('ShopBay',market.shop(),(0,3,0))
    export('TradeSign',market.signboard(),(0,2.826,2.69))
    export('ChaCart',market.cart(),(0,0,0))
    export('TeaTable',market.table(),(2.5,0,0))
    for i,body in enumerate(people()):
        export('Vendor'+str(i),(body,market.apron(i)),(2.1+i,2,0),person=True)
    for level in range(3):
        export('RainTree'+str(level),market.rain_tree(level),(-6+level*5,7,0),.43)
        export('Palm'+str(level),market.palm(level),(-6+level*5,12,0),.43)
    bpy.ops.object.select_all(action='DESELECT')
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                area.spaces.active.shading.color_type = 'VERTEX'
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Dhaka.blend'),compress=True)


if __name__ == '__main__':
    if "--from-blend" in sys.argv:
        from_library('Dhaka.blend')
    elif "--vehicles" in sys.argv:
        from_library('Vehicles.blend')
    else:
        main()
