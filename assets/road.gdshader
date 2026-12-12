shader_type spatial;
render_mode cull_disabled, specular_schlick_ggx;
uniform sampler2D asphalt : source_color,repeat_enable,filter_linear_mipmap_anisotropic;
uniform sampler2D grain : hint_normal,repeat_enable,filter_linear_mipmap_anisotropic;
uniform sampler2D reflection : filter_linear,repeat_disable;
uniform bool reflect_city = true;
uniform bool water = false;
uniform float rain=0.;
uniform float night=0.;
varying vec3 world;
float hash(vec2 v){
	vec3 r=fract(v.xyx*.1031);
	r+=dot(r,r.yzx+33.33);
	return fract((r.x+r.y)*r.z);
}
float noise(vec2 p){
	vec2 t=floor(p),f=fract(p); f=f*f*(3.-2.*f);
	return mix(mix(hash(t),hash(t+vec2(1,0)),f.x),mix(hash(t+vec2(0,1)),hash(t+vec2(1)),f.x),f.y);
}
void vertex(){
	world=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	vec2 p=world.xz;
	vec2 uv=vec2(SCREEN_UV.x,1.-SCREEN_UV.y);
	float edge=1.-abs(dot(VIEW,NORMAL));
	if(water){
		vec2 wave=vec2(noise(p*vec2(.42,1.91)+TIME*.45), noise(p*vec2(.75,3.13)-TIME*.67))-.5;
		vec3 base=mix(vec3(.041,.105,.18),vec3(.009,.02,.05),night);
		vec3 r=texture(reflection,clamp(uv+wave*vec2(.036,.078),vec2(.001),vec2(.999))).rgb;
		ALBEDO=base;
		EMISSION=(reflect_city? r*vec3(.77,.68,.79):base)*(.18+edge*.37);
		ROUGHNESS=.32+wave.y*.21;
		METALLIC=.24;
	}else{
		vec2 tile=p/6.;
		vec3 stone=texture(asphalt,tile).rgb;
		vec2 g=texture(grain,tile).rg*2.-1.;
		float pool=.55*noise(p*.46)+.28*noise(p*1.43)+.17*noise(p*4.53);
		float wet=smoothstep(.41,.71,pool+rain*.155-stone.r*.16);
		vec2 offset=g*(.017-.014*wet)+(vec2(noise(p*3.),noise(p*9.))-.5)*.005;
		if(rain>.5){
			vec2 cell=p*2.39;
			vec2 id=floor(cell);
			vec2 drop=fract(cell)-.25-.5*vec2(hash(id),hash(id+93.));
			float age=fract(TIME*1.56+hash(id+27.));
			offset+=drop*.049*(1.-age)*(1.-smoothstep(.0,.055,abs(length(drop)-age*.35)))*wet;
		}
		vec2 at=clamp(uv+offset,vec2(.002),vec2(.998));
		vec2 blur=vec2(.0008,.0058)*(1.-wet);
		vec3 r=texture(reflection,at).rgb*.48+.26*(texture(reflection,at+blur).rgb+texture(reflection,at-blur).rgb);
		float gain=.041+.16*pow(edge,3.)+wet*(.15+.26*edge)+rain*.067;
		ALBEDO=(stone*.49+.018)*vec3(.84,.87,1.)*(1.-wet*.49);
		ROUGHNESS=.82-wet*.44;
		SPECULAR=.28;
		EMISSION=reflect_city?r*gain:vec3(0.);
	}
}
