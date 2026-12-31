"""Build the opaque street material and its tileable noise lookup in Unreal Editor."""
import math
from pathlib import Path
import random
import struct

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = '/Game/Dhaka'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary


def noise_table(path):
    # One repeating lookup for aggregate, clouds of dust and fracture lines.
    # All three fields wrap, including the branches of each crack.
    rng = random.Random(1924)
    n = 512
    pixels = bytearray(n*n*3)
    fields = [[rng.uniform(-1, 1) for _ in range(k*k)] for k in (8, 16, 32, 64, 128)]

    def sample(grid, k, x, y):
        a, b = x*k/n, y*k/n
        i, j = int(a), int(b)
        u, v = a-i, b-j
        u, v = u*u*(3-2*u), v*v*(3-2*v)
        def row(t):
            return grid[t*k+i]*(1-u) + grid[t*k+(i+1)%k]*u
        return row(j)*(1-v) + row((j+1)%k)*v

    for y in range(n):
        for x in range(n):
            i = (x+y*n)*3
            f = sum(sample(g, 8 << j, x, y)*(.63**j) for j, g in enumerate(fields))
            pixels[i+1] = max(0, min(255, round(128+77*f)))
            pixels[i+2] = max(0, min(255, round(rng.gauss(136, 47))))

    def fracture(x, y, angle, length, radius):
        for _ in range(length):
            angle += rng.uniform(-.32, .32)
            if radius > 1 and rng.random() < .026:
                fracture(x, y, angle+rng.choice((-1, 1)), rng.randrange(15, 65), .76)
            x += math.cos(angle)
            y += math.sin(angle)
            for j in range(math.floor(y)-1, math.floor(y)+3):
                for i in range(math.floor(x)-1, math.floor(x)+3):
                    d = math.hypot(x-i, y-j)
                    k = ((j % n)*n + i % n)*3
                    pixels[k] = max(pixels[k], min(255, round(240*(radius+.42-d))))
    for _ in range(23):
        fracture(rng.randrange(n), rng.randrange(n), rng.random()*math.tau, rng.randrange(65, 210), 1.22)
    path.write_bytes(struct.pack('<BBB9xHHBB', 0, 0, 2, n, n, 24, 32) + pixels)


noise = assets.load_asset(folder+'/T_RoadNoise') if assets.does_asset_exist(folder+'/T_RoadNoise') else None
if not noise:
    source = root/'Saved'/'T_RoadNoise.tga'
    noise_table(source)
    task = u.AssetImportTask()
    for key, value in dict(filename=str(source), destination_path=folder, automated=True, save=True).items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    noise = assets.load_asset(folder+'/T_RoadNoise')
    if not noise:
        raise RuntimeError('Cannot import road data')

path = folder+'/M_Road'
if assets.does_asset_exist(path):
    material = assets.load_asset(path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Road', folder, u.Material, u.MaterialFactoryNew())


def node(cls, x, y, **props):
    obj = edit.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


sources = dict(
    StreetUV=node(u.MaterialExpressionTextureCoordinate, -1100, -370),
    Dimensions=node(u.MaterialExpressionTextureCoordinate, -1100, -160, coordinate_index=1),
    Info=node(u.MaterialExpressionVertexColor, -1100, 40),
    PositionCM=node(u.MaterialExpressionWorldPosition, -1100, 270),
    NoiseMap=node(u.MaterialExpressionTextureObject, -1100, 480, texture=noise),
    Weather=node(u.MaterialExpressionVectorParameter, -1100, 650, parameter_name='Weather'),
    Wind=node(u.MaterialExpressionVectorParameter, -1100, 2300, parameter_name='Wind'),
    Eye=node(u.MaterialExpressionCameraVectorWS, -1100, 810),
    Night=node(u.MaterialExpressionScalarParameter, -1100, 990, parameter_name='Night'),
    FlowTime=node(u.MaterialExpressionScalarParameter, -1100, 1150, parameter_name='FlowTime'),
    MirrorEnabled=node(u.MaterialExpressionScalarParameter, -1100, 1320, parameter_name='MirrorEnabled'),
    MirrorMap=node(u.MaterialExpressionTextureObjectParameter, -1100, 1500, parameter_name='MirrorMap',
                   texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')),
    ScreenUV=node(u.MaterialExpressionScreenPosition, -1100, 1690),
    ContactMap=node(u.MaterialExpressionTextureObjectParameter, -1100, 1880, parameter_name='ContactMap',
                    texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')),
    ContactFrame=node(u.MaterialExpressionVectorParameter, -1100, 2070, parameter_name='ContactFrame'))
sources['District'] = sources['Info']
inputs = []
for name in sources:
    pin = u.CustomInput()
    pin.set_editor_property('input_name', name)
    inputs.append(pin)
outputs = []
types = u.CustomMaterialOutputType
for name, kind in [('RoadRoughness', types.CMOT_FLOAT1), ('RoadNormal', types.CMOT_FLOAT3),
                   ('Reflection', types.CMOT_FLOAT3)]:
    pin = u.CustomOutput()
    pin.set_editor_property('output_name', name)
    pin.set_editor_property('output_type', kind)
    outputs.append(pin)
expr = node(u.MaterialExpressionCustom, -495, -150, code=(root/'Water.ush').read_text() + (root/'Road.ush').read_text(),
            description='Street finish', output_type=types.CMOT_FLOAT3, inputs=inputs,
            additional_outputs=outputs)
for name, src in sources.items():
    output = {'District': 'A', 'ScreenUV': 'ViewportUV'}.get(name, '')
    if not edit.connect_material_expressions(src, output, expr, name):
        raise RuntimeError('Cannot connect '+name)
for name, prop in [('', 'BASE_COLOR'), ('RoadRoughness', 'ROUGHNESS'), ('RoadNormal', 'NORMAL'),
                   ('Reflection', 'EMISSIVE_COLOR')]:
    if not edit.connect_material_property(expr, name, getattr(u.MaterialProperty, 'MP_'+prop)):
        raise RuntimeError('Cannot connect '+prop)
edit.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError('Cannot save '+path)
u.log('Dhaka road material built')
