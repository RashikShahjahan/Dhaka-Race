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
noise = assets.load_asset(folder + '/T_RoadNoise')
if not atlas or not noise:
    raise RuntimeError('Missing lettering or road noise texture')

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

def custom(y, target, code, inputs, vector=False, outputs=()):
    extra = []
    for name in outputs:
        pin = u.CustomOutput()
        pin.set_editor_property('output_name', 'Out' + name)
        pin.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3 if name == 'NORMAL'
                                else u.CustomMaterialOutputType.CMOT_FLOAT1)
        extra.append(pin)
    expr = node(u.MaterialExpressionCustom, -420, y, code=code, description=target, additional_outputs=extra,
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

    for name in outputs:
        if not edit.connect_material_property(expr, 'Out'+name, getattr(u.MaterialProperty,'MP_'+name)):
            raise RuntimeError('Failed material property '+name)


vertex = node(u.MaterialExpressionVertexColor, -1200, -380)
uv = node(u.MaterialExpressionTextureCoordinate, -1200, 10)
paint = node(u.MaterialExpressionTextureObjectParameter, -1200, 220, parameter_name='Paint',
             texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture'))
letters = node(u.MaterialExpressionTextureObject, -1200, 460, texture=atlas)
night = node(u.MaterialExpressionScalarParameter, -1200, 710, parameter_name='Night', default_value=0.)
common = dict(Finish=(vertex,'A'),Coords=(uv,''),Palette=(paint,''))
# Mesh coordinates travel with the body, even for spinning rims and hand props.
local = node(u.MaterialExpressionPreSkinnedPosition, -1200, 920)
position = node(u.MaterialExpressionVertexInterpolator, -800, 920)
link(local, '', position, '')
grain = node(u.MaterialExpressionTextureObject, -1200, 1130, texture=noise)
eye = node(u.MaterialExpressionCameraVectorWS, -1200, 1340)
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
    // Two frequencies of local grain give brushed trim a directional
    // highlight and keep paint and glass smooth at the same viewing angle.
    float2 uv=float2(Local.x+.63*Local.y,Local.z+.42*Local.y);
    float3 sampleRGB=sqrt(saturate(Texture2DSample(Grain,GrainSampler,uv*.009).rgb));
    float3 brush=sqrt(saturate(Texture2DSample(Grain,GrainSampler,uv*float2(.003,.042)).rgb));
    float detail=1-smoothstep(.2,2,length(fwidth(Local)));
    float2 bump=(float2(sampleRGB.r,brush.r)-.52)*detail;
    float wear=sampleRGB.g-.5;
    OutMETALLIC=0;
    OutROUGHNESS=.78+.15*wear+.15*bump.x;
    OutNORMAL=normalize(float3(.23*bump,1));
    if(tag==201) {
        float3 n=cross(ddx(WorldPos),ddy(WorldPos));
        float edge=pow(1-saturate(abs(dot(n,Eye))/max(length(n),.000001)),4);
        base=base*float3(.81,.94,1)+float3(.065,.12,.19)*edge*(1-.78*Night);
        OutROUGHNESS=.105+.065*wear;
        OutNORMAL=normalize(float3(.018*bump,1));
    } else if(tag==75) {
        OutMETALLIC=.89;
        OutROUGHNESS=.285+.16*wear+.12*(brush.g-.5);
        OutNORMAL=normalize(float3(bump*float2(.05,.19),1));
    } else if(tag==245) {
        OutROUGHNESS=.34+.12*wear+.075*bump.x;
        OutNORMAL=normalize(float3(.064*bump,1));
    }
    return base;
""",dict(**common,Tint=(vertex,''),Local=(position,''),Grain=(grain,''),Eye=(eye,''),
         WorldPos=(node(u.MaterialExpressionWorldPosition, -1200, 1500),''),Night=(night,'')),
       True,('ROUGHNESS','NORMAL','METALLIC'))
custom(-190,'OPACITY_MASK',"""
    float tag=round(Finish*255);
    float2 textUV=float2(Coords.x,1-(tag-10+Coords.y)/8);
    float glyph=Texture2DSample(Letters,LettersSampler,textUV).a;
    float coverage=Texture2DSample(Palette,PaletteSampler,float2(Coords.x,1-Coords.y)).a;
    return (tag>=10 && tag<18)?glyph:(Coords.x < -1?1:coverage);
""",dict(**common,Letters=(letters,'')))
custom(450,'EMISSIVE_COLOR',"""
    float tag=round(Finish*255);
    float3 light=pow(saturate(Tint.rgb),2.2);
    // White headlamps brighten at dusk. Coloured signals and brake
    // lights must remain clearly visible during the day too.
    if(tag==1)
        return light*(.09+6.4*Night);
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
grain = node(u.MaterialExpressionTextureObject, -1100, 1920, texture=noise)
custom(-300,'BASE_COLOR',"""
    float3 c=pow(saturate(Base.rgb),2.2);
    if (Enabled > .5) {
        if (Dye.x > .5) c=Cloth.rgb;
        if (Dye.y > .5) c=Trim.rgb;
    }
    // UV0 contains dye masks, so use bind-space centimetres for the
    // weave. Fade threads before they turn into moire on distant walkers.
    float fabric=saturate(max(Dye.x,Dye.y));
    float2 uv=float2(Local.y+.57*Local.x,Local.z+.34*Local.x);
    float3 grain=sqrt(saturate(Texture2DSample(Grain,GrainSampler,uv*.013).rgb));
    float2 thread=uv*float2(5.3,6.2);
    float width=length(fwidth(Local));
    float2 weave=sin(thread)*(1-smoothstep(.17,.65,width));
    float2 bump=(grain.rg-.51)*(1-smoothstep(.35,2.1,width));
    // The rig writes linear vertex colours. Use the Studio complexion
    // directly here, keeping the deeper painted shadows on clothes and hair.
    // The skin ramp runs from RGB (152,83,60) to (218,146,102) in sRGB.
    float skin=(1-fabric)*smoothstep(.21,.30,Base.r)*(1-smoothstep(.73,.84,Base.r))
               *smoothstep(.13,.21,Base.r-Base.g)*smoothstep(.009,.033,Base.g-Base.b)
               *smoothstep(10,22,Local.z);
    c=lerp(c,Base.rgb*(.93+.045*bump.x),skin);
    // Studio hair is dark, above the nape and behind the face or above the brow.
    if (Recolour>.5 && Local.z>146 && (Local.x>-6 || Local.z>166.5) &&
        Base.r<.41 && Base.g<.36 && Base.b<.39 && fabric<.5 && skin<.1)
        c=Hair.rgb*(.75+Base.r);
    c*=1+fabric*(.047*weave.x*weave.y+.14*bump.x-.35*Wetness);
    float sheen=lerp(.82,.51,Wetness);
    OutROUGHNESS=lerp(lerp(.72,.56-.09*Wetness,skin),sheen,fabric)
                 +.12*bump.y+.035*fabric*weave.y;
    OutSPECULAR=lerp(lerp(.38,.34,skin),.24,fabric)+.14*Wetness;
    OutNORMAL=normalize(float3(bump*lerp(.09,.23,fabric)+.057*fabric*weave,1));
    // Bind-pose coordinates keep the mud line attached through each stride.
    float fleck=.5+.25*sin(Local.x*2.1+Local.y)+.25*cos(Local.y*3.7+Local.z);
    float shoe=1-smoothstep(4,11,Local.z-5*fleck*Mud);
    return lerp(c,float3(.116,.056,.021)*(.6+.7*fleck),Mud*shoe);
""",dict(Base=(vertex,''),Dye=(dye,''),Cloth=(cloth,''),Enabled=(cloth,'A'),Trim=(trim,''),Wetness=(wet,''),
         Mud=(mud,''),Local=(position,''),Hair=(hair,''),Recolour=(hair,'A'),Grain=(grain,'')),
       True,('ROUGHNESS','NORMAL','SPECULAR'))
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
