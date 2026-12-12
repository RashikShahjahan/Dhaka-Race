extends Node3D
## Dhaka Drive weather and the original twelve-minute solar cycle.
const BIRD_SHADER := preload("res://assets/river_birds.gdshader")
const SKY_SHADER := preload("res://assets/sky.gdshader")
const RAIN_SHADER := preload("res://assets/rain.gdshader")
var night := 0.0
var day := 0.0
var sun := DirectionalLight3D.new()
var environment := Environment.new()
var _flock := MultiMeshInstance3D.new()
var _wings := ShaderMaterial.new()
var _roost: Vector3
var _course: Basis
var _sky := ShaderMaterial.new()
var _rain := ShaderMaterial.new()
var _drops := MultiMeshInstance3D.new()
var _camera: Camera3D
var _bearing := Vector3.FORWARD
var _preset := ""
var _last := Vector3(-1, -1, -1)


func setup(camera: Camera3D, arcade: bool) -> void:
	_camera = camera
	# Align the solar disc with Sadarghat when facing along the river.
	var yaw := (-1.055 if not arcade else 0.) - .346
	_bearing = Vector3(sin(yaw), 0, -cos(yaw))
	_sky.shader = SKY_SHADER
	_sky.set_shader_parameter("bearing", _bearing)
	var dome := Sky.new()
	dome.sky_material = _sky
	dome.radiance_size = Sky.RADIANCE_SIZE_128
	dome.process_mode = Sky.PROCESS_MODE_INCREMENTAL
	environment.sky = dome
	environment.background_mode = Environment.BG_SKY
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	environment.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	environment.ambient_light_sky_contribution = 0.32
	environment.tonemap_mode = Environment.TONE_MAPPER_ACES
	environment.tonemap_white = 4.6
	environment.fog_enabled = true
	environment.fog_mode = Environment.FOG_MODE_DEPTH
	environment.fog_depth_begin = 3.0
	environment.fog_depth_curve = 1.35
	environment.fog_sky_affect = 0.0
	environment.fog_aerial_perspective = 0.16
	environment.fog_sun_scatter = 0.055
	environment.glow_blend_mode = Environment.GLOW_BLEND_MODE_ADDITIVE
	environment.glow_hdr_threshold = 1.12
	environment.glow_intensity = 0.215
	environment.glow_strength = .88
	environment.adjustment_enabled = true
	environment.adjustment_contrast = 1.025
	environment.adjustment_saturation = 1.045
	environment.ssao_radius = 1.27
	environment.ssao_intensity = 1.68
	environment.ssao_power = 1.31
	environment.ssao_light_affect = .28
	var world := WorldEnvironment.new()
	world.name = "RiverAtmosphere"
	world.environment = environment
	add_child(world)
	sun.name = "Sun"
	sun.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY
	sun.directional_shadow_fade_start = .77
	sun.shadow_normal_bias = 1.62
	sun.shadow_bias = .084
	sun.shadow_blur = 1.28
	add_child(sun)
	_make_rain()
	_make_flock(arcade)
	apply("Cycle", "Clear", "High", 0.0)


func _make_flock(arcade: bool) -> void:
	# Two loose groups of river birds circle above the same quay in both maps.
	_roost = Vector3(-2, 0, 372) if arcade else Vector3(1016, 0, 10445)
	_course = Basis(Vector3.UP, 0.0 if arcade else 1.055)
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	for side: float in [-1., 1.]:
		var chest := Vector3(0, 0, -.109)
		var tail := Vector3(0, -.024, .128)
		var front := Vector3(side * .217, .092, -.126)
		var rear := Vector3(side * .196, .06, .03)
		var tip := Vector3(side * .472, .028, .056)
		for point: Vector3 in [
			chest,
			front,
			rear,
			chest,
			rear,
			tail,
			front,
			tip,
			rear,
			Vector3(0, .012, -.186),
			Vector3(side * .052, 0, 0),
			Vector3(0, -.049, .206)
		]:
			surface.add_vertex(point)
	surface.generate_normals()
	_wings.shader = BIRD_SHADER
	surface.set_material(_wings)
	var birds := MultiMesh.new()
	birds.transform_format = MultiMesh.TRANSFORM_3D
	birds.use_custom_data = true
	birds.mesh = surface.commit()
	birds.instance_count = 15
	var rng := RandomNumberGenerator.new()
	rng.seed = 886
	for i in birds.instance_count:
		var left := i < 9
		var x := float(i - 6) * .965 + rng.randf_range(-.35, .35)
		var y := (12.2 if left else 15.3) + rng.randf_range(-1.06, 1.29)
		var z := rng.randf_range(-61., -46.) if left else rng.randf_range(-72., -58.)
		var frame := Basis(Vector3.UP, rng.randf_range(-.72, -.38)).scaled(
			Vector3.ONE * rng.randf_range(1.01, 1.39)
		)
		birds.set_instance_transform(i, Transform3D(frame, Vector3(x, y, z)))
		birds.set_instance_custom_data(i, Color(rng.randf(), 0, 0, 1))
	_flock.multimesh = birds
	_flock.name = "RiverBirds"
	_flock.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_flock.extra_cull_margin = 2.0
	add_child(_flock)


func _make_rain() -> void:
	# One instanced draw call updates a field of wind-blown streaks in the GPU.
	_rain.shader = RAIN_SHADER
	var quad := QuadMesh.new()
	quad.material = _rain
	var particles := MultiMesh.new()
	particles.transform_format = MultiMesh.TRANSFORM_3D
	particles.use_custom_data = true
	particles.mesh = quad
	particles.instance_count = 4400
	var rng := RandomNumberGenerator.new()
	rng.seed = 678189
	for i in particles.instance_count:
		particles.set_instance_transform(i, Transform3D.IDENTITY)
		particles.set_instance_custom_data(i, Color(rng.randf(), rng.randf(), rng.randf(), rng.randf()))
	_drops.name = "Monsoon"
	_drops.multimesh = particles
	_drops.custom_aabb = AABB(Vector3(-26, -16, -26), Vector3(52, 34, 52))
	_drops.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_drops.visible = false
	add_child(_drops)


func _quality(value: String) -> void:
	var low := value == "Performance"
	var ultra := value == "Ultra"
	sun.shadow_enabled = not low
	sun.directional_shadow_mode = (
		DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS if ultra else DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	)
	sun.directional_shadow_blend_splits = ultra
	sun.directional_shadow_max_distance = 99.0 if ultra else 64.0
	sun.directional_shadow_split_1 = .12 if ultra else .29
	sun.directional_shadow_split_2 = .29
	sun.directional_shadow_split_3 = .55
	environment.glow_enabled = not low
	environment.ssao_enabled = ultra
	_drops.multimesh.visible_instance_count = 4400 if ultra else (1600 if low else 3200)
	_preset = value


func apply(sky: String, weather: String, quality: String, seconds: float) -> void:
	var clock := fposmod(seconds, 720.0)
	var cycle := sky == "Cycle"
	night = smoothstep(90, 150, clock) - smoothstep(330, 390, clock) if cycle else float(sky == "Night")
	day = smoothstep(390, 450, clock) - smoothstep(660, 720, clock) if cycle else float(sky == "Day")
	var storm := float(weather == "Rain")
	if _preset != quality:
		_quality(quality)
	if storm > 0:
		_drops.position = _camera.global_position if _camera.is_inside_tree() else _camera.position
		_rain.set_shader_parameter("seconds", seconds)
	_flock.visible = storm == 0.0 and night < .6
	if _flock.visible:
		var arc := seconds * .168
		var center := _course * Vector3(13 * sin(arc), 0.27 * sin(seconds * .56), 8.6 * sin(arc * 2.))
		_flock.transform = Transform3D(_course, _roost + center)
		_wings.set_shader_parameter("seconds", seconds)
	var key := Vector3(day, night, storm)
	if key.is_equal_approx(_last):
		return
	_last = key
	_drops.visible = storm > 0
	_rain.set_shader_parameter("brightness", .86 - .37 * night)
	_sky.set_shader_parameter("daylight", day)
	_sky.set_shader_parameter("night", night)
	_sky.set_shader_parameter("storm", storm)
	sun.basis = Basis.looking_at(-_bearing - Vector3.UP * (.432 + .417 * day), Vector3.UP)
	sun.light_color = Color("#ffd19e").lerp(Color("#fff6dd"), day).lerp(Color("#91b3ff"), night).lerp(
		Color("#c4ddfa"), storm * .65
	)
	sun.light_energy = (1.92 + .44 * day - 1.31 * night) * (1. - .70 * storm)
	environment.ambient_light_color = (
		Color("#eee1ff")
		. lerp(Color("#d5e7ff"), day)
		. lerp(Color("#8793e9"), night)
		. lerp(Color("#afc8e0"), storm * (1. - night))
	)
	environment.ambient_light_energy = 0.82 + .16 * day - .46 * night + .06 * storm
	environment.tonemap_exposure = .88 + .33 * night
	var mist := Color("#e99eae").lerp(Color("#bcddf0"), day).lerp(Color("#40325e"), night)
	environment.fog_light_color = mist.lerp(Color("#95a7c3").lerp(Color("#313d61"), night), storm)
	environment.fog_light_energy = .788 - .135 * night
	environment.fog_depth_end = 188. - 32. * storm - 5. * night
	environment.fog_density = .885 + .051 * storm
