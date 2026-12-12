extends Node3D
## Dhaka shop. The room travels with its parent and has a dedicated camera.
const Actors = preload("res://scripts/actors.gd")
const BANGLA = preload("res://ui/bn.ttf")
const LATIN = preload("res://ui/head.ttf")
const JADE = "09635a"
const DEEP = "093a38"
const OAK = "92583c"
const DARK = "442830"
const IVORY = "ffe4ab"
const GOLD = "dfa662"
const COPPER = "b4683e"
const STEEL = "b9caca"

var _cam: Camera3D
var _keeper: Node3D
var _time := 0.0
var _batches := {}
var _rnd := RandomNumberGenerator.new()
var _font: Font
var _style: String
var _palette: Array
# Counter type is also used by the trading menu. Several specialised businesses
# have the general "store" type in the street data, so resolve their names first.
const SPECIALTIES = {
	"SONAR BANGLA JEWELLERS": "jewellery",
	"FULER MELA": "flowers",
	"PHULBAGAN": "flowers",
	"JAMUNA TELECOM": "electronics",
	"TAJ ELECTRONICS": "electronics",
	"SURER BHUBON": "electronics",
	"PADMA TEXTILES": "apparel",
	"RUPOSHI BANGLA": "apparel",
	"TAJA FRUIT": "fruit",
	"MAYA KUTIR": "gallery"
}
# Wall panels, fascia, central board and Bengali department names.
const STYLES = {
	"tea": ["316b61", "09635a", "6a1d28", "চা", "নাশতা"],
	"jewellery": ["642b49", "61263e", "251426", "স্বর্ণালংকার", "রত্ন"],
	"books": ["805437", "73402d", "124b3e", "বই", "খাতা ও কলম"],
	"gallery": ["7a7062", "7a4537", "39314c", "চিত্রশালা", "স্মারক"],
	"museum": ["776754", "873f2d", "30434e", "ঐতিহ্য", "স্মারক"],
	"hotel": ["3d465b", "34445d", "1c2d43", "অভ্যর্থনা", "কক্ষ"],
	"bank": ["33545f", "215469", "1a374c", "গ্রাহক সেবা", "তথ্য"],
	"garage": ["3c4853", "48566a", "932f21", "মেরামত", "যন্ত্রাংশ"],
	"flowers": ["3a695a", "396451", "803348", "ফুল", "তোড়া"],
	"apparel": ["7d4752", "81424f", "441d44", "শাড়ি", "পোশাক"],
	"electronics": ["345061", "20476a", "162949", "মোবাইল", "চার্জার"],
	"cinema": ["642738", "81172c", "421629", "চলচ্চিত্র", "টিকিট"],
	"salon": ["4b6572", "354457", "792532", "চুল কাটা", "সেলুন"],
	"fruit": ["466747", "35623f", "7d331c", "ফল", "ফলের রস"],
	"market": ["5f6744", "346c52", "233d2a", "বাজার", "পণ্য"],
	"transit": ["385571", "2b5061", "192d4a", "ভ্রমণ", "তথ্য"],
	"visitor": ["676053", "31534d", "433d36", "তথ্য", "স্বাগতম"],
	"store": ["3b6253", "275347", "663823", "মুদি দোকান", "পণ্য"]
}


func _shop_style(title: String, kind: String) -> String:
	var key := title.strip_edges().to_upper()
	if SPECIALTIES.has(key):
		return SPECIALTIES[key]
	if kind in ["jewelry", "jeweller", "jewellery"] or "JEWEL" in key:
		return "jewellery"
	if kind == "store":
		if "FLOWER" in key:
			return "flowers"
		if "TELECOM" in key or "ELECTRONIC" in key:
			return "electronics"
		if "TEXTILE" in key or "FASHION" in key:
			return "apparel"
		if "BOOK" in key:
			return "books"
	return kind if STYLES.has(kind) else "store"


func _shape(kind: String, pos: Vector3, size: Vector3, ink: String, rotation: Vector3 = Vector3.ZERO) -> void:
	if not _batches.has(kind):
		_batches[kind] = []
	var transform3d := Transform3D(Basis.from_euler(rotation).scaled_local(size), pos)
	_batches[kind].append([transform3d, Color(ink)])


func _box(x: float, y: float, z: float, w: float, h: float, d: float, ink: String) -> void:
	_shape("box", Vector3(x, y, z), Vector3(w, h, d), ink)


func _cyl(x: float, y: float, z: float, r: float, h: float, ink: String, kind: String = "round") -> void:
	_shape(kind, Vector3(x, y, z), Vector3(r * 2.0, h, r * 2.0), ink)


func _bake() -> void:
	for key: String in _batches:
		var data: Array = _batches[key]
		var batch := MultiMesh.new()
		var mat := StandardMaterial3D.new()
		mat.vertex_color_use_as_albedo = true
		mat.vertex_color_is_srgb = true
		mat.roughness = .65
		var mesh: PrimitiveMesh
		match key:
			"bulb", "ball":
				var s := SphereMesh.new()
				s.radial_segments = 12
				s.rings = 7
				mesh = s
			"box", "strip", "glass":
				mesh = BoxMesh.new()
			"band":
				var ring := TorusMesh.new()
				ring.inner_radius = .39
				ring.outer_radius = .50
				ring.rings = 24
				ring.ring_segments = 7
				mesh = ring
			_:
				var cyl := CylinderMesh.new()
				cyl.radial_segments = 16
				cyl.height = 1
				if key == "cone":
					cyl.top_radius = .18
				if key == "cup":
					cyl.bottom_radius = .38
				mesh = cyl
		if key in ["metal", "cone", "band"]:
			mat.metallic = .58
			mat.roughness = .32
		if key == "bulb" or key == "strip":
			mat.emission_enabled = true
			mat.emission = Color("ffbb6d")
			mat.emission_energy_multiplier = 2.45
		if key == "glass":
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color = Color(1, 1, 1, .072)
			mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
			mat.roughness = .13
		mesh.material = mat
		batch.transform_format = MultiMesh.TRANSFORM_3D
		batch.use_colors = true
		batch.mesh = mesh
		batch.instance_count = data.size()
		for i in data.size():
			batch.set_instance_transform(i, data[i][0])
			batch.set_instance_color(i, data[i][1])
		var node := MultiMeshInstance3D.new()
		node.multimesh = batch
		node.name = "Interior_" + key
		if key == "glass" or key == "bulb" or key == "strip":
			node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(node)
	_batches.clear()


func _text(words: String, p: Vector3, width: float, max_height: float, ink: String, bn: bool = true) -> void:
	var label := Label3D.new()
	label.text = words
	label.font = _font if bn else LATIN
	label.font_size = 96
	var actual := label.font.get_string_size(words, HORIZONTAL_ALIGNMENT_LEFT, -1, 96)
	label.pixel_size = minf(width / maxf(actual.x, 1), max_height / 96.0)
	label.outline_size = 0
	label.modulate = Color(ink)
	label.position = p
	label.double_sided = false
	label.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	add_child(label)


func _light(p: Vector3, hue: String, energy: float, radius: float, shadows: bool = false) -> void:
	var lamp := OmniLight3D.new()
	lamp.light_color = Color(hue)
	lamp.position = p
	lamp.light_energy = (
		energy * (.48 if RenderingServer.get_current_rendering_method() == "gl_compatibility" else .77)
	)
	lamp.light_specular = .34
	lamp.omni_range = radius
	lamp.omni_attenuation = 1.22
	lamp.shadow_enabled = shadows
	lamp.light_size = .15
	add_child(lamp)


func _room(title: String) -> void:
	_box(0, -.075, 0, 8, .13, 8, DARK)
	for x in range(-10, 10):
		for z in range(-7, 10):
			_box(x * .4 + .2, -.01, z * .4 + .2, .394, .019, .394, "b79b78" if (x + z) % 2 else "34483f")
	_box(0, 1.84, -2.65, 8, 3.74, .2, _palette[0])
	_box(0, 1.84, 4.14, 8, 3.74, .2, "b68859")
	_box(0, 3.76, .7, 8, .16, 7.5, "9b7658")
	for side in [-1, 1]:
		_box(3.93 * side, 1.84, .68, .12, 3.74, 7, _palette[0])
		_box(3.85 * side, .49, .68, .13, .98, 7, OAK)
		_box(3.81 * side, 1, .68, .13, .06, 7, GOLD)
	for i in range(-5, 6):
		_box(i * .72, 3.62, .68, .09, .16, 7, DARK)
		_box(i * .72, 1.72, -2.51, .037, 3.44, .058, _palette[1])
	for i in range(-3, 4):
		_box(0, 3.53, i, 8, .13, .14, OAK)
	_box(0, .55, -2.32, 7.7, 1.08, .44, OAK)
	_box(0, 1.12, -2.32, 7.78, .07, .58, IVORY)
	# Painted central sign and a chalkboard under it.
	_box(0, 2.83, -2.39, 3.32, 1.04, .19, DARK)
	_box(0, 2.83, -2.28, 3.21, .94, .04, GOLD)
	_box(0, 2.83, -2.25, 3.16, .89, .03, _palette[2])
	_text(title, Vector3(0, 2.94, -2.213), 2.93, .39, "fff2bd")
	_text("ঢাকা   •   বাংলাদেশ", Vector3(0, 2.585, -2.208), 2.36, .141, "f5bd76")
	for side in [-1, 1]:
		_box(.94 * side, 2.585, -2.212, .63, .011, .01, GOLD)
		_box(.94 * side, 1.75, -2.422, .98, 1.11, .1, OAK)
		_box(.94 * side, 1.75, -2.353, .896, 1.026, .04, "193534")
		if _style != "tea":
			_text(_palette[3 if side < 0 else 4], Vector3(.94 * side, 1.97, -2.317), .798, .179, IVORY)
			_box(.94 * side, 1.814, -2.32, .715, .012, .01, GOLD)
			for j in range(-3, 4):
				_shape(
					"box",
					Vector3(.94 * side + j * .094, 1.575, -2.321),
					Vector3(.063, .063, .018),
					GOLD if j % 2 == 0 else IVORY,
					Vector3(0, 0, PI / 4)
				)
			continue
		var items := (
			["চা", "দুধ চা", "লাল চা", "আদা চা"] if side == -1 else ["নাশতা", "সিঙ্গারা", "সমুচা", "মিষ্টি"]
		)
		for i in 4:
			_text(
				items[i],
				Vector3(.94 * side, 2.075 - i * .213, -2.317),
				.775,
				.14 if i == 0 else .118,
				GOLD if i == 0 else IVORY
			)
		_box(.94 * side, 1.956, -2.322, .69, .009, .01, GOLD)
	# Wall clock
	_shape("round", Vector3(0, 2.068, -2.34), Vector3(.428, .093, .428), GOLD, Vector3(PI / 2, 0, 0))
	_shape("round", Vector3(0, 2.068, -2.288), Vector3(.382, .022, .382), IVORY, Vector3(PI / 2, 0, 0))
	_shape("box", Vector3(.034, 2.108, -2.26), Vector3(.018, .137, .012), DARK, Vector3(0, 0, -.7))
	_shape("box", Vector3(-.065, 2.09, -2.26), Vector3(.148, .012, .011), DARK, Vector3(0, 0, -.3))


func _shelves(side: int) -> void:
	var x := side * 2.68
	if _style in ["gallery", "museum", "visitor", "transit", "cinema", "salon"]:
		_artwork(x, 2.208, -2.32, side)
		return
	_box(x, 2.12, -2.43, 1.99, 2.35, .195, "382126")
	for edge in [-1, 1]:
		_box(x + .987 * edge, 2.12, -2.225, .075, 2.35, .49, OAK)
	var colors := ["cd492d", "efc465", "156256", "529995", "d58125", "ad243e", "839a49"]
	for level in 6:
		var y := 1.035 + level * .452
		_box(x, y, -2.205, 1.98, .061, .556, OAK)
		_box(x, y, -1.924, 1.98, .024, .015, GOLD)
		if level == 5 or level == 3:
			_shape("strip", Vector3(x, y - .044, -2), Vector3(1.82, .018, .024), IVORY)
		if level == 5:
			continue
		if _display_shelf(x, y + .035, level):
			continue
		for col in 10:
			var cx := x + (col - 4.5) * .187
			var shade: String = colors[posmod(level * 2 + side + floori(col / 3.0), 7)]
			var h := _rnd.randf_range(.218, .335)
			if (level + side) % 3 == 0:
				_box(cx, y + .034 + h * .5, -2.108, .164, h, .175, shade)
				_box(cx, y + .046 + h * .5, -2.012, .129, h * .39, .012, IVORY)
				_box(cx, y + .046 + h * .5, -2.003, .097, .023, .007, shade)
			elif (level + side) % 3 == 1:
				_cyl(cx, y + .153, -2.131, .075, .24, shade)
				_cyl(cx, y + .283, -2.131, .076, .023, GOLD, "metal")
				_cyl(cx, y + .147, -2.131, .077, .078, IVORY)
			else:
				_cyl(cx, y + .139, -2.118, .061, .205, "274234")
				_cyl(cx, y + .269, -2.118, .06, .057, "274234", "cone")
				_cyl(cx, y + .322, -2.118, .026, .065, "274234")
				_cyl(cx, y + .358, -2.118, .03, .017, shade)
				_cyl(cx, y + .148, -2.118, .063, .099, shade)


func _counter() -> void:
	_box(0, .5, -.25, 5.55, .98, .88, DEEP)
	for i in range(-22, 23):
		_box(i * .123, .514, .207, .106, .86, .048, _palette[1] if i % 3 else _palette[0])
	for y in [.11, .86]:
		_box(0, y, .246, 5.57, .027, .025, GOLD)
	_box(0, .947, -.25, 5.7, .102, 1.06, OAK)
	_box(0, 1.025, -.25, 5.73, .065, 1.075, "edd6bb")
	for i in range(-16, 17):
		_box(i * .171, 1.014, .289, .005, .067, .008, "ac8c78")
	_box(0, .57, .244, 1.82, .465, .059, GOLD)
	_box(0, .57, .28, 1.76, .417, .016, DEEP)
	_text("স্বাগতম", Vector3(0, .57, .301), 1.44, .25, IVORY)
	if _style != "tea":
		_storefront()
		return
	# Glass pastry case and three varieties of local sweets.
	var x := -1.73
	for j in 3:
		var y := 1.09 + j * .255
		_box(x, y, -.269, 1.67, .033, .699, "533435")
		_box(x, y, .082, 1.67, .02, .015, GOLD)
		for k in 3:
			var px := x + (k - 1) * .542
			_box(px, y + .036, -.242, .493, .041, .478, IVORY)
			for i in 9:
				var color: String = ["d48229", "d7b97e", "964021", "e89625", "f7c476", "ad481e"][posmod(
					k + j * 2, 6
				)]
				_shape(
					"ball",
					Vector3(px + (i % 3 - 1) * .143, y + .119, -.261 + (floori(i / 3.0) - 1) * .15),
					Vector3(.144, .109, .14),
					color
				)
	for sx in [-1, 1]:
		for sz in [-1, 1]:
			_box(x + sx * .818, 1.478, -.269 + sz * .329, .033, .78, .033, COPPER)
	_box(x, 1.854, -.269, 1.7, .065, .739, DARK)
	_shape("strip", Vector3(x, 1.813, -.025), Vector3(1.55, .016, .051), IVORY)
	_shape("glass", Vector3(x, 1.47, .086), Vector3(1.606, .74, .014), "aadfea")
	# Brass tea urn, enamel cups and jars.
	_cyl(1.674, 1.143, -.254, .275, .171, DARK)
	_cyl(1.674, 1.475, -.254, .25, .497, COPPER, "metal")
	for y in [1.238, 1.29, 1.648, 1.71]:
		_cyl(1.674, y, -.254, .26, .021, GOLD, "metal")
	_cyl(1.674, 1.78, -.254, .26, .116, GOLD, "cone")
	_cyl(1.674, 1.865, -.254, .044, .065, DARK)
	_box(1.674, 1.33, .054, .046, .043, .16, STEEL)
	_cyl(1.674, 1.335, .121, .028, .112, STEEL, "metal")
	_box(1.674, 1.399, .115, .105, .024, .033, DARK)
	for i in 3:
		var cx := .46 + i * .254
		_cyl(cx, 1.216, -.351, .114, .314, "ae5f29" if i != 1 else "d59c55")
		_cyl(cx, 1.389, -.351, .118, .044, STEEL, "metal")
		_cyl(cx, 1.227, -.351, .116, .093, IVORY)
	for i in 5:
		var cx := .399 + i * .207
		_cyl(cx, 1.068, .064, .086, .017, IVORY)
		_cyl(cx, 1.128, .064, .059, .105, IVORY, "cup")
		_cyl(cx, 1.141, .064, .057, .02, JADE)
		_cyl(cx, 1.182, .064, .049, .006, "814126")
	for j in 2:
		for i in 6:
			_cyl(2.23 + .255 * j, 1.114 + i * .056, -.267, .103, .111, IVORY if j else JADE, "cup")


func _furniture() -> void:
	for side in [-1, 1]:
		var x: float = side * 2.23
		if _style == "tea":
			_cyl(x, .80, 1.84, .647, .08, OAK)
			_cyl(x, .744, 1.84, .586, .04, DARK)
			_cyl(x, .394, 1.84, .083, .748, DEEP)
			_cyl(x, .047, 1.84, .33, .093, DEEP)
			_cyl(x - side * .34, .856, 1.74, .16, .028, IVORY)
			_cyl(x - side * .34, .955, 1.74, .1, .2, JADE, "cup")
			_cyl(x - side * .34, 1.056, 1.74, .081, .008, "7b3d27")
			for j in [-1, 1]:
				_cyl(x + j * .78, .473, 1.69, .236, .081, OAK)
				for k in [-1, 1]:
					_box(x + j * .78 + k * .121, .235, 1.69, .057, .442, .068, DARK)
		var lx: float = side * 1.58
		_cyl(lx, 3.181, .24, .012, .934, DARK)
		_cyl(lx, 2.825, .24, .062, .18, GOLD, "metal")
		_cyl(lx, 2.699, .24, .266, .231, COPPER, "cone")
		_cyl(lx, 2.586, .24, .27, .031, GOLD, "metal")
		_shape("bulb", Vector3(lx, 2.571, .24), Vector3(.213, .157, .213), IVORY)
		_light(Vector3(lx, 2.44, .24), "ffb56e", 2.1, 3.89)


func setup(title: String, kind: String = "tea") -> void:
	_style = _shop_style(title, kind)
	_palette = STYLES[_style]
	_rnd.seed = title.hash()
	_font = BANGLA.duplicate()
	_font.fallbacks = [LATIN]
	_room(title)
	_shelves(-1)
	_shelves(1)
	_counter()
	_furniture()
	_bake()
	_keeper = Actors.person(3 if _style == "tea" else posmod(title.hash(), 11))
	_keeper.position = Vector3(.018, 0, -1.117)
	_keeper.rotation.y = PI
	add_child(_keeper)
	_light(Vector3(.15, 2.25, .69), "ffdeaf", 2.03, 4.96, true)
	if _style == "tea":
		_light(Vector3(-1.71, 1.565, .4), "ffcc76", .52, 1.27)
	else:
		_light(Vector3(-1.6, 2.14, .48), "f5e4ce", .87, 2.8)
	_light(Vector3(0, 2.9, -1.24), "ffd798", .63, 2.98)
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(DARK)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("ffddbb")
	env.ambient_light_energy = .34
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.ssao_enabled = true
	env.ssao_radius = .64
	env.ssao_intensity = 1.68
	env.glow_enabled = true
	env.glow_strength = .51
	_cam = Camera3D.new()
	_cam.fov = 48
	_cam.far = 25
	_cam.environment = env
	add_child(_cam)
	_cam.make_current()
	step(0)


func step(dt: float) -> void:
	_time += dt
	_cam.position = Vector3(
		.159 * sin(_time * .417),
		1.58 + .016 * cos(_time * .643),
		3.33 + .065 * sin(_time * .339) + .41 * exp(-_time * .88)
	)
	_cam.rotation = Vector3(.019 + .007 * sin(_time * .369), .019 * sin(_time * .417), 0)
	Actors.walk(_keeper, 0.0, _time)


func _band(x: float, y: float, z: float, d: float, ink: String, ratio := 1.0) -> void:
	_shape("band", Vector3(x, y, z), Vector3(d, d, d * ratio), ink, Vector3(PI * .5, 0, 0))


func _bust(x: float, y: float, z: float, size: float, gem: String) -> void:
	var velvet := "241b2c"
	_box(x, y + .045 * size, z, .74 * size, .09 * size, .47 * size, "b07b4b")
	_cyl(x, y + .17 * size, z, .225 * size, .18 * size, velvet)
	_shape("ball", Vector3(x, y + .421 * size, z), Vector3(.814, .581, .437) * size, velvet)
	_cyl(x, y + .704 * size, z, .173 * size, .283 * size, velvet)
	_band(x, y + .533 * size, z + .214 * size, .423 * size, "ffd463", 1.07)
	_shape(
		"box",
		Vector3(x, y + .307 * size, z + .234 * size),
		Vector3(.139, .139, .046) * size,
		"ffd463",
		Vector3(0, 0, PI / 4)
	)
	_shape(
		"box",
		Vector3(x, y + .309 * size, z + .262 * size),
		Vector3(.098, .098, .033) * size,
		gem,
		Vector3(0, 0, PI / 4)
	)


func _tyre(x: float, y: float, z: float, d: float) -> void:
	for i in 2:
		_shape(
			"round",
			Vector3(x, y, z + i * d * .101),
			Vector3(d * (1.0 - i * .33), d * .205, d * (1.0 - i * .33)),
			"1c1f29" if i == 0 else "677485",
			Vector3(PI / 2, 0, 0)
		)
	_band(x, y, z + .21 * d, d * .647, STEEL)
	for i in 5:
		var a := TAU * i / 5
		_shape(
			"box",
			Vector3(x + .139 * d * sin(a), y + .139 * d * cos(a), z + .218 * d),
			Vector3(.064 * d, .296 * d, .026 * d),
			STEEL,
			Vector3(0, 0, -a)
		)
	_shape("round", Vector3(x, y, z + .227 * d), Vector3(.18, .036, .18) * d, "ad603e", Vector3(PI / 2, 0, 0))


func _flowers(x: float, y: float, z: float, size: float) -> void:
	_cyl(x, y + size * .182, z, size * .184, size * .364, "d9a66e", "cup")
	for i in 12:
		var a := i * 2.4
		var dx := sin(a) * (.065 + .011 * i)
		var dy := .711 - i * .015
		var ink: String = ["de466d", "ea2f41", "f1a17f", "eeaf45"][i % 4]
		_shape(
			"box",
			Vector3(x + dx * .5 * size, y + .428 * size, z + cos(a) * .067 * size),
			Vector3(.015, .377, .018) * size,
			"34704c",
			Vector3(0, 0, -dx * 2.3)
		)
		_shape(
			"ball",
			Vector3(x + dx * size, y + dy * size, z + cos(a) * .159 * size),
			Vector3(.176, .151, .176) * size,
			ink
		)
		_shape(
			"ball",
			Vector3(x + dx * size, y + (dy + .038) * size, z + (cos(a) * .159 + .058) * size),
			Vector3(.069, .072, .067) * size,
			"ffdc67"
		)


func _book(x: float, y: float, z: float, height: float, ink: String) -> void:
	_box(x, y + height * .5, z, .078, height, .236, ink)
	for j in [1, 2, 8]:
		_box(x, y + height * .1 * j, z + .119, .073, .009, .006, IVORY)


func _stack(x: float, y: float, z: float, n: int) -> void:
	for i in n:
		var ink: String = [JADE, "ac3532", "344757", "c38939", "6a2f4f"][i % 5]
		_box(x, y + i * .073 + .033, z, .466, .073, .351, ink)
		_box(x, y + i * .073 + .033, z + .019, .421, .048, .329, IVORY)


func _phone(x: float, y: float, z: float, h: float, col: String) -> void:
	_box(x, y + h * .5, z, h * .512, h, h * .093, "141725")
	_box(x, y + h * .5, z + .05 * h, h * .452, h * .891, h * .013, col)
	_box(x, y + h * .912, z + .061 * h, h * .136, h * .024, h * .013, "131422")
	_box(x, y + h * .04, z, .64 * h, .08 * h, .42 * h, STEEL)
	for i in 3:
		_box(x + (i - 1) * .131 * h, y + .184 * h, z + .065 * h, .077 * h, .076 * h, .012 * h, IVORY)


func _display_shelf(x: float, y: float, level: int) -> bool:
	var colors := [JADE, "a03535", "e9a746", "5587a1", "a04458", "735795", "9baf5d"]
	match _style:
		"jewellery":
			for i in 5:
				_bust(x + (i - 2) * .381, y, -2.12, .41, "087457" if (level + i) % 2 else "ae3042")
		"books":
			for i in 21:
				_book(
					x + (i - 10) * .086, y, -2.15, _rnd.randf_range(.24, .394), colors[_rnd.randi_range(0, 6)]
				)
		"hotel", "bank":
			for i in 6:
				var px := x + (i - 2.5) * .316
				_box(px - .154, y + .193, -2.19, .018, .39, .435, OAK)
				if _style == "hotel":
					_box(px, y + .311, -2.169, .025, .09, .16, GOLD)
					_band(px, y + .258, -2.074, .092, IVORY)
					_box(px, y + .165, -2.065, .091, .139, .026, "bd7232")
				else:
					_box(px, y + .175, -2.197, .29, .359, .395, "405669")
					_box(px, y + .183, -1.994, .168, .065, .018, GOLD)
		"garage":
			if level % 2:
				for i in 4:
					_tyre(x + (i - 1.5) * .433, y + .19, -2.155, .376)
			else:
				for i in 7:
					var px := x + (i - 3) * .251
					_box(px, y + .142, -2.167, .214, .284, .155, "a5351b" if level == 2 else "314974")
					_box(px + .055, y + .309, -2.167, .096, .053, .117, GOLD)
					_box(px, y + .158, -2.082, .176, .088, .016, IVORY)
		"flowers":
			for i in 6:
				_flowers(x + (i - 2.5) * .303, y, -2.141, .51)
		"apparel":
			for i in 4:
				for j in 5:
					_box(
						x + (i - 1.5) * .464,
						y + .038 + j * .074,
						-2.14,
						.426,
						.068,
						.32,
						colors[(j * 2 + i + level) % 7]
					)
					_box(x + (i - 1.5) * .464 - .132, y + .038 + j * .074, -1.974, .043, .057, .009, GOLD)
		"electronics":
			for i in 7:
				_phone(x + (i - 3) * .246, y, -2.098, .314, colors[(i + level) % 7])
		"fruit":
			for i in 3:
				_fruit_tray(x + (i - 1) * .606, y, -2.176, .76, level + i)
		_:
			return false
	return true


func _fruit_tray(x: float, y: float, z: float, s: float, variant: int) -> void:
	_box(x, y + .073 * s, z, .769 * s, .143 * s, .54 * s, OAK)
	_box(x, y + .091 * s, z + .275 * s, .722 * s, .038 * s, .018 * s, GOLD)
	for i in 24:
		var angle := 2.399 * i
		var ink: String = ["c93832", "e78011", "98aa32"][variant % 3]
		var p := Vector3(
			cos(angle) * .299 * sqrt(i / 24.), .361 - .172 * i / 24., sin(angle) * .21 * sqrt(i / 24.)
		)
		_shape("ball", Vector3(x, y, z) + p * s, Vector3(.153, .171, .152) * s, ink)


func _artwork(x: float, y: float, z: float, side: int) -> void:
	_box(x, y, z, 1.882, 2.127, .143, DARK)
	_box(x, y, z + .088, 1.804, 2.053, .044, GOLD)
	if _style == "salon":
		_box(x, y, z + .128, 1.693, 1.936, .04, "86a7b2")
		for i in 2:
			_shape(
				"box",
				Vector3(x - .243 + i * .235, y, z + .16),
				Vector3(.118, .044 + 1.94, .017),
				"bed4cc",
				Vector3(0, 0, -.44)
			)
		return
	var sky := "c05449" if side == -1 else "407c8c"
	var river := "345867" if side == -1 else "255249"
	_box(x, y, z + .134, 1.692, 1.913, .04, sky)
	_shape(
		"round",
		Vector3(x + .213 * side, y + .337, z + .174),
		Vector3(.758, .021, .758),
		IVORY,
		Vector3(PI / 2, 0, 0)
	)
	_box(x, y - .587, z + .177, 1.7, .741, .02, river)
	for i in 15:
		var h := _rnd.randf_range(.18, .74)
		_box(x + (i - 7) * .106, y - .252 + h * .5, z + .204, .108, h, .023, DEEP if i % 3 else "264058")
		_box(x + (i - 7) * .106, y - .336 - i * .031, z + .206, .245, .012, .012, GOLD)
		_box(x + (i - 7) * .106, y - .319 - i * .031, z + .206, .201, .009, .012, IVORY)
	if _style == "cinema":
		_text("ঢাকা" if side < 0 else "সিনেমা", Vector3(x, y - .647, z + .244), 1.42, .31, IVORY)


func _storefront() -> void:
	# The trading panel occupies the right side, so the showcase is on the left.
	if _style == "jewellery":
		for i in 3:
			var px := -2.153 + i * .706
			_bust(px, 1.06, -.257, .95 if i == 1 else .768, ["159654", "cb2d4b", "3092b6"][i])
		for i in 4:
			var px := .714 + i * .452
			_box(px, 1.212, -.207, .367, .291, .247, "291a29")
			for side in [-1, 1]:
				_band(px + side * .087, 1.263, -.072, .086, "ffca58")
				_shape("ball", Vector3(px + side * .087, 1.185, -.068), Vector3(.065, .107, .07), "13ac80")
		return
	if _style == "garage":
		_tyre(-1.852, 1.507, -.217, .894)
		_tyre(-1.067, 1.373, -.293, .623)
		_box(1.472, 1.261, -.212, 1.312, .398, .576, "a12d1b")
		_box(1.472, 1.474, -.212, 1.34, .097, .589, DARK)
		for side in [-1, 1]:
			_box(1.472 + .42 * side, 1.378, .084, .077, .167, .026, STEEL)
		return
	if _style == "books":
		for i in 3:
			_stack(-2.157 + i * .533, 1.06, -.26, 6 - i)
		_box(-1.509, 1.27, .052, .307, .42, .076, "e7ae2b")
		_text("হিমু", Vector3(-1.509, 1.349, .105), .228, .108, "3e1818")
		_shape(
			"round", Vector3(-1.509, 1.2, .101), Vector3(.116, .011, .116), "b52934", Vector3(PI / 2, 0, 0)
		)
		for i in 7:
			_book(.98 + i * .084, 1.061, -.24, .352, "985747" if i % 2 else JADE)
		return
	if _style == "flowers":
		for i in 4:
			_flowers(-2.317 + i * .571, 1.061, -.31, 1.08 if i % 2 else .87)
		_flowers(1.289, 1.061, -.239, 1.324)
		return
	if _style in ["store", "market", "fruit", "transit", "cinema"]:
		if _style in ["cinema", "transit"]:
			for i in 6:
				var x := -2.173 + i * .255
				_cyl(x, 1.266, -.249, .111, .413, "be3038" if i % 2 else "245c81")
				_cyl(x, 1.479, -.249, .114, .023, STEEL, "metal")
				_cyl(x, 1.295, -.249, .112, .099, IVORY)
				_box(x, 1.12, .034, .207, .135, .208, "ce8024" if i % 2 else "d9b456")
		else:
			for i in 3:
				_fruit_tray(-2.264 + i * .76, 1.06, -.284, .969, i)
		for i in 5:
			_cyl(.758 + i * .236, 1.262, -.187, .087, .394, "ad3521" if i % 2 else "336e55")
			_cyl(.758 + i * .236, 1.272, -.187, .091, .146, IVORY)
		return
	if _style == "electronics":
		for i in 5:
			_phone(-2.19 + .348 * i, 1.06, -.218, .505, ["be3855", "2e5fa8", "0a7a62", "d3852a", "764479"][i])
	elif _style == "apparel":
		for i in 2:
			for j in 7:
				var px := -2.044 + i * .808
				_box(
					px,
					1.104 + j * .077,
					-.238,
					.742,
					.072,
					.54,
					["725487", "c96816", "932849", "2d5487", "77964d"][posmod(i + j, 5)]
				)
				_box(px + .195, 1.104 + j * .077, .036, .053, .067, .018, GOLD)
	elif _style == "salon":
		for i in 6:
			var x := -2.13 + i * .246
			_cyl(x, 1.241, -.153, .097, .368, "1c5551" if i % 2 else "814145")
			_cyl(x, 1.43, -.153, .077, .044, GOLD)
			_cyl(x, 1.225, -.153, .098, .116, IVORY)
	elif _style == "museum":
		# Small replica of the Language Movement memorial.
		_box(-1.62, 1.118, -.265, 1.626, .118, .529, OAK)
		_shape(
			"round", Vector3(-1.62, 1.456, -.415), Vector3(.482, .085, .482), "d13030", Vector3(PI / 2, 0, 0)
		)
		for i in range(-2, 3):
			var x := -1.62 + i * .295
			var h := .696 - .115 * absf(i)
			for side in [-1, 1]:
				_box(x + side * .088, 1.176 + h * .5, -.186, .033, h, .093, IVORY)
			_box(x, 1.176 + h, -.186, .21, .039, .093, IVORY)
		_text("শহীদ মিনার", Vector3(-1.62, 1.121, .013), .768, .083, IVORY)
	elif _style in ["hotel", "bank"]:
		_box(-1.641, 1.121, -.284, .549, .118, .405, DARK)
		_box(-1.641, 1.17, -.284, .52, .04, .37, GOLD)
		_text("অভ্যর্থনা" if _style == "hotel" else "ব্যাংক", Vector3(-1.64, 1.118, -.073), .432, .066, IVORY)
		_cyl(-1.641, 1.207, -.284, .147, .047, "b58134", "metal")
		_shape("ball", Vector3(-1.641, 1.249, -.284), Vector3(.255, .21, .255), GOLD)
		_cyl(-1.641, 1.366, -.284, .035, .037, STEEL, "metal")
		_stack(-.819, 1.06, -.217, 2)
		_flowers(-2.241, 1.062, -.26, 1.051)
	else:
		_stack(-1.335, 1.06, -.186, 4)
		_flowers(-2.183, 1.062, -.216, 1.082)
		_stack(-.847, 1.06, -.237, 2)
	# Checkout terminal and small desk accessories.
	_box(1.535, 1.101, -.258, .47, .078, .278, DARK)
	_box(1.535, 1.32, -.265, .107, .481, .076, STEEL)
	_box(1.535, 1.579, -.271, .879, .531, .059, DARK)
	_box(1.535, 1.579, -.23, .31, .165, .03, "3d3337")
	_cyl(.827, 1.162, -.171, .099, .201, DEEP)
	for i in 6:
		_cyl(
			.827 + sin(i) * .048,
			1.289,
			cos(i) * .048 - .171,
			.009,
			.254 + i * .009,
			GOLD if i % 2 else "315273"
		)
