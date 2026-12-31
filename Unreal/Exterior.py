"""Build the instanced exterior material using the road kit's seamless noise."""
from pathlib import Path
import runpy
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = '/Game/Dhaka'
path = folder + '/M_Exterior'
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
noise = assets.load_asset(folder + '/T_RoadNoise')
if not noise:
    raise RuntimeError('Run RoadMaterial.py first')
task = u.AssetImportTask()
for key, value in dict(filename=str(root/'Data/Art/Canopy.tga'), destination_path=folder,
                       automated=True, replace_existing=True, save=True).items():
    task.set_editor_property(key, value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
canopy = assets.load_asset(folder + '/Canopy')
if not canopy:
    raise RuntimeError('Cannot import foliage atlas')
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
    Leaves=node(u.MaterialExpressionTextureObject, 2320, texture=canopy),
    NoiseMap=node(u.MaterialExpressionTextureObject, 250, texture=noise),
    Model=node(u.MaterialExpressionScalarParameter, 450, parameter_name='Model', default_value=1.),
    Night=node(u.MaterialExpressionScalarParameter, 630, parameter_name='Night', default_value=0.),
    Flowering=node(u.MaterialExpressionScalarParameter, 2480, parameter_name='Flowering', default_value=1.),
    ShopLight=node(u.MaterialExpressionScalarParameter, 2640, parameter_name='ShopLight', default_value=0.),
    Weather=node(u.MaterialExpressionVectorParameter, 710, parameter_name='Weather'),
    Wind=node(u.MaterialExpressionVectorParameter, 1700, parameter_name='Wind'),
    EyeDir=node(u.MaterialExpressionCameraVectorWS, 820),
    FlowTime=node(u.MaterialExpressionScalarParameter, 980, parameter_name='FlowTime', default_value=0.),
    MirrorEnabled=node(u.MaterialExpressionScalarParameter, 1150, parameter_name='MirrorEnabled', default_value=0.),
    MirrorMap=node(u.MaterialExpressionTextureObjectParameter, 1320, parameter_name='MirrorMap',
                   texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')),
    ScreenUV=node(u.MaterialExpressionScreenPosition, 1540))
sources['Finish'] = sources['Tint']
paint_inputs = runpy.run_path(str(root / 'SurfacePaint.py'))['paint_inputs'](material)
sources.update({name: expr for name, (expr, _) in paint_inputs.items()})
outputs_by_input = {'Finish': 'A', 'ScreenUV': 'ViewportUV'}
outputs_by_input.update({name: pin for name, (_, pin) in paint_inputs.items()})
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
        output = outputs_by_input.get(key, '')
        if not edit.connect_material_expressions(sources[key], output, expr, key):
            raise RuntimeError('Cannot connect ' + key)
    return expr


# Use the floor socket. The bounds change when a grille drops out at
# distance, and instance order changes when the player turns.
space = u.MaterialPositionTransformSource
origin = node(u.MaterialExpressionConstant3Vector, 1850)
sources['Centre'] = node(u.MaterialExpressionTransformPosition, 1930,
                         transform_source_type=space.TRANSFORMPOSSOURCE_INSTANCE,
                         transform_type=space.TRANSFORMPOSSOURCE_WORLD)
if not edit.connect_material_expressions(origin, '', sources['Centre'], ''):
    raise RuntimeError('Cannot transform floor socket')
seed = shader(1110, 'Building seed', '''
    return frac(dot(round(Centre.xyz*.1), float3(.7548777,.5698403,.43891)));
''', ['Centre'], types.CMOT_FLOAT1, [])
del sources['Centre']
sources['BuildingSeed'] = node(u.MaterialExpressionVertexInterpolator, 2090)
if not edit.connect_material_expressions(seed, '', sources['BuildingSeed'], ''):
    raise RuntimeError('Cannot interpolate building seed')

local = node(u.MaterialExpressionPreSkinnedPosition, 1830)
sources['KitCM'] = node(u.MaterialExpressionVertexInterpolator, 2170)
if not edit.connect_material_expressions(local, '', sources['KitCM'], ''):
    raise RuntimeError('Cannot interpolate facade coordinates')

paint_code = (root / 'Paint.ush').read_text()
surface = shader(-300, 'Exterior finishes', paint_code + (root / 'Water.ush').read_text() + (root / 'Exterior.ush').read_text(), sources,
                 types.CMOT_FLOAT3, outputs)
connect(surface, 'BASE_COLOR')
for pin in outputs:
    name = str(pin.get_editor_property('output_name'))
    connect(surface, name[3:], name)
# Keep the shadow/depth pass independent of the surface noise and lighting.
sources['TreeFocusCM'] = node(u.MaterialExpressionScalarParameter, 2670, parameter_name='TreeFocusCM', default_value=0.)
sources['ViewDepth'] = node(u.MaterialExpressionPixelDepth, 2810)
mask = shader(310, 'Atlas cutout', """
    // Clear the chase camera progressively as it passes under a crown.
    // The screen pattern stays fixed and the full tree still casts shade.
    #if !SHADOW_DEPTH_SHADER
    if ((Model == 17 || Model == 18) && TreeFocusCM > 35) {
        float show = smoothstep(.84*TreeFocusCM,1.08*TreeFocusCM,ViewDepth);
        float pattern = frac(52.982*frac(dot(floor(Parameters.SvPosition.xy),float2(.06711,.00584))));
        if (show <= pattern) return 0;
    }
    #endif
    if ((Model == 17 || Model == 18) && Coords.x < -2.5)
        return saturate(1.42*Texture2DSample(Leaves,LeavesSampler,float2(.5*(Coords.x+(Coords.x < -4.5 ? 7 : 4)),1-Coords.y)).a);
    if (Coords.x < -1) return 1;
    return Texture2DSample(Palette, PaletteSampler, float2(Coords.x,1-Coords.y)).a;
""", ['Coords', 'Palette', 'Model', 'Leaves', 'TreeFocusCM', 'ViewDepth'], types.CMOT_FLOAT1, [])
connect(mask, 'OPACITY_MASK')
sources['Time'] = sources['FlowTime']
sources['Local'] = local
sway = shader(650, 'Tree and awning wind', """
    if (Model == 17 || Model == 18) {
        // A moving front in world centimetres. Share it across plant sizes,
        // instanced draws, shadow views and every level of detail.
        float wave = dot(PositionCM.xy, float2(-.0037,.0046)) - Time*2.15;
        float gust = smoothstep(-.6,.95,sin(wave));
        float ripple = sin(3.4*wave + .027*Local.z + .035*Local.y);
        if (round(Finish*255) == 81) {
            float blade = smoothstep(0,39,Local.z);
            return float3(Wind.xy,-.18*Wind.z)*blade*(.44+2.9*gust+.55*ripple);
        }
        float crown = smoothstep(42, Model == 18 ? 1100 : 790, Local.z);
        float bend = max(PositionCM.z,0)*crown*(.012+.062*gust);
        float3 offset = float3(Wind.xy*bend,0);
        if (Coords.x < -2.5 && Local.z > 10) {
            // Fronds grow along U. Other sprays grow up the half-tile.
            // Ground petals stay pinned, even in a storm.
            float tip = Coords.x >= -4 && Coords.y < .5 ? Coords.x+4 : frac(Coords.y*2);
            float flutter = (1.3+2.1*gust)*ripple + 1.1*gust;
            offset += float3(Wind.xy,Wind.z*.68)*smoothstep(.04,.96,tip)*flutter;
        }
        return offset;
    }
    // Bend the free hems and pin the fabric where it meets the storefront.
    float phase = dot(PositionCM.xy, float2(.0069,.0043)) - Time*2.8;
    float flutter = sin(phase)*.69 + .31*sin(phase*1.73+Local.z*.072);
    float canopy = 0;
    if (Model == 19) {
        float edge = smoothstep(19, 136, max(abs(Local.x), abs(Local.y)));
        canopy = step(210, Local.z) * (.3+.7*edge);
    } else if (Model <= 4) {
        canopy = smoothstep(751, 888, -Local.x) * step(204, Local.z) * step(Local.z, 231);
    } else if (Model <= 7) {
        canopy = smoothstep(696, 750, -Local.x) * step(203, Local.z) * step(Local.z, 257);
    }
    canopy *= step(0, Coords.x);
    return float3(Wind.xy*canopy*4, Wind.z*canopy*flutter*6);
""", ['Model', 'Coords', 'PositionCM', 'Local', 'Wind', 'Time', 'Finish'], types.CMOT_FLOAT3, [])
connect(sway, 'WORLD_POSITION_OFFSET')
edit.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError('Cannot save ' + path)
u.log('Dhaka exterior material built')
