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

# Keep environment shaders free of vertex animation texture fetches.
skin_path = folder + '/M_Person'
if assets.does_asset_exist(skin_path):
    material = assets.load_asset(skin_path)
    edit.delete_all_material_expressions(material)
else:
    material = tools.create_asset('M_Person', folder, u.Material, u.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
vertex = node(u.MaterialExpressionVertexColor, -1100, -300)
custom(-300,'BASE_COLOR','return pow(saturate(Cloth.rgb),2.2);',dict(Cloth=(vertex,'')),True)
bones = node(u.MaterialExpressionTextureObjectParameter, -1100, 30, parameter_name='Bones',
             texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture'))
frame = node(u.MaterialExpressionScalarParameter, -1100, 200, parameter_name='Frame',
             use_custom_primitive_data=True, primitive_data_index=0)
pos = node(u.MaterialExpressionPreSkinnedPosition, -1100, 400)
ab = node(u.MaterialExpressionTextureCoordinate, -1100, 550, coordinate_index=1)
cd = node(u.MaterialExpressionTextureCoordinate, -1100, 710, coordinate_index=2)
custom(80,'WORLD_POSITION_OFFSET',"""
    float4 weights = float4(AB,CD);
    float4 rest = float4(RestPosition.xyz,1);
    float3 posed = 0;
    float sum = 0;
    [unroll] for (int i=0; i<4; ++i) {
        float weight = frac(weights[i]);
        if(weight>0){
            float2 uv=float2(floor(weights[i])*3+.5,floor(Pose)+.5)/float2(48,256);
            float3 t;
            t.x=dot(Texture2DSampleLevel(Bones,BonesSampler,uv,0),rest);
            t.y=dot(Texture2DSampleLevel(Bones,BonesSampler,uv+float2(1./48.,0),0),rest);
            t.z=dot(Texture2DSampleLevel(Bones,BonesSampler,uv+float2(2./48.,0),0),rest);
            posed+=weight*t;
            sum+=weight;
        }
    }
    return TransformLocalVectorToWorld(Parameters,sum>0 ? posed/sum-rest.xyz : float3(0,0,0));
""",dict(AB=(ab,''),CD=(cd,''),Pose=(frame,''),RestPosition=(pos,''),Bones=(bones,'')),True)
edit.recompile_material(material)
if not assets.save_loaded_asset(material,False):
    raise RuntimeError('Failed to save '+skin_path)
u.log('Dhaka GPU skinning material built')
