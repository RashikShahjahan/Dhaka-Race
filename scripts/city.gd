extends Node3D
## Build the nearby road surface and dress the original street graph in metres.
## Props are reused across adjacent neighbourhoods. The reflection pass never
## sees its own road, water or markings (all of these use layer 2).
const PLANAR = preload("res://assets/road.gdshader")
const STREET_DETAIL = preload("res://assets/street_detail.gdshader")
const CITY_DETAIL = preload("res://assets/city_detail.gdshader")
const SIZE := {
	"palace": 34.0, "mosque": 24.0, "parliament": 39.0, "fort": 36.0, "airport": 46.0, "cricket": 46.0
}
enum { ROAD, SIDEWALK_BASE, WHITE_PAINT, YELLOW_PAINT, WATER, GRASS, GROUND, PAVERS, FIXTURES }
var roads
var compact: bool
var center = Vector2.INF
var materials: Array[Material] = []
var street_details: Array[ShaderMaterial] = []
var outdoor_details: Array[ShaderMaterial] = []
var last_lighting := Vector2(-1, -1)
var light_focus := Vector2.INF
var _last_light_energy := 0.0
var _reflection_source := Transform3D.IDENTITY
var street: ShaderMaterial
var river: ShaderMaterial
var view: SubViewport
var reflected: Camera3D
var city_root: Node3D
var mesh_root: Node3D
var templates: Dictionary = {}
var props: Dictionary = {}
var keep: Dictionary = {}
var surface: Array = []
var _fixture_vertices := 0
var gates: Array = []
var landmarks: Array = []
var shops: Dictionary
var quality := "High"
var lamps: Array = []
var active_lights: Array = []
var area_polys: Array = []
var occupied: Dictionary = {}


func setup(net, arcade: bool):
	roads = net
	compact = arcade
	shops = JSON.parse_string(FileAccess.get_file_as_string("res://world/shops.json"))
	city_root = Node3D.new()
	add_child(city_root)
	view = SubViewport.new()
	view.size = Vector2i(640, 360)
	view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	view.handle_input_locally = false
	view.own_world_3d = false
	add_child(view)
	reflected = Camera3D.new()
	reflected.cull_mask = 1
	reflected.far = 330
	view.add_child(reflected)
	reflected.current = true
	street = ShaderMaterial.new()
	street.shader = PLANAR
	street.set_shader_parameter("asphalt", load("res://assets/tar.jpg"))
	street.set_shader_parameter("grain", load("res://assets/grit.jpg"))
	street.set_shader_parameter("reflection", view.get_texture())
	river = street.duplicate()
	river.set_shader_parameter("water", true)
	var fixtures := _plain(0xffffff)
	fixtures.vertex_color_use_as_albedo = true
	materials = [
		street,
		_plain(0x969087),
		_surface_material(Color("#e1dbcb"), true),
		_surface_material(Color("#d69a51"), true),
		river,
		_plain(0x627b4a),
		_plain(0x958c80),
		_surface_material(Color("#b4a79a"), false),
		fixtures
	]
	for p in roads.places:
		if p.kind == "landmark":
			landmarks.append(p)
	for i in 8:
		var light = OmniLight3D.new()
		light.light_color = Color("#ffca87")
		light.omni_range = 17.
		light.omni_attenuation = 1.45
		light.visible = false
		add_child(light)
		active_lights.append(light)


func _plain(rgb: int) -> StandardMaterial3D:
	var mat = StandardMaterial3D.new()
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mat.albedo_color = Color.hex((rgb << 8) | 255)
	mat.roughness = .75
	return mat


func _surface_material(tint: Color, paint: bool) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = STREET_DETAIL
	mat.set_shader_parameter("tint", tint)
	mat.set_shader_parameter("paint", paint)
	street_details.append(mat)
	return mat


func _outdoor_material(source: StandardMaterial3D, key: String) -> ShaderMaterial:
	var canopy := key.begins_with("palm") or key == "tree"
	var window_atlas := 0
	if source.shading_mode != BaseMaterial3D.SHADING_MODE_UNSHADED:
		match key.get_slice("_", 0):
			"old": window_atlas = 1 if source.transparency == BaseMaterial3D.TRANSPARENCY_DISABLED else 0
			"office": window_atlas = 2
			"mill", "suburb", "luxury": window_atlas = 3
	var lamp := key == "lamp" and source.shading_mode == BaseMaterial3D.SHADING_MODE_UNSHADED
	if not (canopy or window_atlas or lamp):
		return null
	var mat := ShaderMaterial.new()
	mat.shader = CITY_DETAIL
	if source.albedo_texture:
		mat.set_shader_parameter("atlas", source.albedo_texture)
	if source.transparency == BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR:
		mat.set_shader_parameter("alpha_cutoff", source.alpha_scissor_threshold)
	mat.set_shader_parameter("canopy", canopy)
	mat.set_shader_parameter("window_atlas", window_atlas)
	mat.set_shader_parameter("lamp", lamp)
	mat.set_shader_parameter("night", maxf(last_lighting.x, 0.))
	mat.set_shader_parameter("rain", maxf(last_lighting.y, 0.))
	outdoor_details.append(mat)
	return mat


func _model(key: String):
	if templates.has(key):
		return templates[key]
	var file = "res://scenery/" + key + ".glb"
	if not ResourceLoader.exists(file):
		file = "res://scenery/old_1.glb"
	var sample = load(file).instantiate()
	for part in sample.find_children("*", "MeshInstance3D", true, false):
		for i in part.mesh.get_surface_count():
			var mat = part.get_active_material(i)
			if not mat is StandardMaterial3D:
				continue
			var variant := _outdoor_material(mat, key)
			if variant:
				part.set_surface_override_material(i, variant)
			if part.mesh.surface_get_format(i) & Mesh.ARRAY_FORMAT_COLOR:
				mat.vertex_color_use_as_albedo = true
				mat.vertex_color_is_srgb = false
			if mat.transparency == BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR:
				mat.cull_mode = BaseMaterial3D.CULL_DISABLED
			if mat.shading_mode == BaseMaterial3D.SHADING_MODE_UNSHADED:
				part.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			elif not key.begins_with("palm"):
				mat.roughness = .78
	templates[key] = sample
	return sample


func _place(
	key: String, p: Vector2, y: float = 0., angle: float = 0., factor: float = 1., depth_scale: float = 1.
):
	var id = hash([key, p, angle, factor, depth_scale])
	keep[id] = true
	if props.has(id):
		return
	var obj = _model(key).duplicate()
	city_root.add_child(obj)
	obj.position = Vector3(p.x, y, p.y)
	obj.rotation.y = angle
	obj.scale = Vector3(factor, factor, factor * depth_scale)
	props[id] = obj


func _exit_tree():
	for obj in templates.values():
		obj.free()
	templates.clear()


func _tri(idx: int, a: Vector2, b: Vector2, c: Vector2, y: float, uv := Transform2D.IDENTITY):
	var s: SurfaceTool = surface[idx]
	s.set_normal(Vector3.UP)
	for point in [a, b, c]:
		s.set_uv(uv * point)
		s.add_vertex(Vector3(point.x, y, point.y))


func _quad(i: int, p: Vector2, u: Vector2, v: Vector2, y: float, uv := Transform2D.IDENTITY):
	_tri(i, p, p + u, p + u + v, y, uv)
	_tri(i, p, p + u + v, p + v, y, uv)


func _strip(i: int, a: Vector2, b: Vector2, width: float, y: float):
	var axis := b - a
	var direction := axis.normalized()
	var normal := Vector2(-direction.y, direction.x)
	var uv := Transform2D(Vector2(direction.x, normal.x), Vector2(direction.y, normal.y), Vector2.ZERO)
	_quad(i, a - normal * width * .5, axis, normal * width, y, uv)


func _fixture_face(a: Vector3, b: Vector3, c: Vector3, d: Vector3, normal: Vector3, color: Color) -> void:
	var builder: SurfaceTool = surface[FIXTURES]
	builder.set_normal(normal)
	builder.set_color(color)
	# Share the diagonal within each face, keeping sharp normals at the edges.
	builder.add_vertex(a)
	builder.add_vertex(b)
	builder.add_vertex(c)
	builder.add_vertex(d)
	builder.add_index(_fixture_vertices)
	builder.add_index(_fixture_vertices + 1)
	builder.add_index(_fixture_vertices + 2)
	builder.add_index(_fixture_vertices)
	builder.add_index(_fixture_vertices + 2)
	builder.add_index(_fixture_vertices + 3)
	_fixture_vertices += 4


func _fixture(p: Vector2, axis: Vector2, base: float, dimensions: Vector3, color: Color) -> void:
	var along := Vector3(axis.x, 0., axis.y)
	var lateral := Vector3(-axis.y, 0., axis.x)
	var x := along * dimensions.x
	var z := lateral * dimensions.z
	var height := Vector3.UP * dimensions.y
	var a := Vector3(p.x, base, p.y) - (x + z) * .5
	var b := a + x
	var c := b + z
	var d := a + z
	_fixture_face(a + height, b + height, c + height, d + height, Vector3.UP, color)
	_fixture_face(a, b, b + height, a + height, -lateral, color)
	_fixture_face(b, c, c + height, b + height, along, color)
	_fixture_face(c, d, d + height, c + height, lateral, color)
	_fixture_face(d, a, a + height, d + height, -along, color)


func _drain(p: Vector2, axis: Vector2, outward: Vector2) -> void:
	_fixture(p, axis, -.047, Vector3(.91, .053, .32), Color("#484747"))
	for i in range(-3, 4):
		_fixture(p + axis * (i * .111) + outward * .01, axis, .005, Vector3(.037, .005, .25), Color("#858078"))


func _bench(p: Vector2, axis: Vector2, facing: Vector2) -> void:
	var cast_iron := Color("#373d39")
	var teak := Color("#886449")
	for side: float in [-1., 1.]:
		_fixture(p + axis * .66 * side, axis, .02, Vector3(.12, .39, .35), cast_iron)
		_fixture(p + axis * .66 * side + facing * .18, axis, .35, Vector3(.085, .53, .079), cast_iron)
	for slat: float in [-.14, 0., .14]:
		_fixture(p + facing * slat, axis, .38, Vector3(1.73, .066, .127), teak)
	for height: float in [.56, .70, .84]:
		_fixture(p + facing * .23, axis, height, Vector3(1.73, .115, .056), teak)


func _reserve(p: Vector2, r: float) -> bool:
	var cell = Vector2i((p / 24.).floor())
	for x in range(cell.x - 2, cell.x + 3):
		for z in range(cell.y - 2, cell.y + 3):
			var spaces = occupied.get(Vector2i(x, z))
			if spaces == null:
				continue
			for space in spaces:
				if p.distance_squared_to(space[0]) < (r + space[1]) ** 2:
					return false
	if not occupied.has(cell):
		occupied[cell] = []
	occupied[cell].append([p, r])
	return true


func _ground(p: Vector2):
	for a in area_polys:
		if a.box.has_point(p) and Geometry2D.is_point_in_polygon(p, a.points):
			return "water" if a.water else "park"
	return "city"


func _paving(e):
	var a: Vector2 = e.a
	var b: Vector2 = e.b
	var length: float = e.length
	if length <= .01:
		return
	var u := (b - a) / length
	var n := Vector2(-u.y, u.x)
	var radius: float = e.width * .5
	var margin = u * minf(radius * .65, 3.0)
	_strip(SIDEWALK_BASE, a - margin, b + margin, e.width + 5.8, -.045)
	_strip(ROAD, a - margin, b + margin, e.width, 0)
	var crossroads: float = 0.0 if e.name == "Ahsanullah Road" else minf(length / 2., radius * .86)
	if length <= crossroads * 2 + .04:
		return
	for side: float in [-1., 1.]:
		var outer = n * (radius - .31) * side
		if e.rank >= 1:
			_strip(WHITE_PAINT, a + u * crossroads + outer, b - u * crossroads + outer, .125, .009)
		if e.rank > 2:
			_strip(YELLOW_PAINT, a + u * crossroads + n * .14 * side, b - u * crossroads + n * .14 * side, .111, .008)
		var trim := maxf(crossroads, .33)
		var usable := length - trim * 2.
		if usable > .65 and (e.rank >= 1 or e.name == "Ahsanullah Road"):
			var offset := n * (radius + 1.51) * side
			_strip(PAVERS, a + u * trim + offset, b - u * trim + offset, 2.66, .026)
			var middle := (a + b) * .5
			_fixture(middle + n * (radius + .14) * side, u, -.035, Vector3(usable, .109, .27), Color("#a39b8a"))
			if quality != "Performance" and usable > 6.:
				var drains := ceili(usable / 26.)
				for i in drains:
					var position = a + u * (trim + (i + .5) * usable / drains)
					_drain(position + n * (radius - .43) * side, u, n * side)
	if e.rank >= 2:
		var t = 1. + crossroads
		while t < length - crossroads:
			for lane in [-.49, .49] if e.rank > 2 else [0.]:
				var off = n * radius * lane
				_strip(WHITE_PAINT, a + u * t + off, a + u * minf(t + 3.1, length - crossroads) + off, .15, .012)
			t += 7.
	if e.rank >= 2 and length > 30 and crossroads > 0.:
		for j in range(1, int(e.width)):
			var s: Vector2 = a + u * (crossroads + .6) + n * (j - radius)
			_strip(WHITE_PAINT, s, s + u * 2., .44, .013)


func _landmark(l):
	var p: Vector2 = l.anchor
	if compact:
		_place(l.style, p, -.13, l.yaw)
		_reserve(p, 28)
		gates.append({"pos": l.door, "en": l.name, "type": "museum"})
		return
	var best = -100.
	var point = p
	var local = roads.nearby(p, 88)
	for ix in range(-3, 4):
		for iz in range(-3, 4):
			var pos = p + Vector2(ix, iz) * 8.
			var score = 38.
			for r in local:
				score = minf(
					score,
					pos.distance_to(Geometry2D.get_closest_point_to_segment(pos, r.a, r.b)) - r.width * .5
				)
			score -= p.distance_to(pos) * .1875
			if score > best:
				best = score
				point = pos
	var dist = point.distance_to(roads.nearest(point).pos)
	var rad = SIZE.get(l.style, 32.)
	var scale_factor = clampf((dist - 5.) / rad, .33, 1.25)
	_reserve(point, rad * scale_factor)
	_place(l.style, point, -.18, atan2(l.pos.x - point.x, l.pos.y - point.y), scale_factor)
	gates.append({"pos": l.pos, "en": l.name, "type": "museum"})


func _dress(e, focus: Vector2, dist_limit: float):
	var a: Vector2 = e.a
	var b: Vector2 = e.b
	var length: float = e.length
	if length < 5.6:
		return
	var u = (b - a) / length
	var n = Vector2(-u.y, u.x)
	var radius: float = e.width * .5
	var bank = e.name == "Ahsanullah Road"
	if e.bridge or bank:
		var pieces = ceili(length / 20.)
		for side in [-1., 1.]:
			if bank and u.x * side < 0:
				continue
			for j in pieces:
				var pt = a + u * (j + .5) * length / pieces + n * side * (radius + 2.55)
				_place("fence", pt, -.052, atan2(u.x, u.y), 1., length / (20. * pieces))
		if e.bridge and not bank:
			if compact:
				_place("bridge", (a + b) / 2., 0., PI * .5)
			return
	if bank:
		_strip(WATER, a + n * signf(u.x) * 41. - u * 5., b + n * signf(u.x) * 41. + u * 5., 58., -.255)
	var count = maxi(1, floori(length / 14.7))
	var style = roads.district_place((a + b) * .5).style
	if style not in ["old", "office", "suburb", "mill", "luxury"]:
		style = "old"
	var random = RandomNumberGenerator.new()
	random.seed = e.id * 34751
	for j in count:
		var origin = a + u * ((j + .5) * length / count)
		var width_factor = minf(1., length / count / 15.)
		for side in [-1., 1.]:
			var outward = n * side
			var variant = random.randi_range(0, 59)
			var k = random.randf()
			var yaw = atan2(-outward.x, -outward.y)
			var sidewalk = origin + outward * (radius + 1.66)
			if sidewalk.distance_to(focus) > dist_limit:
				continue
			var curb = (
				bank and side * u.x > 0
				or (
					compact
					and (absf(a.x) < .1 and outward.x < -.8 or absf(a.x + 200.) < .1 and outward.x > .8)
				)
			)
			if curb and compact:
				_place("fence", origin + outward * 11.8, -.042, 0, 1., length / count / 20.)
			if curb or (e.rank >= 1 and length > 9 and k < .74 and roads.nearest(sidewalk).id == e.id):
				if (j % 3 == 0 and curb) or (not curb and k < .21):
					_place("lamp", sidewalk, -.045, yaw - PI / 2.)
					lamps.append(sidewalk - outward * 3.)
				elif curb or k < .39:
					var palm = ["palm", "palm_1", "palm_2", "tree"][variant % (3 if curb else 4)]
					_place(palm, sidewalk, -.06, yaw, .85 + variant % 4 * .056)
				elif k < .53:
					_place("flag", sidewalk, -.05, yaw, .93)
				else:
					_place(["stall", "stall_1", "stall_2"][variant % 3], sidewalk, -.05, yaw, .89)
			if curb:
				if j % 3 == 1 and length / count > 9.:
					_bench(origin + u * 3.4 + outward * (radius + 2.16), u, outward)
				continue
			var p = origin + outward * (radius + 3.52 + 7.5 * width_factor)
			var nearest = roads.nearest(p)
			var clearance = p.distance_to(nearest.pos) - nearest.width * .5
			if clearance < 3.5:
				continue
			var ground = _ground(p)
			if ground == "water" and not bank:
				continue
			if not bank and (ground == "park" or clearance < 5.75 or k > .94):
				if _reserve(p, 3.):
					_place("tree", p, -.2, yaw, .94)
				continue
			var f = minf(width_factor, (clearance - .84) / 8.3)
			if not _reserve(p, 6.99 * f):
				continue
			var kind = "old" if variant % 8 == 5 else style
			var key = kind + "_" + str(variant % (20 if kind == "old" else 6))
			_place(key, p, -.18, yaw, f)
			for door in shops.get(key, []):
				var entry: Dictionary = door.duplicate()
				entry.pos = origin + outward * (radius + 2.05) - u * (side * door.offset * f)
				gates.append(entry)


func _areas(p):
	area_polys = []
	for shape in roads.polygons(p, 315.):
		var points: PackedVector2Array = shape.points
		var bounds = Rect2(points[0], Vector2.ZERO)
		for pt in points:
			bounds = bounds.expand(pt)
		area_polys.append({"water": shape.water, "points": points, "box": bounds})
		var faces = Geometry2D.triangulate_polygon(points)
		for i in range(0, faces.size(), 3):
			_tri(
				WATER if shape.water else GRASS,
				points[faces[i]],
				points[faces[i + 1]],
				points[faces[i + 2]],
				-.29 if shape.water else -.26
			)


func rebuild(p: Vector2):
	center = p
	keep.clear()
	occupied.clear()
	gates.clear()
	lamps.clear()
	light_focus = Vector2.INF
	if mesh_root:
		remove_child(mesh_root)
		mesh_root.queue_free()
	mesh_root = Node3D.new()
	add_child(mesh_root)
	_fixture_vertices = 0
	surface = []
	for mat in materials:
		var s = SurfaceTool.new()
		s.begin(Mesh.PRIMITIVE_TRIANGLES)
		s.set_material(mat)
		surface.append(s)
	_quad(GROUND, p - Vector2(600, 600), Vector2(1200, 0), Vector2(0, 1200), -.43)
	_areas(p)
	for l in landmarks:
		if l.anchor.distance_to(p) < 285:
			_landmark(l)
	var radius = 166 if quality == "Performance" else 226
	var edges = roads.nearby(p, radius + 40)
	edges.sort_custom(func(a, b): return a.rank > b.rank if a.rank != b.rank else a.id < b.id)
	for e in edges:
		_paving(e)
		_dress(e, p, radius)
	for t in 10:
		var a = t * TAU / 10
		var dest = p + Vector2(sin(a), cos(a)) * 257.
		_place("skyline", dest, -.5, a, .50 if t in [7, 8] else .75)
	if compact:
		for loc in roads.FERRIES:
			_place("ferry", Vector2(loc.x, loc.y), -.31, loc.z)
	else:
		if p.distance_to(Vector2(1016, 10446)) < 270:
			_place("ferry", Vector2(925, 10460), -.26, 2.48, 1.12)
			_place("flag", Vector2(1002, 10426), -.045, -.29, 1.05)
			_place("stall", Vector2(994, 10420), -.06, 2.12, .9)
	for k in props.keys():
		if not keep.has(k):
			props[k].queue_free()
			props.erase(k)
	for layer in surface.size():
		var mesh = surface[layer].commit()
		if mesh == null or not mesh.get_surface_count():
			continue
		var child = MeshInstance3D.new()
		child.layers = 1 if layer == FIXTURES else 2
		child.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		child.mesh = mesh
		mesh_root.add_child(child)
	surface.clear()


func update(p: Vector2, cam: Camera3D, night: float, rain: float, preset: String):
	var enabled := preset != "Performance"
	if quality != preset or center == Vector2.INF:
		street.set_shader_parameter("reflect_city", enabled)
		river.set_shader_parameter("reflect_city", enabled)
	if quality != preset or center.distance_to(p) > 51.:
		quality = preset
		rebuild(p)
	_update_reflection(cam, enabled)
	_update_materials(night, rain)
	_update_lamps(p, 4.1 * smoothstep(.035, .88, night) + 1.15 * rain)


func _update_reflection(cam: Camera3D, enabled: bool) -> void:
	var mode := SubViewport.UPDATE_ALWAYS if enabled else SubViewport.UPDATE_DISABLED
	if view.render_target_update_mode != mode:
		view.render_target_update_mode = mode
	if not enabled:
		return
	var needed := Vector2i(get_viewport().get_visible_rect().size * (.68 if quality == "Ultra" else .46))
	if view.size != needed:
		view.size = needed
	if reflected.fov != cam.fov:
		reflected.fov = cam.fov
	if _reflection_source != cam.global_transform:
		_reflection_source = cam.global_transform
		var v := _reflection_source.origin * Vector3(1, -1, 1)
		var aim := -_reflection_source.basis.z * Vector3(1, -1, 1)
		reflected.global_transform = Transform3D(Basis.looking_at(aim), v)


func _update_materials(night: float, rain: float) -> void:
	var lighting := Vector2(night, rain)
	if lighting.is_equal_approx(last_lighting):
		return
	if lighting.x != last_lighting.x:
		street.set_shader_parameter("night", night)
		river.set_shader_parameter("night", night)
		for mat in outdoor_details:
			mat.set_shader_parameter("night", night)
	if lighting.y != last_lighting.y:
		street.set_shader_parameter("rain", rain)
		river.set_shader_parameter("rain", rain)
		for mat in street_details:
			mat.set_shader_parameter("rain", rain)
		for mat in outdoor_details:
			mat.set_shader_parameter("rain", rain)
	last_lighting = lighting


func _update_lamps(p: Vector2, light_energy: float) -> void:
	if light_energy <= .05 and _last_light_energy <= .05:
		return
	var reordered := light_energy > .05 and light_focus.distance_squared_to(p) > 16.
	if reordered:
		light_focus = p
		lamps.sort_custom(func(a, b): return p.distance_squared_to(a) < p.distance_squared_to(b))
	var budget := 4 if quality == "Performance" else active_lights.size()
	for i in active_lights.size():
		var light: OmniLight3D = active_lights[i]
		var was_lit := light.visible
		var lit: bool = light_energy > .05 and i < budget and i < lamps.size() and lamps[i].distance_to(p) < 90.
		if lit:
			if reordered or not was_lit:
				light.position = Vector3(lamps[i].x, 7.61, lamps[i].y)
			if light_energy != _last_light_energy or not was_lit:
				light.light_energy = light_energy
		if was_lit != lit:
			light.visible = lit
	_last_light_energy = light_energy
