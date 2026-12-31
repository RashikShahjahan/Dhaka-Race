"""Replace only the named masters, keeping linked instances and display transforms."""
import sys
import bpy
from export import HERE, build_mesh, write_glb
import market


def rebuild(library, replacements, positions=None):
    path = HERE/library
    bpy.ops.wm.open_mainfile(filepath=str(path))
    bpy.context.preferences.filepaths.save_version = 0
    for index,(name, parts) in enumerate(replacements):
        old = bpy.data.objects.get(name)
        bpy.ops.object.select_all(action='DESELECT')
        obj = build_mesh(name+'_new', parts)
        if old is None:
            old = obj
            old.name = name
            old.location = (-6+5*(index%3),17+5*(index//3),0)
            old.scale = (.43,)*3
            if positions:
                old.location = positions[name]
                old.scale = (1,)*3
            elif name == 'CycleRiver':
                old.location = (-3,-3.5,0)
                old.scale = (3.6,)*3
            elif name == 'Launch':
                old.location = (0,8,0)
                old.scale = (.23,)*3
            bpy.context.view_layer.update()
        else:
            old.data.user_remap(obj.data)
            bpy.data.objects.remove(obj, do_unlink=True)
        old.data.name = name
        saved = old.matrix_world.copy()
        old.matrix_world.identity()
        old.select_set(True)
        bpy.context.view_layer.objects.active = old
        bpy.context.view_layer.update()
        write_glb(old)
        old.matrix_world = saved
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)


if __name__ == '__main__':
    if '--trees' in sys.argv:
        rebuild('Dhaka.blend', ((name+str(i), [fn(i).arrays()]) for i in range(3)
                                for name,fn in [('RainTree',market.rain_tree),('Palm',market.palm)]))
    if '--botany' in sys.argv:
        import botany
        rebuild('Dhaka.blend', botany.variants())
    if '--rickshaws' in sys.argv:
        import rickshaws
        rebuild('Dhaka.blend', rickshaws.masters())
    if '--fleet' in sys.argv:
        import fleet
        rebuild('Vehicles.blend', fleet.masters())

    if '--furniture' in sys.argv:
        import furniture
        pieces = list(furniture.pieces())
        rebuild('Dhaka.blend', ((name,[model.arrays()]) for name,model,_ in pieces),
                {name:pos for name,_,pos in pieces})
