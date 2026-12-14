Shader "Dhaka/StreetGround"
{
    Properties { _MainTex ("Surface", 2D) = "white" {} }
    SubShader
    {
        Pass
        {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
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
            float4 _SkyTint;
            float4 _Map;
            fixed4 frag(varying i) : SV_Target {
                float2 p=i.worldXZ;
                float3 landSample=tex2D(_MainTex,p*_Map.z+_Map.xy).rgb;
                float water=smoothstep(.025,.11,landSample.b-landSample.r);
                float park=smoothstep(.07,.23,landSample.g-landSample.r);
                float3 base=lerp(float3(.87,.81,.63),float3(.53,.76,.42),park);
                float2 tile=abs(frac(p*.67)-.5);
                base-=.023*smoothstep(.476,.495,max(tile.x,tile.y));
                float ripple=sin(p.y*5+sin(p.x*1.4)+_Map.w)*sin(p.x*1.3+_Map.w);
                base=lerp(base,float3(.22,.68,.73)+.19*smoothstep(.75,.95,ripple),water);
                return float4(base*_SkyTint.rgb*(.74+.31*SHADOW_ATTENUATION(i)),1);
            }
            ENDCG
        }
    }
}
