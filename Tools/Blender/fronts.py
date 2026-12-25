"""Render the same shop and balcony details after each city bake."""
import bpy
from mathutils import Vector

from buildings_export import SCENE
from export import UE, build_mesh
from buildings import ROWS, ROOFS
from models import number, read, STRIDES, STREET


def baked_parts():
    # Skip the stage checksums and layout dimensions in bake.py's model cache.
    with (UE / 'Intermediate/Dhaka/models.bin').open('rb') as stream:
        stream.seek(64)
        stream.seek(12 * number(stream), 1)
        while stream.peek(1):
            model = number(stream)
            read(stream, number(stream))  # mesh name
            arrays = [read(stream, stride * number(stream)) for stride in STRIDES]
            if model <= 16 or ROWS[0] <= model < ROWS[1] or ROOFS[0] <= model < ROOFS[1] or 960 <= model <= 983:
                yield model, arrays


def preview():
    meshes = dict(baked_parts())
    bpy.ops.wm.open_mainfile(filepath=str(SCENE))
    scene = bpy.context.scene
    for group in scene.collection.children:
        group.hide_render = group.name != 'Presentation'
    signs = bpy.data.materials['old_0'].copy()
    tex = next(n for n in signs.node_tree.nodes if n.type == 'TEX_IMAGE')
    tex.image = bpy.data.images.load(str(UE / 'Data/Art/Shopfronts.png'))

    def part(model, x, y, z):
        obj = build_mesh(str(model), [meshes[model]])
        if model <= 16:
            obj.data.materials[0] = bpy.data.materials[STREET[model-1]]
        elif 960 <= model < 980:
            obj.data.materials[0] = signs
        obj.location = (x, z, y)
        return obj

    def lot(x, ground, row, floors, front=None, tank=0):
        # Fixed examples with the same sockets as Scene::drawBuilding.
        base = part(ground, x, 0, 0)
        height = max(v.co.z for v in base.data.vertices)
        if front:
            part(front, x, 0, -7.5).scale.z = height/3.65
        for i in range(floors):
            part(row, x, height+3.2*i, 0)
        deck = height+3.2*floors
        part(ROOFS[0]+(row-ROWS[0])//4, x, deck, 0)
        if tank:
            part(983, x+3.9*tank, deck+.22, -3.15)

    lot(-23.6, 6, 742, 4)
    lot(-7.95, 1, 721, 3, 964, -1)
    lot(7.95, 5, 726, 2, 961, 1)
    lot(23.6, 3, 753, 4)
    camera = scene.camera
    scene.world.color = (.73, .81, .98)
    scene.render.resolution_x, scene.render.resolution_y = 1800, 1080
    scene.cycles.samples = 20
    scene.render.image_settings.file_format = 'PNG'
    output = UE.parent / 'build/g4'
    output.mkdir(parents=True, exist_ok=True)

    def shot(label, center, direction, scale):
        axis = Vector(direction)
        camera.location = Vector(center)+axis*110
        camera.rotation_euler = axis.to_track_quat('Z', 'Y').to_euler()
        camera.data.ortho_scale = scale
        scene.render.filepath = str(output / f'{label}.png')
        bpy.ops.render.render(write_still=True)

    shot('street', (0,-6.5,8.65), (.19,-1,.23), 36)
    shot('detail', (-7.9,-8.3,5.4), (-.18,-1,.14), 14.6)


if __name__ == '__main__':
    preview()
