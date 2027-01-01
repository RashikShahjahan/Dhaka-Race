"""Run inside Unreal Editor to author the game's shared surface material."""
from pathlib import Path
import runpy
import unreal as u

source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
paint_inputs = runpy.run_path(str(source / 'SurfacePaint.py'))['paint_inputs']
paint_code = (source / 'Paint.ush').read_text()
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Dhaka'
assets.make_directory(folder)
lettering = folder + '/Lettering'
if not assets.does_asset_exist(lettering):
    task = u.AssetImportTask()
    lettering_file = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / 'Runtime' / 'Lettering.png'
    task.set_editor_property('filename', str(lettering_file))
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

def custom(y, target, code, inputs, vector=False, outputs=(), rgb_emission=False):
    if target == 'BASE_COLOR':
        inputs.update(paint_inputs(material))
        code = paint_code + code
    extra = []
    for name in outputs:
        pin = u.CustomOutput()
        pin.set_editor_property('output_name', 'Out' + name)
        rgb = name == 'NORMAL' or (rgb_emission and name == 'EMISSIVE_COLOR')
        pin.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3 if rgb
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
service = node(u.MaterialExpressionScalarParameter, -1200, 1900, parameter_name='ShopPower', default_value=1.)
vehicle = node(u.MaterialExpressionScalarParameter, -1200, 1680, parameter_name='Vehicle', default_value=0.)
common = dict(Finish=(vertex,'A'),Coords=(uv,''),Palette=(paint,''))
# Mesh coordinates travel with the body, even for spinning rims and hand props.
local = node(u.MaterialExpressionPreSkinnedPosition, -1200, 920)
position = node(u.MaterialExpressionVertexInterpolator, -800, 920)
link(local, '', position, '')
grain = node(u.MaterialExpressionTextureObject, -1200, 1130, texture=noise)
eye = node(u.MaterialExpressionCameraVectorWS, -1200, 1340)
custom(-540,'BASE_COLOR',"""
    float tag=round(Finish*255);
    // Traffic is instanced with linear vertex colours. Keep the incandescent
    // lenses separate from the painted panels and muted upholstery.
    float3 base=pow(saturate(Tint.rgb),Vehicle>.5 ? 1.06 : 1.52);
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
    // Soft painted surfaces share one low-contrast wash in local space.
    // Broader highlights distinguish the hard edges of ceramics and trim.
    float2 uv=float2(Local.x+.63*Local.y,Local.z+.42*Local.y);
    float2 wash=sqrt(saturate(Texture2DSample(Grain,GrainSampler,uv*.006).rg))-.5;
    float detail=1-smoothstep(.2,2,length(fwidth(Local)));
    float2 bump=wash*detail;
    OutMETALLIC=0;
    OutROUGHNESS=.82+.045*wash.y;
    OutNORMAL=normalize(float3(.055*bump,1));
    float3 reflected=reflect(-Eye,paintNormal);
    if(tag==81 || tag==120 || tag==30) {
        base*=washPaint.cotton();
        OutROUGHNESS=.90-.12*Damp;
        if(tag==81) base*=1-.15*Damp;
    } else if(tag==82) {
        // Satin paint on the serving screen. Keep the broad centre quiet.
        base*=washPaint.plaster()*(1+.042*wash.y);
        OutNORMAL=normalize(float3(.017*bump,1));
        OutROUGHNESS=.57-.06*Damp;
    } else if(tag==201 || tag==202) {
        float edge=pow(1-saturate(abs(dot(paintNormal,Eye))),4);
        float3 haze=float3(.025,.054,.078)+washPaint.window(reflected);
        base=base*.48+haze*(.61+1.8*edge)*(1-.88*Night);
        if(tag==202) base*=1-.75*Night;
        OutROUGHNESS=.21-.055*Damp;
        OutNORMAL=normalize(float3(.018*bump,1));
    } else if(tag==75) {
        base=washPaint.brass(base,reflected);
        OutMETALLIC=.54;
        OutROUGHNESS=.33+.035*wash.y-.05*Damp;
    } else if(tag==246 && Vehicle>.5) {
        // Silvered mirror. A broad skyline reflected across the opaque
        // face keeps the trim legible without another scene capture.
        float sky=smoothstep(-.09,.12,reflected.z);
        base=lerp(float3(.05,.13,.16),base,sky)+washPaint.window(reflected);
        OutROUGHNESS=.16;
        OutMETALLIC=.36;
        OutNORMAL=float3(0,0,1);
    } else if(tag==247 && Vehicle>.5) {
        base*=washPaint.cotton()*(.92+.08*wash.y);
        OutROUGHNESS=.84;
    } else if(tag==244 && Vehicle>.5) {
        base=base*.64+float3(.014,.013,.022);
        OutROUGHNESS=.82;
    } else if(tag==245 && Vehicle<.5) {
        // A high window reflected in the glaze. Use the curved surface,
        // not the noise normal, to keep it continuous over the painted rim.
        float glint=1-smoothstep(.03,.16,abs(reflected.z-.56));
        base=base*washPaint.plaster()+float3(.49,.46,.38)*glint*Strength;
        OutROUGHNESS=.235;
        OutNORMAL=float3(0,0,1);
    } else if(tag==245) {
        // A satin enamel body and a thin, pale rim on curved fenders.
        float3 n=cross(ddx(WorldPos),ddy(WorldPos));
        n/=max(length(n),.000001);
        float rim=pow(1-saturate(abs(dot(n,Eye))),3);
        base=lerp(base,float3(1,.91,.75),.085*rim);
        OutMETALLIC=.075;
        OutROUGHNESS=.46+.025*wash.y-.095*Damp;
        OutNORMAL=float3(0,0,1);
    }
    return base;
""",dict(**common,Vehicle=(vehicle,''),Tint=(vertex,''),Local=(position,''),Grain=(grain,''),Eye=(eye,''),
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
    if(tag==202) {
        // Paint the far roofs directly on the cutaway panes. Local axes
        // keep the pattern continuous through the fanlight and its bars.
        float2 plane=float2(Local.x+Local.y,Local.z)*.01;
        float block=floor(plane.x*2.2);
        float roof=1.65+.57*frac(52.982*frac(block*.06711));
        float sky=smoothstep(roof-.012,roof+.012,plane.y);
        float2 grid=plane*float2(8.8,6.5);
        float2 edge=abs(frac(grid)-.5);
        float room=frac(52.982*frac(dot(floor(grid),float2(.06711,.00584))));
        float lit=step(.68,room)*(1-smoothstep(.16,.27,max(edge.x,.72*edge.y)));
        lit*=1-smoothstep(.17,.65,length(fwidth(grid)));
        float3 dusk=lerp(float3(.014,.023,.065)+lit*float3(.63,.31,.09),
                         float3(.058,.119,.245),sky);
        return lerp(light*.36,dusk,Night);
    }
    if(tag==203)return light*(.26+ShopPower*(.54+2.5*Night));
    if(tag==0)return light*(.8+2.5*Night);
    if(tag>=10 && tag<18)return light*(.25+.9*Night);
    float3 p=Texture2DSample(Palette,PaletteSampler,float2(Coords.x,1-Coords.y)).rgb;
    float windowMask=smoothstep(.035,.16,p.b-p.r)*(1-smoothstep(.13,.34,p.g));
    return float3(1,.46,.13)*windowMask*Night*step(0,Coords.x);
""",dict(**common,Tint=(vertex,''),Night=(night,''),Local=(position,''),ShopPower=(service,'')),True)
edit.recompile_material(material)
if not assets.save_loaded_asset(material,False):
    raise RuntimeError('Failed to save '+path)
u.log('Dhaka material built')

# Skeletal skinning is provided by the vertex factory. UV0 identifies the
# two dye regions, with the original vertex colours as the default.
# The close view shares the crowd's input graph, dye masks and animation.
# Only the player's compiled material includes the extra shading and sculpt.
detail = (source / 'PlayerSurface.ush').read_text()
sculpt = (source / 'PlayerShape.ush').read_text()
def lead_texture(filename):
    path = folder + '/' + Path(filename).stem
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        task.set_editor_property('filename', str(source / 'Intermediate' / 'Leads' / filename))
        task.set_editor_property('destination_path', folder)
        task.set_editor_property('automated', True)
        task.set_editor_property('save', True)
        tools.import_asset_tasks([task])
    texture = assets.load_asset(path)
    if not texture:
        raise RuntimeError('Run python3 lead_models.py before importing ' + filename)
    # Both maps have tiny UV islands. Low streaming mips would show
    # neighbouring pieces of the face on the first frames of a portrait.
    if not texture.get_editor_property('never_stream'):
        texture.set_editor_property('never_stream', True)
        if not assets.save_loaded_asset(texture, False):
            raise RuntimeError('Could not save ' + path)
    return texture


# World units are centimetres. The flat foot occupies the inner 28/74
# of the disc. Let the rim cast a much softer shadow on curled fingers.
def saucer_inputs(world):
    disc = node(u.MaterialExpressionVectorParameter, -1760, 740, parameter_name='Saucer',
                default_value=u.LinearColor(0,0,0,0))
    return dict(Disc=(disc,''), RadiusCM=(disc,'A'), PixelCM=(world,''))


saucer_code = """
    float palmLight=1;
    if (RadiusCM>.001) {
        float3 d=(PixelCM-Disc)/RadiusCM;
        float reach=1-smoothstep(.03,.44,abs(d.z));
        float radial=dot(d.xy,d.xy);
        float shade=.38*(1-smoothstep(.08,.35,radial))+.22*(1-smoothstep(.14,1,radial));
        palmLight-=reach*shade*smoothstep(0,.6,RadiusCM);
    }
"""


for player in (False, True):
    name = 'M_Player' if player else 'M_Person'
    skin_path = folder + '/' + name
    if assets.does_asset_exist(skin_path):
        material = assets.load_asset(skin_path)
        edit.delete_all_material_expressions(material)
    else:
        material = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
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
    variation = node(u.MaterialExpressionVectorParameter, -1400, 1450, parameter_name='Variation')
    hair = node(u.MaterialExpressionVectorParameter, -1100, 1300, parameter_name='Hair')
    motion = node(u.MaterialExpressionVectorParameter, -1100, 1450, parameter_name='Motion')
    up = node(u.MaterialExpressionVectorParameter, -1100, 1600, parameter_name='HeadUp')
    side = node(u.MaterialExpressionVectorParameter, -1100, 1750, parameter_name='HeadSide')
    gaze = {}
    face = {}
    if player:
        eyes = node(u.MaterialExpressionVectorParameter, -1100, 2100, parameter_name='Gaze')
        gaze['Gaze'] = (eyes,'')
        face['Daylight'] = (eyes,'A')
        face['Expression'] = (side,'A')
        face['Voice'] = (up,'A')
        # Keep the broad planes of the face separate from the procedural texture.
        face['ViewDir'] = (node(u.MaterialExpressionCameraVectorWS, -1100, 2920),'')
        for idx, filename in enumerate(('T_LeadWoman.jpg', 'T_LeadMan.jpg')):
            image = node(u.MaterialExpressionTextureObject, -1440, 3060+idx*240,
                         texture=lead_texture(filename))
            face[Path(filename).stem] = (image, '')
        face['FaceUV'] = (node(u.MaterialExpressionTextureCoordinate, -1350, 2380, coordinate_index=1),'')
    position = node(u.MaterialExpressionVertexInterpolator, -800, 950)
    link(local, '', position, '')
    grain = node(u.MaterialExpressionTextureObject, -1100, 1920, texture=noise)
    custom(-300,'BASE_COLOR',saucer_code + """
        float3 c=pow(saturate(Base.rgb),1.58);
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
        // Soft contact shadows and colour variation around the orbit, nose and lips.
        float cheek=abs(Local.y);
        float face=skin*(1-smoothstep(-9,-5,Local.x))*smoothstep(148,153,Local.z);
        float2 socket=(float2(cheek,Local.z)-float2(4.55,161.65))/float2(3.8,2.35);
        float2 underNose=float2(cheek*.55,(Local.z-155.9)*1.13);
        float2 blush=float2((cheek-5.3)*.29,(Local.z-157.4)*.4);
        float shade=.18*exp(-dot(socket,socket))+.12*exp(-dot(underNose,underNose));
        float3 tone=Base.rgb*float3(.83,.86,.91)*(1-face*shade);
        tone*=1+float3(.20,-.09,-.04)*face*exp(-dot(blush,blush));
        c=lerp(c,tone*(1+.31*Traits.z),skin);
        // The groom uses the same bind pose as the scalp and reserved negative
        // UVs across each ribbon. Filter the fibres as the head recedes.
        float ribbon=step(Dye.x,-.99);
        float locks=1-smoothstep(.67,.87,Region);
        float phase=lerp(Local.y*8+Local.x*3+grain.g*8, 16*Dye.x+2*Dye.y,ribbon);
        float strands=(1-smoothstep(.1,.82,width))*(sin(phase)+.54*sin(phase*1.82));
        float root=lerp(.78,1.26,ribbon*(.55-.45*Dye.y));
        float3 fibre=Base.rgb*float3(.81,.73,.56)+.003;
        if (Recolour>.5 && Region<.45) fibre=Hair.rgb*(.82+Base.r);
        c=lerp(c,fibre*root*(1+.065*strands),locks);
        // Keep the cheek planes smooth and the lip paint soft.
        float lip=step(Local.x,-9)*step(152.9,Local.z)*step(Local.z,155.1)*step(cheek,4.25);
        c=lerp(c,float3(.33,.095,.066),.27*lip*(1-skin));
        // Shade the eye whites beneath the lid.
        float eyes=step(.52,Base.b)*(1-smoothstep(.45,1.15,dot(socket,socket)))*step(Local.x,-8);
        c*=1-eyes*.32;
        // A little warm indirect light in the deep shadows below brow and cheek.
        OutEMISSIVE_COLOR = c*skin*.046;
        // Draped cloth gathers below the waist and at bent sleeves.
        float waist=exp(-abs(Local.z-97)*.08);
        float sleeve=smoothstep(14,21,cheek)*exp(-abs(Local.z-111)*.125);
        float folds=(waist+sleeve)*sin(Local.z*1.19+.33*cheek+sin(.41*Local.x)+grain.g);
        float drape=sin(.84*Local.y+.51*Local.x+.07*Local.z+1.2*grain.r);
        float pleat=(.55*folds+.45*drape)*(1-smoothstep(.65,4,width));
        c*=1+fabric*(.023*weave.x*weave.y+.048*bump.x-.23*Wetness+.145*pleat);
        // Faded checks and staggered woven motifs on a subset of street outfits.
        float2 loom=float2(Local.y+.7*Local.x, Local.z+.72*folds);
        float2 tile=loom/6.8;
        float2 lines=abs(frac(tile)-.5);
        tile.x+=.5*floor(tile.y);
        float diamond=dot(abs(frac(tile)-.5),float2(1,1.27));
        float print=PrintSeed>.79 ? 1-smoothstep(.035,.092,min(lines.x,lines.y)) :
                    PrintSeed>.55 ? 1-smoothstep(.025,.068,abs(diamond-.22)) : 0;
        float dyeFade=(1-smoothstep(.28,1.8,width))*saturate(Dye.x)*print;
        c=lerp(c,Trim.rgb,.27*dyeFade);
        c=lerp(c,dot(c,float3(.23,.67,.1)).xxx,fabric*(.035+.055*Traits.y));
        float sheen=lerp(.85,.64,Wetness);
        OutROUGHNESS=lerp(lerp(.78,.70-.07*Wetness,skin),sheen,fabric)+.035*bump.y;
        OutSPECULAR=lerp(lerp(.29,.235,skin),.18,fabric)+.09*Wetness;
        OutROUGHNESS=lerp(OutROUGHNESS,.55+.026*strands-.09*Wetness,locks);
        OutSPECULAR=lerp(OutSPECULAR,.36,locks);
        OutNORMAL=normalize(float3(.04*bump+.014*fabric*weave
            +float2(.032*locks*strands+.065*fabric*drape,.088*folds*fabric),1));
    """ + (detail if player else '') + """
        c*=lerp(1,washPaint.skin(),skin*(1-locks));
        c*=lerp(1,washPaint.cotton(),fabric*(1-locks));
        // Bind-pose coordinates keep the mud line attached through each stride.
        float fleck=.5+.25*sin(Local.x*2.1+Local.y)+.25*cos(Local.y*3.7+Local.z);
        float shoe=1-smoothstep(4,11,Local.z-5*fleck*Mud);
        OutEMISSIVE_COLOR*=palmLight;
        return palmLight*lerp(c,float3(.116,.056,.021)*(.6+.7*fleck),Mud*shoe);
    """,dict(Base=(vertex,''),Region=(vertex,'A'),Dye=(dye,''),Cloth=(cloth,''),Enabled=(cloth,'A'),Trim=(trim,''),Wetness=(wet,''),
             Traits=(variation,''),PrintSeed=(variation,'A'),Mud=(mud,''),Local=(position,''),Hair=(hair,''),Recolour=(hair,'A'),Grain=(grain,''),**saucer_inputs(world),**gaze,**face),
           True,('ROUGHNESS','NORMAL','SPECULAR','EMISSIVE_COLOR'),rgb_emission=True)
    custom(350,'WORLD_POSITION_OFFSET',"""
        float fabric = saturate(max(Dye.x,Dye.y));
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
        // Bind-space sculpt with the animated head axes. One continuous warp
        // for skin, eyelids, lashes and hair keeps them aligned while blinking.
        float head=smoothstep(143,151,Local.z);
        float3 back=cross(Side,Up)/max(.001,length(Up));
        float orbit=(1-smoothstep(2.6,5,abs(x-4.55)))*(1-smoothstep(1.2,3.7,abs(Local.z-161.45)))
                   *(1-smoothstep(-9,-6,Local.x));
        float jawline=(1-smoothstep(151,157,Local.z))*smoothstep(2,7,x);
        float dy=Local.y*(-.284+.093*Traits.x+(.044+.10*Traits.y)*jawline)-sign(Local.y)*.235*(x-4.55)*orbit;
        float dz=(-.162+.064*Traits.y)*(Local.z-154)-.321*(Local.z-161.45)*orbit;
        float bridge=exp(-.57*x*x-.085*(Local.z-158)*(Local.z-158))*(1-smoothstep(-10,-8,Local.x));
        float lid=orbit*(1-smoothstep(.073,.18,Base.r)+smoothstep(.38,.59,Base.b));
        float dx=-.225*Local.x-.08*orbit-(.23+.35*Traits.x)*bridge-.062*lid;
        offset+=head*(back*dx+Side*dy+Up*dz);
        if(Local.x < -8 && x<6 && Local.z>148 && Local.z<156) {
            float jaw=(1-smoothstep(153.4,154.35,Local.z))*(1-smoothstep(3,6,x));
            float lip=smoothstep(151.8,153.3,Local.z)*(1-smoothstep(154.5,155.7,Local.z));
            float corner=smoothstep(.3,3.3,x)*(1-smoothstep(3.3,5,x))*lip;
            offset+=Up*(Smile*corner*.76 - Speech*jaw*1.48);
            offset+=Side*sign(Local.y)*(.31*Smile-.21*Speech)*corner;
        }
        if(Local.x < -8 && Local.z>163 && Local.z<166.4 && Base.r<.38)
            offset+=Up*(.27*Smile+.15*Speech);
    """ + (sculpt if player else '') + """
        return offset;
    """,dict(Dye=(dye,''),Local=(local,''),World=(world,''),Wind=(wind,''),Time=(time,''),
             Traits=(variation,''),Base=(vertex,''),Motion=(motion,''),Up=(up,''),Side=(side,''),Speech=(up,'A'),Smile=(side,'A'),**gaze),True)
    edit.recompile_material(material)
    if not assets.save_loaded_asset(material,False):
        raise RuntimeError('Failed to save '+skin_path)
    u.log('Built ' + skin_path)

# Keep transparency off the bodywork. This material occupies the second
# section of each nearby motor vehicle with glazing.
glass_path = folder + '/M_Glazing'
if assets.does_asset_exist(glass_path):
    material = assets.load_asset(glass_path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Glazing', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('used_with_instanced_static_meshes', True)
night = node(u.MaterialExpressionScalarParameter, -1050, 0, parameter_name='Night')
eye = node(u.MaterialExpressionCameraVectorWS, -1050, 200)
custom(120,'EMISSIVE_COLOR',paint_code + """
    float3 r=reflect(-ViewDir,paintNormal);
    float grazing=pow(1-saturate(abs(dot(paintNormal,ViewDir))),4);
    float sky=smoothstep(.01,.52,r.z);
    // The blue channel deepens towards the roof of a windscreen.
    // Keep eye level clear while catching the sky along the header.
    float header=smoothstep(.11,.25,GlassTint.b);
    OutOPACITY=.15+.08*sky+.46*grazing+.17*header;
    float3 mist=lerp(float3(.021,.04,.058),float3(.11,.17,.22),sky);
    mist=lerp(mist,GlassTint.rgb*float3(.19,.33,.39),.45);
    return (mist+washPaint.window(r)*(1+.25*Damp))*(1-.91*Night);
""",dict(ViewDir=(eye,''),Night=(night,''),GlassTint=(node(u.MaterialExpressionVertexColor,-1050,400),''),
         **paint_inputs(material)),True,('OPACITY',))
edit.recompile_material(material)
if not assets.save_loaded_asset(material,False):
    raise RuntimeError('Failed to save '+glass_path)

# G3 uses one paint shader for the whole cast. Each generated surface
# carries its finish and pattern number in UV0. No imported face textures.
cast_path = folder + '/M_Cast'
if assets.does_asset_exist(cast_path):
    material = assets.load_asset(cast_path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Cast', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('used_with_skeletal_mesh', True)
local = node(u.MaterialExpressionPreSkinnedPosition, -1370, -450)
position = node(u.MaterialExpressionVertexInterpolator, -980, -450)
link(local, '', position, '')
paint = node(u.MaterialExpressionTextureCoordinate, -1100, 40)
sweep = node(u.MaterialExpressionTextureCoordinate, -1100, -150, coordinate_index=1)
inputs = dict(Local=(position, ''), Tag=(paint, ''), Sweep=(sweep, ''),
              Pigment=(node(u.MaterialExpressionVertexColor, -1100, 220), ''),
              ViewDir=(node(u.MaterialExpressionCameraVectorWS, -1100, 390), ''))
for i, (name, alpha) in enumerate((('Cloth','Dyed'), ('Trim',None), ('Hair','Tinted'),
                                   ('Gaze','Day'), ('HeadUp','Voice'), ('HeadSide','Smile'),
                                   ('Variation',None), ('Expression','Jaw'), ('Features','Maturity'))):
    param = node(u.MaterialExpressionVectorParameter, -1140, 520+i*230, parameter_name=name,
                 default_value=u.LinearColor(0,0,0,0))
    if alpha:
        inputs[alpha] = (param, 'A')
    if name == 'HeadSide':
        side = param
    if name == 'HeadUp':
        up = param
    if name not in ('HeadUp', 'HeadSide'):
        inputs[name] = (param, '')
for i, name in enumerate(('Wetness', 'Mud')):
    inputs[name] = (node(u.MaterialExpressionScalarParameter, -1140, 2220+i*160, parameter_name=name), '')
inputs.update(saucer_inputs(node(u.MaterialExpressionWorldPosition, -1760, 1020)))
custom(0, 'BASE_COLOR', saucer_code + (source / 'Cast.ush').read_text(), inputs, True,
       ('ROUGHNESS','SPECULAR','EMISSIVE_COLOR'), rgb_emission=True)
# The head and wrist axes come from the evaluated skeleton in world space.
grips = {}
for i, hand in enumerate(('Left', 'Right')):
    for j, (axis, alpha) in enumerate((('Palm','Thumb'), ('Up','Spread'), ('Fingers','Little'))):
        key = hand + axis
        param = node(u.MaterialExpressionVectorParameter, -1350, 3330+(3*i+j)*210,
                     parameter_name=key, default_value=u.LinearColor(0,0,0,0))
        grips[key] = (param, '')
        grips[hand+alpha] = (param, 'A')
motion = node(u.MaterialExpressionVectorParameter, -1350, 3110, parameter_name='Motion')
cloth_side = node(u.MaterialExpressionVectorParameter, -1350, 4640, parameter_name='ClothSide')
custom(1650, 'WORLD_POSITION_OFFSET', (source / 'CastShape.ush').read_text(),
       dict(Tag=(paint,''), Sweep=(sweep,''), Local=(local,''), Side=(side,''), Up=(up,''), Smile=(side,'A'),
            Contour=(node(u.MaterialExpressionVectorParameter, -1720, 3110, parameter_name='Contour'),''),
            ChestWidth=(node(u.MaterialExpressionVectorParameter, -1720, 3330, parameter_name='ChestWidth'),''),
            Lateral=(cloth_side,''), Turn=(cloth_side,'A'),
            Expression=inputs['Expression'], Jaw=inputs['Jaw'], Gaze=inputs['Gaze'], **grips,
          World=(node(u.MaterialExpressionWorldPosition, -1350, 2570),''),
          Wind=(node(u.MaterialExpressionVectorParameter, -1350, 2740, parameter_name='Wind'),''),
          Time=(node(u.MaterialExpressionScalarParameter, -1350, 2960, parameter_name='FlowTime'),''),
          Motion=(motion,''), Detail=(motion,'A')), True)
edit.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError('Failed to save '+cast_path)
