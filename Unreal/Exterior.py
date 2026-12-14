"""Build the instanced exterior material using the road kit's seamless noise."""
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = '/Game/Dhaka'
path = folder + '/M_Exterior'
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
noise = assets.load_asset(folder + '/T_RoadNoise')
if not noise:
    raise RuntimeError('Run RoadMaterial.py first')
if assets.does_asset_exist(path):
    material = assets.load_asset(path)
    edit.delete_all_material_expressions(material)
else:
    tools = u.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset('M_Exterior', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
material.set_editor_property('used_with_instanced_static_meshes', True)


def node(cls, y, **props):
    obj = edit.create_material_expression(material, cls, -1200, y)
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def connect(expr, prop, pin=''):
    if not edit.connect_material_property(expr, pin, getattr(u.MaterialProperty, 'MP_' + prop)):
        raise RuntimeError('Cannot connect ' + prop)


sources = dict(
    Tint=node(u.MaterialExpressionVertexColor, -600),
    Coords=node(u.MaterialExpressionTextureCoordinate, -350),
    PositionCM=node(u.MaterialExpressionWorldPosition, -150),
    Palette=node(u.MaterialExpressionTextureObjectParameter, 40, parameter_name='Paint',
                 texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')),
    NoiseMap=node(u.MaterialExpressionTextureObject, 250, texture=noise),
    Model=node(u.MaterialExpressionScalarParameter, 450, parameter_name='Model', default_value=1.),
    Night=node(u.MaterialExpressionScalarParameter, 630, parameter_name='Night', default_value=0.),
    EyeDir=node(u.MaterialExpressionCameraVectorWS, 820),
    FlowTime=node(u.MaterialExpressionScalarParameter, 980, parameter_name='FlowTime', default_value=0.),
    MirrorEnabled=node(u.MaterialExpressionScalarParameter, 1150, parameter_name='MirrorEnabled', default_value=0.),
    MirrorMap=node(u.MaterialExpressionTextureObjectParameter, 1320, parameter_name='MirrorMap',
                   texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')),
    ScreenUV=node(u.MaterialExpressionScreenPosition, 1540))
sources['Finish'] = sources['Tint']
types = u.CustomMaterialOutputType
outputs = []
for prop, kind in [('ROUGHNESS', types.CMOT_FLOAT1), ('NORMAL', types.CMOT_FLOAT3),
                   ('METALLIC', types.CMOT_FLOAT1), ('EMISSIVE_COLOR', types.CMOT_FLOAT3)]:
    output = u.CustomOutput()
    output.set_editor_property('output_name', 'Out' + prop)
    output.set_editor_property('output_type', kind)
    outputs.append(output)


def shader(y, name, code, pins, kind, extra):
    inputs = []
    for key in pins:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        inputs.append(pin)
    expr = edit.create_material_expression(material, u.MaterialExpressionCustom, -490, y)
    for key, value in dict(code=code, description=name, output_type=kind, inputs=inputs,
                           additional_outputs=extra).items():
        expr.set_editor_property(key, value)
    for key in pins:
        output = {'Finish': 'A', 'ScreenUV': 'ViewportUV'}.get(key, '')
        if not edit.connect_material_expressions(sources[key], output, expr, key):
            raise RuntimeError('Cannot connect ' + key)
    return expr


surface = shader(-300, 'Exterior finishes', (root / 'Exterior.ush').read_text(), sources,
                 types.CMOT_FLOAT3, outputs)
connect(surface, 'BASE_COLOR')
for pin in outputs:
    name = str(pin.get_editor_property('output_name'))
    connect(surface, name[3:], name)
# Keep the shadow/depth pass independent of the surface noise and lighting.
mask = shader(310, 'Atlas cutout', """
    float coverage = Texture2DSample(Palette, PaletteSampler, float2(Coords.x,1-Coords.y)).a;
    return Coords.x < -1 ? 1 : coverage;
""", ['Coords', 'Palette'], types.CMOT_FLOAT1, [])
connect(mask, 'OPACITY_MASK')
edit.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError('Cannot save ' + path)
u.log('Dhaka exterior material built')
