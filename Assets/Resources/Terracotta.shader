Shader "Dhaka/Terracotta"
{
    SubShader
    {
        Tags { "RenderType"="Opaque" }
        Pass
        {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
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
            };
            varying vert(appdata_full v) {
                varying o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.normal = UnityObjectToWorldNormal(v.normal);
                o.color = v.color;
                TRANSFER_SHADOW(o)
                return o;
            }
            float4 _SkyTint;
            fixed4 frag(varying i) : SV_Target {
                float3 n = normalize(i.normal);
                float sun = saturate(dot(n, _WorldSpaceLightPos0.xyz));
                float3 ambient = _SkyTint.rgb * (0.77 + .13*n.y + .055*n.x);
                float3 lit = i.color.rgb * (ambient + sun * _LightColor0.rgb * SHADOW_ATTENUATION(i));
                return float4(lerp(lit,i.color.rgb,1-i.color.a),1);
            }
            ENDCG
        }
        UsePass "Legacy Shaders/VertexLit/SHADOWCASTER"
    }
}
