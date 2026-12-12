shader_type spatial;
render_mode unshaded,cull_disabled;

uniform float seconds = 0.0;
void vertex() {
	float t = seconds + 41.3 * INSTANCE_CUSTOM.x;
	float span = abs(VERTEX.x);
	float beat = sin(11.8*t);
	float glide = smoothstep(-.42,.36,sin(t*1.46));
	float flap = mix(.29, beat, glide);
	VERTEX.y += span*(.32*flap + .16*span*sin(11.8*t-.37)*glide);
	VERTEX.x *= 1.-.09*glide*beat*beat;
	VERTEX.y += .102*sin(t*1.79) + .26*cos(t*.81);
	VERTEX.z += .61*sin(.92*t);
}
void fragment() {
	ALBEDO = vec3(.018,.011,.024);
}
