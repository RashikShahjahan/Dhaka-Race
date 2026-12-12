shader_type spatial;
render_mode blend_add, unshaded, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;

uniform float seconds;
uniform float brightness = 1.0;
uniform float intensity = 1.0;
varying float energy;
void vertex() {
	// Drop positions wrap in world space, so they streak past the camera as it moves.
	vec4 seed = INSTANCE_CUSTOM;
	vec3 center = seed.xyz * vec3(35.,14.,35.);
	float gust = sin(seconds * .71 + seed.z * 2.);
	center.x -= seconds * 2.21 + gust * 1.24;
	center.y -= seconds * (16. + seed.w * 6.1);
	center.xz = mod(center.xz-CAMERA_POSITION_WORLD.xz+17.5,35.) - 17.5 + CAMERA_POSITION_WORLD.xz;
	center.y = mod(center.y - CAMERA_POSITION_WORLD.y + 5., 14.) + CAMERA_POSITION_WORLD.y - 5.;
	vec3 view = (VIEW_MATRIX*vec4(center,1.)).xyz;
	float d = length(view);
	vec3 shaft = (VIEW_MATRIX * vec4(.14 + gust * .058, 1., .022, 0.)).xyz;
	view += shaft * VERTEX.y * (.14 + .24 * seed.w + .14 * intensity);
	view.x += VERTEX.x * (.004 + .00091 * d);
	POSITION = PROJECTION_MATRIX*vec4(view,1.);
	float above_ground = smoothstep(.035, .32, center.y);
	energy = (.086 + .18 * seed.w) * above_ground * intensity * smoothstep(.46, 2.4, d) * (1. - smoothstep(10., 18., d));
}
void fragment() {
	float taper = max(0., 1. - abs(UV.x*2.-1.));
	ALBEDO = vec3(.689,.827,1.0)*brightness;
	ALPHA = energy*taper*(1.-UV.y*.79);
}
