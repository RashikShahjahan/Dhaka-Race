shader_type spatial;
render_mode cull_disabled;

uniform bool paint = false;
uniform vec3 tint : source_color = vec3(.62, .53, .46);
uniform float rain = 0.;
varying vec2 ground_position;

float hash(vec2 p) {
	vec3 q = fract(p.xyx * .1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

void vertex() {
	ground_position = (MODEL_MATRIX * vec4(VERTEX, 1.)).xz;
}

void fragment() {
	float aggregate = hash(floor(ground_position * 91.));
	float wear = hash(floor(ground_position * 5.1));
	float filter_width = max(length(fwidth(ground_position)), .002);
	aggregate = mix(aggregate, .5, smoothstep(.008, .043, filter_width));
	if (paint) {
		// Tyres reveal streaks of asphalt through the thermoplastic road paint.
		float chipped = smoothstep(.13, .44, wear * .54 + aggregate * .46);
		ALBEDO = mix(vec3(.026, .023, .021), tint, .30 + .70 * chipped);
		ALBEDO *= 1. - .18 * rain;
		ROUGHNESS = .87 - .35 * rain;
	} else {
		vec2 slab = UV / vec2(1.27, .79);
		slab.x += mod(floor(slab.y), 2.) * .5;
		vec2 distance_to_edge = .5 - abs(fract(slab) - .5);
		float seam_distance = min(distance_to_edge.x, distance_to_edge.y);
		float seam = 1. - smoothstep(.006, .019 + filter_width, seam_distance);
		seam *= 1. - smoothstep(.06, .25, filter_width);
		float shade = .83 + .25 * hash(floor(slab)) + .17 * (aggregate - .5);
		ALBEDO = tint * shade * (1. - .39 * seam) * (1. - rain * (.22 + .18 * wear));
		ROUGHNESS = .88 - .30 * rain;
	}
}
