Shader "Dhaka/Terracotta"
{
    Properties { _MainTex ("Paint", 2D) = "white" {} }
    SubShader
    {
        Tags { "RenderType"="Opaque" }
        Pass
        {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
            #pragma target 3.0
            #pragma multi_compile_local __ PAINTED
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fwdbase nolightmap nodirlightmap nodynlightmap novertexlight
            #include "UnityCG.cginc"
            #include "Lighting.cginc"
            #include "AutoLight.cginc"
            struct varying {
                float4 pos : SV_POSITION;
                float3 normal : TEXCOORD0;
                float4 color : COLOR;
                SHADOW_COORDS(1)
                float3 world : TEXCOORD2;
                float3 rest : TEXCOORD3;
            };
            float4 _ClothColor, _TrimColor;
            varying vert(appdata_full v) {
                varying o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.normal = UnityObjectToWorldNormal(v.normal);
                o.color = v.color;
                // UV1 marks dyeable fabric on shared resident meshes.
                o.color.rgb=lerp(o.color.rgb,_ClothColor.rgb,v.texcoord1.x*_ClothColor.a);
                o.color.rgb=lerp(o.color.rgb,_TrimColor.rgb,v.texcoord1.y*_TrimColor.a);
                o.world=mul(unity_ObjectToWorld,v.vertex).xyz;
                o.rest=v.texcoord.xyz;
                TRANSFER_SHADOW(o)
                return o;
            }
            float4 _SkyTint;
            sampler2D _MainTex, _Lettering;
            float _Apartment;
            float4 _Soles[4];
            float grain(float2 p) {
                float2 i=floor(p), f=frac(p);
                f=f*f*(3-2*f);
                float4 h=frac(sin(dot(i,float2(19.7,81.3))+float4(0,19.7,81.3,101))*437.2);
                return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
            }
            float lamp(float3 p,float3 n) {
                return (.55+.45*dot(normalize(p),n))/(1+2.7*dot(p,p));
            }
            fixed4 frag(varying i) : SV_Target {
                float3 n=normalize(i.normal);
                float3 v=normalize(UNITY_MATRIX_V[2].xyz);
                float3 l=_WorldSpaceLightPos0.xyz;
                float3 albedo=i.color.rgb;
                #if PAINTED
                float4 paint=i.rest.x < -1 ? float4(1,1,1,1) : tex2D(_MainTex,i.rest.xy);
                clip(paint.a-.36);
                float2 origin=unity_ObjectToWorld._m03_m23;
                float tint=frac(sin(dot(origin,float2(32.51,17.3)))*57.61);
                albedo*=paint.rgb*lerp(float3(.78,.88,.94),float3(1.06,.95,.81),tint);
                #endif
                float type=round(i.color.a*255);
                if(type>=10 && type<18) {
                    float2 uv=float2(i.rest.x,(type-10+i.rest.y)*.125);
                    clip(tex2D(_Lettering,uv).a-.38);
                    return float4(albedo,1);
                }
                if(type<1) return float4(albedo,1);
                float spec=.025,shine=24,rim=.055;
                if(type==245) {
                    float2 uv=i.world.xz;
                    uv.y+=.012*sin(6*uv.x+15*uv.y)+.025*grain(uv*3);
                    float g=.5*grain(uv*float2(2,95))+.5*grain(uv*float2(5,260));
                    albedo*=.86+.18*g;
                    spec=.11;
                }
                if(type==226) {
                    float2 p=i.world.xz;
                    float road=.55*grain(p*95)+.3*grain(p*14)+.15*grain(p*2);
                    albedo*=lerp(1,.87+.23*road,saturate(6-unity_OrthoParams.y*.4));
                }
                if(type==216) {
                    float2 p=abs(frac(i.world.xz*4)-.5);
                    float d=p.x+p.y;
                    float stripe=1-smoothstep(.02,.06+fwidth(d),abs(d-.38));
                    albedo=lerp(albedo,float3(.96,.76,.41),.66*stripe);
                }
                if(type==236) {
                    albedo*=.95+.07*grain(i.world.xy*235+i.world.z*113);
                    rim=.13;
                }
                if(type==99) {
                    // Checked lungi, woven in the garment's rest coordinates.
                    float2 p=float2(i.rest.x+.47*i.rest.z,i.rest.y)*11;
                    float2 grid=abs(frac(p)-.5);
                    float2 aa=max(fwidth(p),.015);
                    float2 stripe=1-smoothstep(.09-aa,.09+aa,grid);
                    float2 thread=1-smoothstep(.02,.02+aa,abs(grid-.23));
                    albedo=lerp(albedo,_TrimColor.rgb,.56*max(stripe.x,stripe.y));
                    albedo=lerp(albedo,float3(.92,.91,.78),.64*max(thread.x,thread.y));
                }
                if(type==120 || type==30) {
                    // Woven, staggered lozenges in rest space follow the cloth.
                    float2 p=float2(i.rest.x+.25*i.rest.z,i.rest.y)*float2(12,10);
                    p.x+=floor(p.y)*.5;
                    float2 q=abs(frac(p)-.5);
                    float d=q.x+q.y*.83;
                    float aa=max(fwidth(d),.015);
                    float motif=1-smoothstep(.025,.025+aa,abs(d-.13));
                    motif*=saturate(1-3*aa);
                    albedo=lerp(albedo,float3(1,.73,.39),motif*(type==30?.63:.34));
                    rim=.135;
                    spec=type==30?.15:.048;
                }
                if(type==201) {
                    // Cool sky and a warmer horizon in vehicle windows.
                    float3 eye=unity_OrthoParams.w>.5?v:normalize(_WorldSpaceCameraPos-i.world);
                    float3 ray=reflect(-eye,n);
                    float sky=smoothstep(-.46,.35,ray.y);
                    float streak=1-smoothstep(.015,.048,abs(ray.x+.35*ray.y-.25));
                    albedo+=float3(.16,.28,.33)*(sky+.28*streak);
                    spec=.42; shine=68; rim=.17;
                }
                if(type==75) {spec=.8;shine=48;}
                if(type==165) {spec=.094;shine=17;rim=.12;}
                if(type==210) {spec=.062;shine=13;rim=.13;}
                float shadow=SHADOW_ATTENUATION(i);
                float sun=saturate(.12+.88*dot(n,l));
                float key=saturate(dot(n,normalize(v+float3(-.45,.45,0))));
                float3 ambient=lerp(float3(.54,.40,.38),float3(.77,.83,.93),n.y*.5+.5);
                float3 lighting=(ambient+.175*key)*_SkyTint.rgb+sun*_LightColor0.rgb*shadow;
                float3 lit=albedo*lighting*(type==255 || type==245?.84:1);
                float edge=pow(1-saturate(dot(n,v)),3);
                lit+=edge*rim*(.4+.6*saturate(n.y)) * float3(1,.82,.64);
                lit+=spec*pow(saturate(dot(n,normalize(l+v))),shine)*shadow*_LightColor0.rgb;
                #if PAINTED
                // A warm interior glow behind dark, cool glass after dusk.
                float glass=smoothstep(.03,.12,albedo.b-albedo.r)*(1-smoothstep(.35,.57,albedo.g));
                float on=step(.38,frac(sin(dot(floor(i.world.xyz*float3(1.6,1.2,1.6)),float3(41,13,89)))*314));
                lit+=float3(1,.61,.24)*glass*on*saturate((.87-_SkyTint.r)*2.5);
                #endif
                if(_Apartment>.5) {
                    if(i.world.y<.2 && n.y>.95) {
                        [unroll] for(int j=0;j<4;j++) {
                            float3 diff=_Soles[j].xyz-i.world;
                            diff.y*=2;
                            lit*=1-.49*exp2(-dot(diff,diff)*64);
                        }
                    }
                    float glow=lamp(float3(5.46,1.46,3.12)-i.world,n)+lamp(float3(5.48,1.426,.025)-i.world,n);
                    lit+=albedo*float3(1,.6,.24)*glow*(1.3-_SkyTint.r);
                }
                return float4(lit,1);
            }
            ENDCG
        }
        // Camera depth and shadows must use the same cutouts as the foliage.
        Pass
        {
            Tags { "LightMode"="ShadowCaster" }
            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_shadowcaster
            #pragma multi_compile_local __ PAINTED
            #include "UnityCG.cginc"
            sampler2D _MainTex;
            struct varying {
                V2F_SHADOW_CASTER;
                float2 uv : TEXCOORD1;
                float finish : TEXCOORD2;
            };
            varying vert(appdata_full v) {
                varying o;
                o.uv=v.texcoord.xy;
                o.finish=v.color.a*255;
                TRANSFER_SHADOW_CASTER_NORMALOFFSET(o)
                return o;
            }
            float4 frag(varying i) : SV_Target {
                #if PAINTED
                clip(i.uv.x < -1 ? 1 : tex2D(_MainTex,i.uv).a-.36);
                #endif
                // Flat painted lettering casts no shadow.
                if(i.finish>9.5 && i.finish<17.5) discard;
                SHADOW_CASTER_FRAGMENT(i)
            }
            ENDCG
        }
    }
}
