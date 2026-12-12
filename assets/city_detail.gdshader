shader_type spatial;
global uniform float city_time;
render_mode cull_disabled;

uniform sampler2D atlas : source_color, filter_linear_mipmap_anisotropic, repeat_disable, hint_default_white;
uniform bool canopy = false;
uniform bool lamp = false;
uniform int window_atlas = 0;
uniform float alpha_cutoff = 0.;
uniform float night = 0.;
uniform float rain = 0.;
varying vec3 local_position;
varying float seed;

float hash(vec2 p) {
	vec3 q = fract(p.xyx * .1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

void vertex() {
	local_position = VERTEX;
	seed = hash(floor(MODEL_MATRIX[3].xz));
	if (canopy) {
		// Leave roots planted and bend the upper foliage with two wind frequencies.
		float lift = smoothstep(.9, 11., local_position.y);
		float gust = sin(city_time * 1.23 + seed * 6.28 + local_position.y * .25);
		float flutter = sin(city_time * 3.21 + seed * 13. + local_position.x * .68);
		VERTEX.xz += vec2(gust + .28 * flutter, .52 * flutter - .27 * gust)
			* lift * (.13 + rain * .37);
	}
}

void fragment() {
	vec4 texel = texture(atlas, UV);
	vec3 base = COLOR.rgb * texel.rgb;
	if (texel.a < alpha_cutoff) {
		discard;
	}
	ALBEDO = base * (1. - rain * (canopy ? .085 : .11));
	ROUGHNESS = canopy ? .92 : .80 - .15 * rain;
	if (lamp) {
		EMISSION = vec3(2.75, 1.49, .58) * max(smoothstep(.06, .52, night), rain * .44);
	}
	if (window_atlas > 0 && night > .02 && UV.y > .54) {
		float cool_glass = smoothstep(.015, .086, texel.b - texel.r);
		float glow = 0.;
		vec2 room;
		if (window_atlas == 1 && UV.y > .594) {
			// Old Dhaka's facade atlases use four bays. The cool panes share
			// a palette distinct from their plaster, sills, and metalwork.
			room = floor(vec2(UV.x * 4., (local_position.y - 3.60) / 3.));
			glow = cool_glass * smoothstep(.022, .073, texel.b);
		} else if (window_atlas == 2) {
			room = floor(vec2(UV.x * 12., (UV.y - .53) * 25.6));
			float baked_lamp = smoothstep(.05, .18, texel.r - texel.b);
			glow = baked_lamp * .63 + cool_glass * smoothstep(.06, .16, texel.b) * .52;
		} else {
			room = floor(vec2((local_position.x + 7.44) / 2.48, (local_position.y - 3.7) / 3.));
			glow = cool_glass * smoothstep(.024, .090, texel.b) * .69;
		}
		float occupied = smoothstep(.63, .86, hash(room + seed * 203.));
		vec3 bulb = mix(vec3(1.34, .56, .19), vec3(.35, .79, 1.17), step(.76, hash(room + seed * 31.)));
		float window_light = glow * occupied * smoothstep(.06, .64, night);
		EMISSION = bulb * window_light;
		ROUGHNESS = mix(ROUGHNESS, .35, glow * .44);
	}
}
