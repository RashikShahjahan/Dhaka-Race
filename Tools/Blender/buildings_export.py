"""Build Buildings.blend or export edited masters with --from-blend."""
import sys
import bpy
from math import pi
from tempfile import NamedTemporaryFile
from mathutils import Vector
from export import HERE, UE, OUT, build_mesh, write_glb
from models import STREET, glb
from buildings import FAMILIES, course
import architecture as art

SCENE = HERE/'Buildings.blend'


def masters():
    for name in STREET[:16]:
        yield 'Base_'+name, art.ground(name)
    yield 'Slab', art.slab()
    for name in ('Return','Curtain','Clerestory'):
        yield name, art.bay(name)
    for name in FAMILIES:
        yield name+'FloorBay', art.bay(name)
        yield name+'Roof', art.roof(name)


def collection(name):
    group = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(group)
    return group


def shop_material(obj):
    # Pack the same lettering as Unreal for Blender material preview and
    # renders. Do not duplicate those images in the module exports.
    name = obj.name.removeprefix('Base_')
    with NamedTemporaryFile(suffix='.png') as file:
        file.write(glb(UE/'Data/City/Models'/(name+'.glb'))[6])
        file.flush()
        image = bpy.data.images.load(file.name)
        image.name = name
        image.pack()
        image.filepath = '//'+name+'.png'
    mat = bpy.data.materials['Paint'].copy()
    mat.name = name
    tree = mat.node_tree
    def node(kind, x, y):
        item = tree.nodes.new('ShaderNode'+kind)
        item.location = (x,y)
        return item
    coords = node('TexCoord',-1190,380)
    split = node('SeparateXYZ',-965,380)
    test = node('Math',-720,380)
    test.operation = 'GREATER_THAN'
    test.inputs[1].default_value = 0
    tex = node('TexImage',-720,150)
    tex.image = image
    mix = node('MixRGB',-225,370)
    paint = next(n for n in tree.nodes if n.type == 'VERTEX_COLOR')
    paint.location = (-460,425)
    for src, dst in [(coords.outputs['UV'],split.inputs[0]),(split.outputs[0],test.inputs[0]),
                     (test.outputs[0],mix.inputs[0]),(paint.outputs[0],mix.inputs[1]),
                     (tex.outputs[0],mix.inputs[2]),(mix.outputs[0],tree.nodes['Principled BSDF'].inputs[0])]:
        tree.links.new(src,dst)
    obj.data.materials[0] = mat


def presentation():
    scene = bpy.context.scene
    group = collection('Presentation')
    def add(data,location):
        obj = bpy.data.objects.new(data.name,data)
        group.objects.link(obj)
        obj.location = location
        return obj
    camera = bpy.data.cameras.new('Street blocks')
    camera.type = 'ORTHO'
    camera.ortho_scale = 126
    camera.clip_end = 500
    direction = Vector((.34,-1,.66))
    scene.camera = add(camera,Vector((0,20,12))+direction*144)
    scene.camera.rotation_euler = direction.to_track_quat('Z','Y').to_euler()
    sun = bpy.data.lights.new('Afternoon', 'SUN')
    sun.energy = 3.5
    sun.angle = .15
    add(sun,(0,0,65)).rotation_euler = Vector((-.65,-1,1.35)).to_track_quat('Z','Y').to_euler()
    scene.world = bpy.data.worlds.new('Skylight')
    scene.world.color = (.62,.71,.85)
    floor = bpy.data.meshes.new('Ground')
    floor.from_pydata([(-300,-300,0),(300,-300,0),(300,300,0),(-300,300,0)],[],[(0,1,2,3)])
    add(floor,(0,0,-.01)).hide_set(True)
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1800,1120
    scene.view_settings.look = 'AgX - Medium High Contrast'


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mat = bpy.data.materials.new('Paint')
    mat.use_nodes = True
    node = mat.node_tree.nodes.new('ShaderNodeVertexColor')
    node.layer_name = 'Paint'
    mat.node_tree.links.new(node.outputs[0],mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    library = collection('Modules')
    for index,(name, part) in enumerate(masters()):
        bpy.ops.object.select_all(action='DESELECT')
        obj = build_mesh(name,[part.arrays()])
        write_glb(obj)
        if name.startswith("Base_"):
            shop_material(obj)
        obj.location = ((index%8-4)*18,55+index//8*18,0)
        library.objects.link(obj)
        bpy.context.scene.collection.objects.unlink(obj)
        obj.asset_mark()

    # Linked mesh data, so editing any bay updates all its examples.
    samples = [('Wharf',2,3), ('Gallery',0,4), ('Courtyard',4,2), ('Arcade',6,3), ('Works',13,3),
               ('Frame',5,5), ('Garden',12,6), ('Fin',11,9), ('Commercial',7,7), ('Terrace',10,6)]
    for i,(family, model, floors) in enumerate(samples):
        group = collection(family)
        def link(name, y, x=0, z=0, turn=0, scale=1):
            obj = bpy.data.objects.new(family+' • '+name,bpy.data.objects[name].data)
            group.objects.link(obj)
            obj.location = ((i%5-2)*20+x, (i//5)*40+z, y)
            obj.rotation_euler.z = turn*pi/2
            obj.scale.x = scale
            return obj
        base = link('Base_'+STREET[model],0)
        h = max(v.co.z for v in base.data.vertices)
        width = 1
        for j in range(floors):
            if j == floors*3//4 and family in ('Commercial','Terrace','Fin','Garden'):
                link('Slab',h+3.2*j-.01)
                width = .8 if family in ('Fin','Garden') else .9
            for name,x,z,turn,scale in course(family,0):
                item = link(name,h+3.2*j,x*width,z*width,turn,scale*width)
                item.scale.y = width
        link(family+'Roof',h+3.2*floors).scale = (width,width,1)
    bpy.ops.object.select_all(action='DESELECT')
    library.hide_viewport = library.hide_render = True
    presentation()
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                view = area.spaces.active
                view.shading.color_type = 'VERTEX'
                view.shading.show_cavity = True
                view.overlay.show_overlays = False
                view.region_3d.view_location = (0,20,12)
                view.region_3d.view_distance = 124
                view.region_3d.view_rotation = Vector((.31,-1,.51)).to_track_quat('Z','Y')
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(SCENE),compress=True)


def edited():
    bpy.ops.wm.open_mainfile(filepath=str(SCENE))
    group = bpy.data.collections['Modules']
    group.hide_viewport = False
    bpy.context.view_layer.update()
    for name,_ in masters():
        obj = group.objects[name]
        bpy.ops.object.select_all(action='DESELECT')
        obj.data.materials[0] = bpy.data.materials['Paint']
        obj.matrix_world.identity()
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.context.view_layer.update()
        write_glb(obj)


if __name__=='__main__':
    OUT.mkdir(exist_ok=True)
    edited() if '--from-blend' in sys.argv else main()
