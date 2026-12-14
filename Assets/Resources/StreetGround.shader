Shader "Dhaka/StreetGround"
{
    Properties
    {
        _MainTex ("Surface", 2D) = "white" {}
        _Opacity ("Opacity", Range(0,1)) = 1
        _DepthTest ("Depth", Int) = 4
        _DepthWrite ("Write", Int) = 1
    }
    SubShader
    {
        Tags { "RenderType"="Opaque" }
        Pass
        {
            Tags { "LightMode"="ForwardBase" }
            ZTest [_DepthTest]
            ZWrite [_DepthWrite]
            Blend SrcAlpha OneMinusSrcAlpha
            CGPROGRAM
            #pragma target 3.0
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fwdbase nolightmap nodirlightmap nodynlightmap novertexlight
            #include "UnityCG.cginc"
            #include "AutoLight.cginc"
            struct varying {
                float4 pos : SV_POSITION;
                float2 worldXZ : TEXCOORD0;
                SHADOW_COORDS(1)
            };
            varying vert(appdata_full v) {
                varying o;
                o.pos=UnityObjectToClipPos(v.vertex);
                o.worldXZ=mul(unity_ObjectToWorld,v.vertex).xz;
                TRANSFER_SHADOW(o)
                return o;
            }
            sampler2D _MainTex;
            float4 _SkyTint, _Map;
            float _Opacity;
            float noise(float2 p) {
                float2 f=frac(p);
                f=f*f*(3-2*f);
                float2 c=floor(p);
                float4 u=c.x+float4(0,1,0,1),v=c.y+float4(0,0,1,1);
                float4 h=frac(sin(u*17.7+v*81.3)*173.57);
                return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
            }
            fixed4 frag(varying i) : SV_Target {
                float2 p=i.worldXZ;
                float2 uv=p*_Map.z+_Map.xy;
                float3 data=tex2D(_MainTex,uv).rgb;
                float high=smoothstep(62,104,unity_OrthoParams.y);
                float rough=noise(p*.36)*.46+noise(p*.083)*.54;
                float2 q=mul(float2x2(.83,-.56,.56,.83),p);
                float farmland=.67*noise(q*.0025)+.23*noise(p*.006)+.1*noise(q*.019);
                rough=lerp(rough,farmland,smoothstep(84,360,unity_OrthoParams.y));
                // Filter the coverage field before taking the shoreline contour.
                float2 dx=float2(.62/4096,0),dy=dx.yx;
                float shore=data.r*.4+.15*(tex2D(_MainTex,uv+dx).r+tex2D(_MainTex,uv-dx).r+
                    tex2D(_MainTex,uv+dy).r+tex2D(_MainTex,uv-dy).r);
                float water=smoothstep(.5,.69,shore+.08*(rough-.5));
                float park=smoothstep(.16,.42,shore)*(1-smoothstep(.49,.54,shore));
                float3 dry=lerp(float3(.62,.60,.43),float3(.90,.83,.72),rough);
                float3 base=lerp(dry,float3(.29,.61,.37)+rough*.15,park);
                float sky=noise(p*float2(.19,.7)+float2(.17,.25)*_Map.w);
                float waves=sin(p.y*21+sky*8+sin(p.x*2.3)+_Map.w*2)*sin(p.x*4.1+sky*5+_Map.w);
                float3 river=lerp(float3(.10,.38,.46),float3(.22,.67,.65),rough*.55+sky*.45);
                river+=(.34*smoothstep(.81,.99,waves)*sky+.08*sky)*(1-high);
                river+=float3(.15,.16,.1)*(1-smoothstep(.64,.94,shore));
                base=lerp(base,river,water);
                float3 atlas=lerp(base,float3(.82,.69,.56),saturate(data.b*4));
                atlas=lerp(atlas,float3(.98,.95,.84),saturate(data.g*2.5));
                atlas=lerp(atlas,float3(.95,.56,.24),smoothstep(.49,.79,data.g));
                base=lerp(base,atlas,high);
                float edge=min(min(uv.x,uv.y),min(1-uv.x,1-uv.y));
                float rural=(1-smoothstep(.005,.18,data.g+data.b+data.r))*smoothstep(95,540,unity_OrthoParams.y);
                float3 fields=lerp(float3(.45,.59,.46),float3(.66,.73,.57),farmland);
                float2 dist=min(uv-float2(.173,.032),float2(.847,.989)-uv);
                float border=smoothstep(0,.07,min(dist.x,dist.y)+.024*(farmland-.5));
                float coverage=lerp(smoothstep(-.05,.035,edge),border,smoothstep(320,1000,unity_OrthoParams.y));
                base=lerp(fields,base,coverage*(1-.7*rural));
                return float4(base*lerp(_SkyTint.rgb,1,high*.67)*lerp(.64+.37*SHADOW_ATTENUATION(i),1,high),_Opacity);
            }
            ENDCG
        }
        UsePass "Legacy Shaders/VertexLit/SHADOWCASTER"
    }
}
