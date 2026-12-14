"""Run inside Unreal Editor to author the game's shared surface material."""
from pathlib import Path
import unreal as u

assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Dhaka'
assets.make_directory(folder)
lettering = folder + '/Lettering'
if not assets.does_asset_exist(lettering):
    task = u.AssetImportTask()
    source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / 'Runtime' / 'Lettering.png'
    task.set_editor_property('filename', str(source))
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    tools.import_asset_tasks([task])
atlas = assets.load_asset(lettering)
if not atlas:
    raise RuntimeError('Missing lettering texture')

path = folder + '/M_Dhaka'
if assets.does_asset_exist(path):
    material = assets.load_asset(path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Dhaka', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
material.set_editor_property('used_with_instanced_static_meshes', True)

def node(cls, x, y, **values):
    obj = edit.create_material_expression(material, cls, x, y)
    for name, value in values.items():
        obj.set_editor_property(name, value)
    return obj

def link(src, pin, dest, target):
    if not edit.connect_material_expressions(src, pin, dest, target):
        raise RuntimeError(f'Failed to connect {src} {pin} to {dest} {target}')

def custom(y, target, code, inputs, vector=False):
    expr = node(u.MaterialExpressionCustom, -420, y, code=code, description=target,
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    expr.set_editor_property('inputs', pins)
    for name, (source, output) in inputs.items():
        link(source, output, expr, name)
    if not edit.connect_material_property(expr, '', getattr(u.MaterialProperty,'MP_'+target)):
        raise RuntimeError('Failed material property '+target)

vertex = node(u.MaterialExpressionVertexColor, -1200, -380)
uv = node(u.MaterialExpressionTextureCoordinate, -1200, 10)
paint = node(u.MaterialExpressionTextureObjectParameter, -1200, 220, parameter_name='Paint',
             texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture'))
letters = node(u.MaterialExpressionTextureObject, -1200, 460, texture=atlas)
night = node(u.MaterialExpressionScalarParameter, -1200, 710, parameter_name='Night', default_value=0.)
common = dict(Finish=(vertex,'A'),Coords=(uv,''),Palette=(paint,''))
custom(-540,'BASE_COLOR',"""
    float tag=round(Finish*255);
    float3 base=pow(saturate(Tint.rgb),2.2);
    float3 p=Texture2DSample(Palette,PaletteSampler,float2(Coords.x,1-Coords.y)).rgb;
    if (Coords.x>=-1) base*=p;
    if(tag==120 || tag==30) {
        float2 st=Coords*float2(12,10);
        st.x+=floor(st.y)*0.5;
        float d=dot(abs(frac(st)-0.5),float2(1,0.83));
        float aa=max(fwidth(d),0.015);
        float motif=(1-smoothstep(.025,.025+aa,abs(d-.13)))*saturate(1-3*aa);
        base=lerp(base,float3(1,.53,.15),motif*(tag==30?.63:.34));
    }
    if(tag==99) {
        float2 grid=abs(frac(Coords*11)-.5);
        base=lerp(base,float3(.55,.65,.84),.55*(1-smoothstep(.04,.09,min(grid.x,grid.y))));
    }
    return base;
""",dict(**common,Tint=(vertex,'')),True)
custom(-190,'OPACITY_MASK',"""
    float tag=round(Finish*255);
    float2 textUV=float2(Coords.x,1-(tag-10+Coords.y)/8);
    float glyph=Texture2DSample(Letters,LettersSampler,textUV).a;
    float coverage=Texture2DSample(Palette,PaletteSampler,float2(Coords.x,1-Coords.y)).a;
    return (tag>=10 && tag<18)?glyph:(Coords.x < -1?1:coverage);
""",dict(**common,Letters=(letters,'')))
custom(90,'ROUGHNESS',"""
    float tag=round(Finish*255);
    return tag==201?.15:(tag==75?.24:(tag==245?.45:.78));
""",dict(Finish=(vertex,'A')))
custom(260,'METALLIC','return round(Finish*255)==75?.8:0;',dict(Finish=(vertex,'A')))
custom(450,'EMISSIVE_COLOR',"""
    float tag=round(Finish*255);
    float3 light=pow(saturate(Tint.rgb),2.2);
    if(tag==0)return light*(.8+2.5*Night);
    if(tag>=10 && tag<18)return light*(.25+.9*Night);
    float3 p=Texture2DSample(Palette,PaletteSampler,float2(Coords.x,1-Coords.y)).rgb;
    float windowMask=smoothstep(.035,.16,p.b-p.r)*(1-smoothstep(.13,.34,p.g));
    return float3(1,.46,.13)*windowMask*Night*step(0,Coords.x);
""",dict(**common,Tint=(vertex,''),Night=(night,'')),True)
edit.recompile_material(material)
if not assets.save_loaded_asset(material,False):
    raise RuntimeError('Failed to save '+path)
u.log('Dhaka material built')

# Skeletal skinning is provided by the vertex factory. UV0 identifies the
# two dye regions, with the original vertex colours as the default.
skin_path = folder + '/M_Person'
if assets.does_asset_exist(skin_path):
    material = assets.load_asset(skin_path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Person', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('used_with_skeletal_mesh', True)
vertex = node(u.MaterialExpressionVertexColor, -1100, -300)
dye = node(u.MaterialExpressionTextureCoordinate, -1100, -100)
cloth = node(u.MaterialExpressionVectorParameter, -1100, 100, parameter_name='Cloth',
             default_value=u.LinearColor(0,0,0,0))
trim = node(u.MaterialExpressionVectorParameter, -1100, 350, parameter_name='Trim',
            default_value=u.LinearColor(0,0,0,0))
wind = node(u.MaterialExpressionVectorParameter, -1100, 520, parameter_name='Wind')
wet = node(u.MaterialExpressionScalarParameter, -1100, 660, parameter_name='Wetness')
mud = node(u.MaterialExpressionScalarParameter, -1340, 745, parameter_name='Mud')
time = node(u.MaterialExpressionScalarParameter, -1100, 800, parameter_name='FlowTime')
local = node(u.MaterialExpressionPreSkinnedPosition, -1100, 970)
world = node(u.MaterialExpressionWorldPosition, -1100, 1150)
hair = node(u.MaterialExpressionVectorParameter, -1100, 1300, parameter_name='Hair')
motion = node(u.MaterialExpressionVectorParameter, -1100, 1450, parameter_name='Motion')
up = node(u.MaterialExpressionVectorParameter, -1100, 1600, parameter_name='HeadUp')
side = node(u.MaterialExpressionVectorParameter, -1100, 1750, parameter_name='HeadSide')
position = node(u.MaterialExpressionVertexInterpolator, -800, 950)
link(local, '', position, '')
custom(-300,'BASE_COLOR',"""
    float3 c=pow(saturate(Base.rgb),2.2);
    if (Enabled > .5) {
        if (Dye.x > .5) c=Cloth.rgb;
        if (Dye.y > .5) c=Trim.rgb;
    }
    // Studio hair is dark, above the nape and behind the face or above the brow.
    if (Recolour>.5 && Local.z>146 && (Local.x>-6 || Local.z>166.5) &&
        Base.r<.41 && Base.g<.36 && Base.b<.39 && max(Dye.x,Dye.y)<.5)
        c=Hair.rgb*(.75+Base.r);
    c *= 1-.35*Wetness*max(Dye.x,Dye.y);
    // Bind-pose coordinates keep the mud line attached through each stride.
    float fleck=.5+.25*sin(Local.x*2.1+Local.y)+.25*cos(Local.y*3.7+Local.z);
    float shoe=1-smoothstep(4,11,Local.z-5*fleck*Mud);
    return lerp(c,float3(.116,.056,.021)*(.6+.7*fleck),Mud*shoe);
""",dict(Base=(vertex,''),Dye=(dye,''),Cloth=(cloth,''),Enabled=(cloth,'A'),Trim=(trim,''),Wetness=(wet,''),
         Mud=(mud,''),Local=(position,''),Hair=(hair,''),Recolour=(hair,'A')),True)
custom(80,'ROUGHNESS','return lerp(.79,.44,Wetness*max(Dye.x,Dye.y));',
       dict(Wetness=(wet,''),Dye=(dye,'')))
custom(350,'WORLD_POSITION_OFFSET',"""
    float fabric = max(Dye.x,Dye.y);
    float hem = smoothstep(24,55,Local.z)*(1-smoothstep(116,148,Local.z));
    float edge = smoothstep(10,26,abs(Local.y));
    float wave = sin(dot(World.xy,float2(.013,.018)) + Local.z*.16 - Time*6.8);
    float sway = sin(Motion.x*6.283 + Local.z*.08)*Motion.y;
    float loose = smoothstep(0,18,Local.x)*(1-smoothstep(149,179,Local.z));
    float hair = loose*step(141,Local.z)*step(Base.r,.41)*step(Base.g,.36);
    float3 breeze = float3(Wind.xy*wave*3.6, Wind.z*wave);
    float3 offset = (breeze*Motion.z + Side*sway*.83)*(fabric*hem*(.42+.58*edge)+hair);
    // Morph the lip strips, jaw and brows in evaluated head space. Local is
    // the bind position in cm, unaffected by component scale or camera zoom.
    float x=abs(Local.y);
    if(Local.x < -8 && x<6 && Local.z>148 && Local.z<156) {
        float jaw=(1-smoothstep(153.4,154.35,Local.z))*(1-smoothstep(3,6,x));
        float lip=smoothstep(151.8,153.3,Local.z)*(1-smoothstep(154.5,155.7,Local.z));
        float corner=smoothstep(.3,3.3,x)*(1-smoothstep(3.3,5,x))*lip;
        offset+=Up*(Smile*corner*.76 - Speech*jaw*1.48);
        offset+=Side*sign(Local.y)*(.31*Smile-.21*Speech)*corner;
    }
    if(Local.x < -8 && Local.z>163 && Local.z<166.4 && Base.r<.38)
        offset+=Up*(.27*Smile+.15*Speech);
    return offset;
""",dict(Dye=(dye,''),Local=(local,''),World=(world,''),Wind=(wind,''),Time=(time,''),
         Base=(vertex,''),Motion=(motion,''),Up=(up,''),Side=(side,''),Speech=(up,'A'),Smile=(side,'A')),True)
edit.recompile_material(material)
if not assets.save_loaded_asset(material,False):
    raise RuntimeError('Failed to save '+skin_path)
u.log('Dhaka skeletal material built')
