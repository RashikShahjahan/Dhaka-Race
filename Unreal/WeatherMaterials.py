"""Author the unlit cloud and precipitation materials."""
from pathlib import Path
import runpy

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
folder = '/Game/Dhaka'


def material(name):
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        result = assets.load_asset(path)
        edit.delete_all_material_expressions(result)
    else:
        result = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    result.set_editor_property('two_sided', True)
    result.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    result.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    return result


def node(cls, y=0, **params):
    result = edit.create_material_expression(current, cls, -900, y)
    for key, value in params.items():
        result.set_editor_property(key, value)
    return result


def property_pin(expression, pin, prop):
    if not edit.connect_material_property(expression, pin, getattr(u.MaterialProperty, 'MP_' + prop)):
        raise RuntimeError('Cannot connect ' + prop)


def save():
    edit.recompile_material(current)
    if not assets.save_loaded_asset(current, False):
        raise RuntimeError('Cannot save ' + current.get_name())


# The particle graph is independent of the sky shaders.
if not assets.does_asset_exist(folder + '/M_WeatherParticles'):
    current = material('M_WeatherParticles')
    vertex = node(u.MaterialExpressionVertexColor)
    exposure = node(u.MaterialExpressionMultiply, 220)
    gain = node(u.MaterialExpressionConstant, 380, r=1.95)
    for source, target in ((vertex, 'A'), (gain, 'B')):
        if not edit.connect_material_expressions(source, '', exposure, target):
            raise RuntimeError('Cannot connect particle colour')
    property_pin(exposure, '', 'EMISSIVE_COLOR')
    property_pin(vertex, 'A', 'OPACITY')
    save()


source = root / 'Saved' / 'T_CloudBanks.tga'
runpy.run_path(str(root / 'CloudBanks.py'))['cloud_banks'](source)
task = u.AssetImportTask()
for key, value in dict(filename=str(source), destination_path=folder, automated=True,
                       replace_existing=True, save=True).items():
    task.set_editor_property(key, value)
tools.import_asset_tasks([task])
banks = assets.load_asset(folder + '/T_CloudBanks')
if not banks:
    raise RuntimeError('Cannot import cloud banks')

current = material('M_WeatherClouds')
# Horizon already includes the fog tint. Applying vertex fog to the
# backdrop again would wash out the entire sky, including the zenith.
current.set_editor_property('use_translucency_vertex_fog', False)
inputs = dict(
    Eye=node(u.MaterialExpressionCameraVectorWS, -1080),
    Horizon=node(u.MaterialExpressionVectorParameter, -900, parameter_name='Horizon'),
    Sun=node(u.MaterialExpressionVectorParameter, -720, parameter_name='Sun'),
    Drift=node(u.MaterialExpressionVectorParameter, -540, parameter_name='Drift'),
    Banks=node(u.MaterialExpressionTextureObject, -360, texture=banks),
    NoiseMap=node(u.MaterialExpressionTextureObject, -180, texture=assets.load_asset(folder + '/T_RoadNoise')))
for i, key in enumerate(('Day', 'Dusk', 'Coverage', 'Rain', 'Storm', 'Mist', 'Flash')):
    inputs[key] = node(u.MaterialExpressionScalarParameter, i * 180, parameter_name=key)
pins = []
for key in inputs:
    pin = u.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
clouds = node(u.MaterialExpressionCustom, inputs=pins, description='Painted sky and drifting banks',
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code=(root / 'Sky.ush').read_text())
for key, source in inputs.items():
    if not edit.connect_material_expressions(source, '', clouds, key):
        raise RuntimeError('Cannot connect cloud ' + key)
property_pin(clouds, '', 'EMISSIVE_COLOR')
property_pin(node(u.MaterialExpressionConstant, 1350, r=1.0), '', 'OPACITY')
save()
