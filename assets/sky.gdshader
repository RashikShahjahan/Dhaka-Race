shader_type sky;
render_mode disable_fog;

// World-space bearings are shared with the directional light and the river view.
uniform vec3 bearing = vec3(-0.35,0.0,-0.936);
uniform float daylight = 0.0;
uniform float night = 0.0;
uniform float storm = 0.0;

float hash2(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * vec3(.1031,.1030,.0973));
	q += dot(q, q.yxz + 33.33);
	return fract((q.x + q.y) * q.z);
}
float noise2(vec2 p) {
	vec2 a = floor(p);
	vec2 f = fract(p);
	f = f*f*(3.0-2.0*f);
	return mix(mix(hash2(a),hash2(a+vec2(1.,0.)),f.x),
		mix(hash2(a+vec2(0.,1.)),hash2(a+vec2(1.)),f.x),f.y);
}
float cloud_banks(vec2 p) {
	mat2 wind = mat2(vec2(1.74,1.01),vec2(-1.01,1.74));
	float f = .51*noise2(p);
	p = wind*p+vec2(7.2,18.);
	f += .25*noise2(p);
	p = wind*p+vec2(21.,-1.);
	f += .129*noise2(p);
	p = wind*p;
	f += .072*noise2(p);
	f += .039*noise2(wind*p);
	return f;
}
void sky() {
	vec3 d = normalize(EYEDIR);
	float h = max(0., d.y);
	vec3 sun = normalize(bearing + vec3(0.,.16 + .45*daylight,0.));
	float delta = length(d-sun);
	float lunar = length(d-normalize(bearing+vec3(0.,.228,0.)));
	float low = smoothstep(.036,.19,h);
	vec3 plum = mix(vec3(1.537,.56,.158),vec3(1.03,.142,.223),smoothstep(0.,.186,h));
	plum = mix(plum,vec3(.157,.033,.258),smoothstep(.114,.302,h));
	plum = mix(plum,vec3(.035,.099,.267),smoothstep(.32,.73,h));
	vec3 noon = mix(vec3(.68,.913,1.29),vec3(.046,.208,.675),smoothstep(.005,.402,h));
	vec3 dark = mix(vec3(.119,.043,.152),vec3(.004,.011,.056),smoothstep(0.,.39,h));
	vec3 clouds = mix(vec3(.277,.368,.534),vec3(.033,.068,.154),smoothstep(.01,.55,h));
	if (!AT_CUBEMAP_PASS && d.y > .002) {
		// Two wind-sheared strata with perspective compression toward the horizon.
		vec2 uv = vec2(dot(d,vec3(-bearing.z,0.,bearing.x)),dot(d,bearing));
		uv /= h+.077;
		vec2 p = uv*vec2(1.83,3.64)+vec2(1.7,7.25);
		float f = cloud_banks(p);
		float a = smoothstep(.405,.729,f)*low;
		float w = noise2(uv*vec2(2.1,12.2) + .8*f);
		float cirrus = smoothstep(.43,.89,w)*smoothstep(.012,.158,h);
		vec3 lining = mix(vec3(1.68,.74,.503),vec3(.35,.14,.256),smoothstep(.354,.72,f));
		plum = mix(plum,lining,a*.75) + vec3(.15,.088,.062)*cirrus;
		noon = mix(noon,vec3(1.57,1.6,1.65),a*.71+cirrus*.089);
		dark += a*vec3(.014,.026,.065);
		clouds += vec3(.29,.316,.37)*(.508-f)*low;
		if (night > .005) {
			vec2 field = d.xz / (d.y+.8) * 252.;
			float star = hash2(floor(field));
			float dist = length(fract(field)-.5);
			dark += vec3(.9,.92,1.)*smoothstep(.987,.999,star)*(1.-smoothstep(.01,.18,dist))*low*(1.-a);
		}
	}
	vec3 c = mix(plum,noon,daylight);
	c += vec3(1.918,.82,.227)*exp(-delta*8.)+vec3(1.85,1.43,.62)*exp(-delta*23.);
	c += vec3(7.,5.4,3.9)*(1.-smoothstep(.055,.057,delta));
	dark += vec3(.23,.41,.65)*exp(-lunar*11.);
	dark += vec3(1.7,2.05,2.47)*(1.-smoothstep(.032,.034,lunar));
	c = mix(c,dark,night);
	c = mix(c,clouds*(1.-.81*night),.974*storm);
	// A dark lower hemisphere limits excessive bounce on underbodies.
	c *= mix(.135,1.,smoothstep(-.245,-.003,d.y));
	if (AT_CUBEMAP_PASS) {
		// Capture a muted silhouette of the riverbank for vehicle glass and polished metal.
		// The normal sky pass leaves the skyline to the actual meshes in the scene.
		float sector = floor(atan(d.x,d.z)*18.0);
		float ridge = hash2(vec2(sector,10.4));
		float roof = .068 + .191*ridge;
		float city = 1. - smoothstep(roof-.008,roof+.008,d.y);
		vec3 facade = mix(vec3(.049,.026,.073),vec3(.235,.161,.154),ridge);
		facade *= mix(.39,1.,smoothstep(-.46,.03,d.y))*(1.-.79*night);
		c = mix(c*.68,facade,city);
	}
	COLOR = c;
}
