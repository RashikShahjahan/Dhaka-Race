extends Node3D

var _beams: Array[SpotLight3D] = []
var _trails: Array[CPUParticles3D] = []
var _rear := OmniLight3D.new()
var _mist := StandardMaterial3D.new()
var _kind := "foot"


func _ready() -> void:
	var falloff := Gradient.new()
	falloff.offsets = PackedFloat32Array([0.0, 0.27, 0.75, 1.0])
	falloff.colors = PackedColorArray([Color(1, 1, 1, 0.54), Color(1, 1, 1, 0.29), Color(1, 1, 1, 0.02), Color(1, 1, 1, 0)])
	var sprite := GradientTexture2D.new()
	sprite.gradient = falloff
	sprite.width = 48
	sprite.height = 48
	sprite.fill = GradientTexture2D.FILL_RADIAL
	sprite.fill_from = Vector2(0.5, 0.5)
	sprite.fill_to = Vector2(1, 0.5)
	_mist.albedo_texture = sprite
	_mist.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES
	_mist.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	_mist.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	_mist.vertex_color_use_as_albedo = true
	_mist.proximity_fade_enabled = true
	_mist.proximity_fade_distance = 0.35
	var mist_mesh := QuadMesh.new()
	mist_mesh.size = Vector2(0.78, 0.78)
	mist_mesh.material = _mist
	var lifetime := Gradient.new()
	lifetime.offsets = PackedFloat32Array([0.0, 0.18, 1.0])
	lifetime.colors = PackedColorArray([Color(1, 1, 1, 0), Color.WHITE, Color(1, 1, 1, 0)])
	for side: float in [-1.0, 1.0]:
		var beam := SpotLight3D.new()
		beam.light_color = Color("fff3db")
		beam.spot_range = 31.0
		beam.spot_angle = 26.0
		beam.spot_attenuation = 0.82
		beam.spot_angle_attenuation = 1.16
		beam.rotation = Vector3(-0.117, -side * 0.043, 0.0)
		beam.visible = false
		add_child(beam)
		_beams.append(beam)
		var trail := CPUParticles3D.new()
		trail.emitting = false
		trail.amount = 30
		trail.lifetime = 0.69
		trail.local_coords = false
		trail.direction = Vector3(side * 0.25, 0.34, 1.0)
		trail.spread = 21.0
		trail.gravity = Vector3(0, -1.25, 0)
		trail.initial_velocity_min = 1.0
		trail.initial_velocity_max = 4.0
		trail.scale_amount_min = 0.27
		trail.scale_amount_max = 0.81
		trail.color_ramp = lifetime
		trail.mesh = mist_mesh
		trail.layers = 4
		trail.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(trail)
		_trails.append(trail)
	_rear.light_color = Color("ff321b")
	_rear.omni_range = 3.2
	_rear.omni_attenuation = 1.5
	_rear.light_specular = 0.15
	_rear.visible = false
	add_child(_rear)


func set_vehicle(kind: String, width: float, extent: float) -> void:
	_kind = kind
	var front := extent + (1.05 if kind in ["coupe", "bus", "police", "sedan", "taxi"] else 0.48)
	var height := 0.84 if kind in ["bus", "bike", "cng"] else 0.59
	for i in _beams.size():
		var side := -1.0 if i == 0 else 1.0
		_beams[i].position = Vector3(side * width * 0.63, height, -front)
		_trails[i].position = Vector3(side * width * 0.76, 0.13, extent * 1.12)
		_trails[i].emitting = false
		_trails[i].restart(true)
	_rear.position = Vector3(0, 0.34, front + 0.12)


func set_frozen(frozen: bool) -> void:
	var mode := Node.PROCESS_MODE_DISABLED if frozen else Node.PROCESS_MODE_INHERIT
	if process_mode == mode:
		return
	process_mode = mode
	# CPUParticles3D requests another frame even when processing is paused.
	# Keep the existing spray visible and stop just that redraw request.
	for trail in _trails:
		RenderingServer.instance_geometry_set_flag(
			trail.get_instance(), RenderingServer.INSTANCE_FLAG_DRAW_NEXT_FRAME_IF_VISIBLE, not frozen
		)


func show_drive(night: float, wetness: float, speed: float, drift: float, braking: bool, quality: String) -> void:
	var motorized := _kind not in ["foot", "rickshaw"]
	var light := maxf(smoothstep(0.12, 0.63, night), wetness * 0.8)
	var spray := wetness * smoothstep(2.0, 16.0, speed)
	var rubber := drift * smoothstep(6.0, 13.0, speed) * (1.0 - wetness)
	var plume := maxf(spray, rubber * 0.55)
	for i in _beams.size():
		var beam := _beams[i]
		beam.visible = motorized and light > 0.025 and (_kind != "bike" or i == 0)
		beam.light_energy = light * (4.7 if _kind == "bike" else 3.9)
		var trail := _trails[i]
		trail.emitting = _kind != "foot" and plume > 0.06 and quality != "Performance" and (_kind != "bike" or i == 0)
		if trail.emitting:
			var tint := Color(0.71, 0.77, 0.8, 0.72).lerp(Color(0.78, 0.86, 0.91, 0.91), wetness)
			tint.a *= plume * 0.62
			trail.color = tint
			trail.initial_velocity_max = minf(6.0, 1.9 + speed * 0.18)
	_rear.visible = motorized and quality != "Performance" and (braking or light > 0.15)
	_rear.light_energy = (0.19 + light * 0.32 + (1.2 if braking else 0.0)) * (0.75 + wetness * 0.25)
