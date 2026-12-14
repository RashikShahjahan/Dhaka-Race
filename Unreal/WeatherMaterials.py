"""Author the unlit cloud and precipitation materials."""
import unreal as u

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


current = material('M_WeatherParticles')
vertex = node(u.MaterialExpressionVertexColor)
exposure = node(u.MaterialExpressionMultiply, 220)
gain = node(u.MaterialExpressionConstant, 380, r=2.4)
for source, target in ((vertex, 'A'), (gain, 'B')):
    if not edit.connect_material_expressions(source, '', exposure, target):
        raise RuntimeError('Cannot connect particle colour')
property_pin(exposure, '', 'EMISSIVE_COLOR')
property_pin(vertex, 'A', 'OPACITY')
save()

current = material('M_WeatherClouds')
inputs = dict(
    World=node(u.MaterialExpressionWorldPosition, -720),
    Eye=node(u.MaterialExpressionCameraVectorWS, -540),
    Coverage=node(u.MaterialExpressionScalarParameter, -360, parameter_name='Coverage'),
    Day=node(u.MaterialExpressionScalarParameter, -180, parameter_name='Day'),
    Storm=node(u.MaterialExpressionScalarParameter, 0, parameter_name='Storm'),
    Flash=node(u.MaterialExpressionScalarParameter, 180, parameter_name='Flash'),
    Drift=node(u.MaterialExpressionVectorParameter, 360, parameter_name='Drift'),
    NoiseMap=node(u.MaterialExpressionTextureObject, 540, texture=assets.load_asset(folder + '/T_RoadNoise')))
pins = []
for key in inputs:
    pin = u.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
opacity = u.CustomOutput()
opacity.set_editor_property('output_name', 'CloudOpacity')
opacity.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
clouds = node(u.MaterialExpressionCustom, inputs=pins, additional_outputs=[opacity],
              description='Wind-driven monsoon cloud deck', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
              code="""
    float2 uv = World.xy*.000028 - Drift.xy;
    float broad = sqrt(saturate(Texture2DSample(NoiseMap,NoiseMapSampler,uv).g));
    float body = sqrt(saturate(Texture2DSample(NoiseMap,NoiseMapSampler,1.83*uv+.312).g));
    float detail = sqrt(saturate(Texture2DSample(NoiseMap,NoiseMapSampler,3.66*uv-.198).g));
    float density = .57*broad+.30*body+.13*detail;
    float base = lerp(.74,.34,Coverage);
    float edge = smoothstep(base,base+.13,density);
    CloudOpacity = edge * smoothstep(.009,.19,abs(Eye.z)) * smoothstep(.13,.54,Coverage);
    float lighting = smoothstep(base+.02,base+.31,density);
    float3 dark = lerp(float3(.012,.018,.038),float3(.31,.37,.46),Day);
    float3 light = lerp(float3(.072,.091,.125),float3(.89,.92,.96),Day);
    dark *= lerp(1,.37,Storm);
    return lerp(light,dark,lighting)*lerp(1,.63,Coverage) + Flash*float3(.62,.75,1)*(.54+.46*lighting);
""")
for key, source in inputs.items():
    if not edit.connect_material_expressions(source, '', clouds, key):
        raise RuntimeError('Cannot connect cloud ' + key)
property_pin(clouds, '', 'EMISSIVE_COLOR')
property_pin(clouds, 'CloudOpacity', 'OPACITY')
save()
