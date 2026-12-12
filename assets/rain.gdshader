shader_type spatial;
render_mode blend_add, unshaded, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;

uniform float seconds;
uniform float brightness = 1.0;
varying float energy;
void vertex() {
	// Drop positions wrap in world space, so they streak past the camera as it moves.
	vec4 seed = INSTANCE_CUSTOM;
	vec3 center = seed.xyz * vec3(35.,14.,35.);
	center.x -= seconds*1.76;
	center.y -= seconds*(15. + seed.w*5.1);
	center.xz = mod(center.xz-CAMERA_POSITION_WORLD.xz+17.5,35.) - 17.5 + CAMERA_POSITION_WORLD.xz;
	center.y = mod(center.y,14.) + min(0.,CAMERA_POSITION_WORLD.y-3.);
	vec3 view = (VIEW_MATRIX*vec4(center,1.)).xyz;
	float d = length(view);
	vec3 shaft = (VIEW_MATRIX * vec4(.11,1.,.022,0.)).xyz;
	view += shaft*VERTEX.y*(.192+.265*seed.w);
	view.x += VERTEX.x*(.006+.0012*d);
	POSITION = PROJECTION_MATRIX*vec4(view,1.);
	energy = (.103+.19*seed.w)*smoothstep(.44,2.6,d)*(1.-smoothstep(10.,18.,d));
}
void fragment() {
	float taper = max(0., 1. - abs(UV.x*2.-1.));
	ALBEDO = vec3(.689,.827,1.0)*brightness;
	ALPHA = energy*taper*(1.-UV.y*.79);
}
