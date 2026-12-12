shader_type spatial;
render_mode cull_disabled, specular_schlick_ggx;
global uniform float city_time;
uniform sampler2D asphalt : source_color,repeat_enable,filter_linear_mipmap_anisotropic;
uniform sampler2D grain : hint_normal,repeat_enable,filter_linear_mipmap_anisotropic;
uniform sampler2D reflection : filter_linear,repeat_disable;
uniform bool reflect_city = true;
uniform bool water = false;
uniform float rain=0.;
uniform float night=0.;
varying vec3 world;

float hash(vec2 v) {
	vec3 r = fract(v.xyx * .1031);
	r += dot(r, r.yzx + 33.33);
	return fract((r.x + r.y) * r.z);
}

float noise(vec2 p) {
	vec2 t = floor(p);
	vec2 f = fract(p);
	f = f * f * (3. - 2. * f);
	return mix(mix(hash(t), hash(t + vec2(1, 0)), f.x), mix(hash(t + vec2(0, 1)), hash(t + vec2(1)), f.x), f.y);
}

void vertex() {
	world = (MODEL_MATRIX * vec4(VERTEX, 1.)).xyz;
}

void fragment() {
	vec2 p = world.xz;
	vec2 reflected_uv = vec2(SCREEN_UV.x, 1. - SCREEN_UV.y);
	float grazing = 1. - abs(dot(VIEW, NORMAL));
	if (water) {
		// Long wind waves carry finer ripples over the sediment-rich water.
		vec2 phase = vec2(dot(p, vec2(.88, .32)), dot(p, vec2(-.67, 1.36)));
		vec2 swell = sin(phase + city_time * vec2(1.7, -2.15));
		vec2 ripple = vec2(noise(p * vec2(.71, 2.82) + city_time * .62), noise(p * vec2(1.35, 2.19) - city_time * .38)) - .5;
		vec2 wave = swell * vec2(.031, .048) + ripple * (.26 + .16 * rain);
		NORMAL = normalize(NORMAL + mat3(VIEW_MATRIX) * vec3(wave.x, 0., wave.y));
		vec3 base = mix(vec3(.036, .116, .113), vec3(.007, .024, .052), night);
		base *= .90 + noise(p * .22 + city_time * .08) * .22;
		ALBEDO = base;
		ROUGHNESS = .23 + .17 * rain + abs(ripple.y) * .11;
		METALLIC = .19;
		if (reflect_city) {
			vec2 at = clamp(reflected_uv + wave * vec2(.071, .129), vec2(.002), vec2(.998));
			vec3 reflected = texture(reflection, at).rgb;
			EMISSION = reflected * vec3(.63, .76, .79) * (.10 + .49 * pow(grazing, 2.));
		}
	} else {
		vec2 tile = p / 6.;
		vec3 stone = texture(asphalt, tile).rgb;
		vec2 grain_normal = texture(grain, tile).rg * 2. - 1.;
		float patch = noise(p * .092);
		float wet = 0.;
		if (rain > 0.) {
			float low_spots = .71 * noise(p * .51) + .29 * noise(p * 1.83);
			float basin = smoothstep(.48, .78, low_spots + rain * .21 - stone.r * .13);
			wet = rain * mix(.14, 1., basin);
		}
		float surface_bump = .18 - .15 * wet;
		NORMAL = normalize(NORMAL + mat3(VIEW_MATRIX) * vec3(grain_normal.x, 0., grain_normal.y) * surface_bump);
		ALBEDO = (stone * .53 + .022) * vec3(.85, .90, 1.) * (.76 + .39 * patch) * (1. - wet * .52);
		ROUGHNESS = .89 - wet * .64;
		SPECULAR = .31;
		if (reflect_city) {
			vec2 offset = grain_normal * (.012 - .011 * wet);
			if (rain > .06) {
				vec2 cell = p * 2.14;
				vec2 id = floor(cell);
				vec2 drop = fract(cell) - .25 - .5 * vec2(hash(id), hash(id + 93.));
				float age = fract(city_time * 1.81 + hash(id + 27.));
				float ring = 1. - smoothstep(.006, .045, abs(length(drop) - age * .39));
				offset += drop * .071 * (1. - age) * ring * wet;
			}
			vec2 at = clamp(reflected_uv + offset, vec2(.002), vec2(.998));
			vec2 blur = vec2(.0012, .0064) * (1. - wet);
			vec3 reflected = texture(reflection, at).rgb * .50;
			reflected += .25 * (texture(reflection, at + blur).rgb + texture(reflection, at - blur).rgb);
			float gain = .012 + .071 * pow(grazing, 3.) + wet * (.20 + .31 * grazing);
			EMISSION = reflected * gain;
		}
	}
}
