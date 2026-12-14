Shader "Dhaka/Lens"
{
    Properties { _MainTex ("Scene", 2D) = "white" {} }
    SubShader
    {
        Cull Off ZWrite Off ZTest Always
        Pass
        {
            CGPROGRAM
            #pragma vertex vert_img
            #pragma fragment frag
            #pragma target 3.0
            #include "UnityCG.cginc"
            sampler2D _MainTex;
            float4 _MainTex_TexelSize, _Lens, _SkyTint;
            UNITY_DECLARE_DEPTH_TEXTURE(_CameraDepthTexture);
            float depth(float2 uv) {
                float d=SAMPLE_DEPTH_TEXTURE(_CameraDepthTexture,uv);
                if(_Lens.z>0) return LinearEyeDepth(d);
                #if defined(UNITY_REVERSED_Z)
                    d=1-d;
                #endif
                return lerp(_ProjectionParams.y,_ProjectionParams.z,d);
            }
            fixed4 frag(v2f_img i) : SV_Target {
                float2 uv=i.uv, pos=uv;
                #if UNITY_UV_STARTS_AT_TOP
                    if(_MainTex_TexelSize.y<0) pos.y=1-pos.y;
                #endif
                float z=depth(pos);
                float2 pixel=abs(_MainTex_TexelSize.xy);
                float stepSize=(_Lens.z>0?2*z*_Lens.z:_Lens.y)*pixel.y;
                float radius=min(36,.18/stepSize);
                float2 slope=float2(ddx(z),ddy(z));
                #if UNITY_UV_STARTS_AT_TOP
                    if(_MainTex_TexelSize.y>0) slope.y=-slope.y;
                #endif
                float3 normal=normalize(float3(slope,stepSize));
                float occ=0;
                float blur=smoothstep(1.1,5,abs(_Lens.x-z))*(1-smoothstep(4,10,_Lens.y))*pixel.y*2.9;
                if(_Lens.z>0) blur*=.22;
                float3 color=tex2D(_MainTex,uv).rgb;
                float2 dir=float2(.6,.8);
                [unroll] for(int k=1;k<=16;k++) {
                    dir=mul(float2x2(-.73737,-.67549,.67549,-.73737),dir);
                    float2 offset=dir*(1+radius*(k/16.0));
                    float dz=z-depth(pos+pixel*offset);
                    float3 delta=float3(offset*stepSize,dz);
                    occ+=max(0,dot(normal,normalize(delta))-.12)*saturate(1-length(delta)*2.5);
                    color+=tex2D(_MainTex,uv+dir*sqrt(k/16.0)*blur*float2(_ScreenParams.y/_ScreenParams.x,1)).rgb;
                }
                color/=17;
                color*=1-min(.38,occ*.065);
                if(_Lens.z>0) {
                    float elevation=_Lens.w+(uv.y*2-1)*_Lens.z*sqrt(saturate(1-_Lens.w*_Lens.w));
                    float3 sky=lerp(float3(1,.91,.75),float3(.42,.78,.95),smoothstep(-.09,.3,elevation));
                    sky*=lerp(float3(.09,.13,.28),1,saturate((_SkyTint.r-.53)*2.33));
                    color=lerp(color,sky,smoothstep(2,31,z-_Lens.x));
                }
                color*=1-.36*dot(uv-.5,uv-.5);
                return float4(color,1);
            }
            ENDCG
        }
    }
}
