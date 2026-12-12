extends CanvasLayer

signal action(command: String, value: Variant)
var mode: String = ""
var handset = preload("res://scripts/phone.gd").new()
const INK = Color("#19152d")
const PANEL = Color("#241e3b")
const TILE = Color("#382f50")
const LIGHT = Color("#cec7df")
const ROSE = Color("#ff397e")
const MINT = Color("#59ffcb")
const GOLD = Color("#ffe451")
const WHITE = Color.WHITE
const BODY = preload("res://ui/barlow.ttf")
const FACE = preload("res://ui/head.ttf")
const NUM = preload("res://ui/speed.ttf")
const SCRIPT = preload("res://ui/brush.ttf")
const BANGLA = preload("res://ui/bn.ttf")
const COLORS = [Color("#ff2516"), Color("#03dbcd"), Color("#ffb21a"), Color("#cc47ff"), Color("#f3e8fa")]
const HUD_DARK = Color("#0c1921")
const HUD_TEXT = Color("#f6f4ea")
const HUD_MUTED = Color("#a9c1c8")
const HUD_LINE = Color("#54717c92")
const ROUTE = Color("#ffba6b")
const WARNING = Color("#ff8e83")
const RADAR_RADIUS = 67.0
const RADAR_CACHE_STEP = 40.0
const LOCATION_SIZE = Vector2(190, 199)
const DASH_SIZE = Vector2(198, 118)
const STATUS_SIZE = Vector2(238, 74)
var roads
var d: Dictionary = {}
var canvas: HudSection
var navigation: HudSection
var gauges: HudSection
var overlay: Control
var map_view: Control
var result_list: VBoxContainer
var chosen: Dictionary = {}
var chapter := 0
var tab := 0
var map_center := Vector2.ZERO
var zoom := 0.42
var dragging := 0.0
var place_text: Label
var clip_buttons: Array = []
var street_cache: Array = []
var last_cache := Vector2.INF
var notices: Label
var page_controls: Dictionary = {}
var radar_areas: Array = []
var radar_ring: PackedVector2Array = []
var map_cache: Array = []
var user_font: FontVariation
var hud_glass: StyleBoxFlat
var hud_key: StyleBoxFlat
var paint_buttons: Array[Button] = []
var selected_row: Button
var paint_info: Label
const FINISHES = ["Chilli red", "Lagoon", "Mango", "Orchid", "Pearl"]


# CanvasItem keeps its drawing commands until queued again. Keep the three
# sections in paint order so moving the map doesn't rebuild all the text.
class HudSection extends Control:
	var last_values: Array = []

	func refresh(values: Array) -> void:
		if values != last_values:
			last_values = values
			queue_redraw()


func _section(parent: Node, render: Callable) -> HudSection:
	var section := HudSection.new()
	parent.add_child(section)
	section.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	section.mouse_filter = Control.MOUSE_FILTER_IGNORE
	section.draw.connect(render)
	return section


func setup(network) -> void:
	roads = network
	handset.setup(self)
	major.clear()
	last_cache = Vector2.INF
	last_map = Vector2.INF
	if is_instance_valid(canvas):
		navigation.queue_redraw()
		toggle("")
		return
	for k in 64:
		radar_ring.append(Vector2.RIGHT.rotated(k * TAU / 64.0) * RADAR_RADIUS)
	hud_glass = _box(Color(HUD_DARK, 0.92), 12, HUD_LINE)
	hud_glass.shadow_color = Color(0.01, 0.03, 0.04, 0.35)
	hud_glass.shadow_size = 8
	hud_glass.shadow_offset = Vector2(0, 3)
	hud_key = _box(Color("#223641"), 6, HUD_LINE)
	user_font = FontVariation.new()
	user_font.base_font = BODY
	user_font.fallbacks = [BANGLA]
	canvas = _section(self, _draw_hud)
	navigation = _section(canvas, _draw_navigation)
	gauges = _section(canvas, _draw_gauges)
	overlay = Control.new()
	add_child(overlay)
	overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	overlay.hide()


func remember(dialogue) -> void:
	handset.remember(dialogue)


func refresh(data: Dictionary) -> void:
	d = data
	handset.update(d)
	if not mode.is_empty():
		_labels()
		return
	if not visible:
		return
	canvas.refresh([
		d.mission, d.objective, ceili(d.time_left), d.money, floori(handset._hour() * 60.0),
		d.health, d.heat, d.muted
	])
	navigation.refresh([
		d.pos, d.angle, d.get("heading", d.angle), d.target, d.mission, d.get("turn"),
		d.get("turn_direction"), d.route
	])
	gauges.refresh([
		d.vehicle, roundi(d.speed * 3.6), absf(d.speed) < 0.5, d.get("speed_limit"),
		d.district, d.street, d.prompt, d.toast, d.get("arcade", false)
	])


func toggle(next: String) -> void:
	mode = next
	handset.reset()
	overlay.visible = not mode.is_empty()
	canvas.visible = mode.is_empty()
	tab = 0
	chapter = int(d.get("chapter", 0))
	chosen = {}
	_build()


func _box(color: Color, curve: int = 7, edge := Color.TRANSPARENT) -> StyleBoxFlat:
	var box = StyleBoxFlat.new()
	box.bg_color = color
	box.set_corner_radius_all(curve)
	if edge.a > 0:
		box.border_color = edge
		box.set_border_width_all(1)
	return box


func _text(
	surface: Control,
	pos: Vector2,
	s: String,
	px: int,
	col: Color = WHITE,
	font: Font = BODY,
	align: float = 0,
	border: int = 0,
	max_w: float = 0
) -> void:
	if s.is_empty():
		return
	var w = font.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
	if max_w > 0 and w > max_w:
		px = maxi(12, floori(px * max_w / w))
		w = font.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
		if w > max_w:
			var count = mini(s.length(), floori(s.length() * max_w / w))
			var original = s
			while count > 0:
				s = original.left(count) + "…"
				w = font.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
				if w <= max_w:
					break
				count -= 1
			if count == 0:
				return
	pos.x -= w * align
	if border > 0:
		surface.draw_string_outline(
			font,
			pos + Vector2(0, 2),
			s,
			HORIZONTAL_ALIGNMENT_LEFT,
			-1,
			px,
			border,
			Color(0.055, 0.04, 0.12, 0.98)
		)
	surface.draw_string(font, pos, s, HORIZONTAL_ALIGNMENT_LEFT, -1, px, col)


func _shape(surface: Control, origin: Vector2, pts: Array, color: Color, line := 0.0, angle := 0.0) -> void:
	var arr = PackedVector2Array()
	for i in range(0, pts.size(), 2):
		arr.append(origin + Vector2(pts[i], pts[i + 1]).rotated(angle))
	if line > 0:
		var edge = arr.duplicate()
		edge.append(arr[0])
		surface.draw_polyline(edge, HUD_DARK, line, true)
	surface.draw_colored_polygon(arr, color)


func _money(n: int) -> String:
	var s = str(n)
	for i in range(s.length() - 3, 0, -3):
		s = s.insert(i, ",")
	return s


func _margin() -> float:
	return 24.0 if canvas.size.x >= 940.0 else 16.0


func _mission_width(margin: float) -> float:
	var width := minf(352.0, canvas.size.x - STATUS_SIZE.x - margin * 3.0)
	return 0.0 if d.mission.is_empty() or width < 115.0 else width


func _location_origin(margin: float) -> Vector2:
	return Vector2(margin, canvas.size.y - margin - LOCATION_SIZE.y)


func _draw_hud() -> void:
	if d.is_empty() or mode != "":
		return
	var margin := _margin()
	clip_buttons.clear()
	var width := _mission_width(margin)
	if width > 0.0:
		_mission_card(Vector2(margin, margin), width)
	_status(Vector2(canvas.size.x - margin - STATUS_SIZE.x, margin))
	clip_buttons.append([Rect2(_location_origin(margin), LOCATION_SIZE), "map"])


func _draw_navigation() -> void:
	if d.is_empty() or mode != "":
		return
	var w := canvas.size.x
	var margin := _margin()
	var mission_width := _mission_width(margin)
	if mission_width > 0.0:
		var left = margin + mission_width
		var status_x := w - margin - STATUS_SIZE.x
		var gap = status_x - left
		var waypoint_pos = Vector2(w * 0.5, margin + 96.0)
		if gap >= 190.0:
			waypoint_pos = Vector2(clampf(w * 0.5, left + 95.0, status_x - 95.0), margin + 22.0)
		_waypoint(waypoint_pos)
	var location := _location_origin(margin)
	navigation.draw_style_box(hud_glass, Rect2(location, LOCATION_SIZE))
	_minimap(location + Vector2(95, 79), d.pos)


func _draw_gauges() -> void:
	if d.is_empty() or mode != "":
		return
	var w := canvas.size.x
	var h := canvas.size.y
	var margin := _margin()
	var foot = d.vehicle == "foot"
	var location := _location_origin(margin)
	_location_labels(location)
	if not foot:
		_dash(Vector2(w - margin - DASH_SIZE.x, h - margin - DASH_SIZE.y))
	var gap_width = w - 2.0 * (margin + LOCATION_SIZE.x) - 26.0
	if gap_width >= 130.0:
		var prompt: String = d.prompt
		if prompt.is_empty() and not foot and absf(d.speed) < 0.5:
			prompt = "E   Explore on foot"
		if not prompt.is_empty():
			_notice_chip(Vector2(w * 0.5, h - margin - 15.0), prompt, HUD_MUTED, gap_width)
		if d.toast:
			_notice_chip(Vector2(w * 0.5, h - margin - 59.0), d.toast, HUD_TEXT, gap_width)
	elif d.toast:
		_notice_chip(Vector2(w * 0.5, location.y - 22.0), d.toast, HUD_TEXT, w - margin * 2.0)
	if not d.get("arcade", false):
		_text(gauges, Vector2(w - margin, h - 7), "© OpenStreetMap contributors", 11, HUD_TEXT, BODY, 1, 2)


func _mission_card(o: Vector2, width: float) -> void:
	var size = Vector2(width, 71.0)
	canvas.draw_style_box(hud_glass, Rect2(o, size))
	var diamond = o + Vector2(21, 24)
	_shape(canvas, diamond, [0, -6, 6, 0, 0, 6, -6, 0], ROUTE)
	var timer_width = 0.0
	if d.time_left > 0.0:
		var seconds = ceili(d.time_left)
		var remaining = "%d:%02d" % [floori(seconds / 60.0), seconds % 60]
		timer_width = 62.0
		_text(canvas, o + Vector2(width - 13.0, 31), remaining, 20, WARNING if seconds <= 10 else ROUTE, BODY, 1)
	_text(canvas, o + Vector2(36, 31), d.mission, 23, HUD_TEXT, user_font, 0, 0, width - 48.0 - timer_width)
	_text(canvas, o + Vector2(16, 54), d.objective, 16, HUD_MUTED, user_font, 0, 0, width - 33.0)
	clip_buttons.append([Rect2(o, size), "map"])


func _status(o: Vector2) -> void:
	canvas.draw_style_box(hud_glass, Rect2(o, STATUS_SIZE))
	var amount = "৳ " + _money(d.money)
	_text(canvas, o + Vector2(13, 27), amount, 19, HUD_TEXT, user_font, 0, 0, 145.0)
	var hour: float = handset._hour()
	_text(canvas, o + Vector2(225, 27), "%02d:%02d" % [floori(hour), floori(hour * 60.0) % 60], 17, HUD_MUTED, BODY, 1)
	canvas.draw_line(o + Vector2(13, 37), o + Vector2(225, 37), HUD_LINE)
	var car_color = WARNING if d.health < 30.0 else HUD_MUTED
	_text(canvas, o + Vector2(13, 55), "CONDITION", 10, car_color)
	canvas.draw_rect(Rect2(o + Vector2(13, 61), Vector2(86, 2)), HUD_LINE)
	canvas.draw_rect(Rect2(o + Vector2(13, 61), Vector2(clampf(d.health, 0, 100) * 0.86, 2)), car_color)
	var buttons = ["phone", "pause", "mute"]
	for i in buttons.size():
		var icon = o + Vector2(133 + i * 37, 55)
		var rect = Rect2(icon - Vector2(15, 12), Vector2(30, 24))
		canvas.draw_style_box(hud_key, rect)
		clip_buttons.append([rect.grow(3.0), buttons[i]])
		match buttons[i]:
			"phone":
				canvas.draw_rect(Rect2(icon - Vector2(4, 7), Vector2(8, 14)), HUD_TEXT, false)
				canvas.draw_line(icon + Vector2(-2, 4), icon + Vector2(2, 4), HUD_TEXT)
			"pause":
				for offset in [-4, 2]:
					canvas.draw_rect(Rect2(icon + Vector2(offset, -5), Vector2(2, 10)), HUD_TEXT)
			"mute":
				_shape(canvas, icon, [-8, -2, -5, -2, 0, -6, 0, 6, -5, 2, -8, 2], HUD_TEXT)
				if d.muted:
					canvas.draw_line(icon + Vector2(3, -3), icon + Vector2(8, 3), WARNING, 1.5, true)
					canvas.draw_line(icon + Vector2(3, 3), icon + Vector2(8, -3), WARNING, 1.5, true)
				else:
					canvas.draw_arc(icon + Vector2(1, 0), 5, -0.85, 0.85, 12, HUD_TEXT, 1.5, true)
	if d.heat > 0:
		var alert = o + Vector2(96, 83)
		canvas.draw_style_box(hud_glass, Rect2(alert, Vector2(142, 32)))
		_text(canvas, alert + Vector2(11, 21), "PURSUIT", 12, WARNING)
		for i in 5:
			var mark = alert + Vector2(70 + i * 13, 16)
			_shape(canvas, mark, [0, -4, 4, 0, 0, 4, -4, 0], WARNING if i < d.heat else HUD_LINE)


func _notice_chip(center: Vector2, msg: String, color: Color, max_width: float) -> void:
	var width = minf(max_width, user_font.get_string_size(msg, 0, -1, 16).x + 30.0)
	var size = Vector2(width, 31)
	gauges.draw_style_box(hud_glass, Rect2(center - size * 0.5, size))
	_text(gauges, center + Vector2(0, 5), msg, 16, color, user_font, 0.5, 0, width - 24.0)


func _location_labels(o: Vector2) -> void:
	gauges.draw_line(o + Vector2(13, 151), o + Vector2(177, 151), HUD_LINE)
	_text(gauges, o + Vector2(13, 172), d.district, 21, HUD_TEXT, user_font, 0, 0, 164.0)
	_text(gauges, o + Vector2(13, 189), d.street, 14, HUD_MUTED, user_font, 0, 0, 164.0)


func _dash(o: Vector2) -> void:
	gauges.draw_style_box(hud_glass, Rect2(o, DASH_SIZE))
	var speed = roundi(absf(d.speed) * 3.6)
	var gear = "N" if speed == 0 else "R" if d.speed < 0 else "D"
	gauges.draw_style_box(hud_key, Rect2(o + Vector2(151, 12), Vector2(33, 25)))
	_text(gauges, o + Vector2(168, 30), gear, 17, ROUTE if gear == "R" else HUD_TEXT, BODY, 0.5)
	_text(gauges, o + Vector2(14, 30), str(d.vehicle).to_upper(), 14, HUD_MUTED, BODY, 0, 0, 126)
	_text(gauges, o + Vector2(131, 81), "%03d" % speed, 59, HUD_TEXT, NUM, 1)
	_text(gauges, o + Vector2(182, 79), "KM/H", 15, HUD_MUTED, BODY, 1)
	var limit = maxf(3.6, float(d.get("speed_limit", 39.0)) * 3.6)
	var filled = clampf(speed / limit, 0.0, 1.0) * 15.0
	for i in 15:
		var tick = o + Vector2(14 + 11.55 * i, 99)
		gauges.draw_rect(Rect2(tick, Vector2(9, 4)), HUD_LINE)
		var fraction = clampf(filled - i, 0.0, 1.0)
		if fraction > 0.0:
			gauges.draw_rect(Rect2(tick, Vector2(9 * fraction, 4)), WARNING if i >= 12 else ROUTE)


func _waypoint(center: Vector2) -> void:
	var p: Vector2 = d.pos
	var target: Vector2 = d.target
	var route: PackedVector2Array = d.route
	var direction = (target - p).angle() + PI / 2.0 - d.angle
	var turn = 0
	var message = ""
	if d.mission not in ["Passenger ride", "Parcel delivery"] and d.has("turn_direction"):
		turn = d.turn_direction
		message = d.turn
	else:
		for i in range(1, route.size() - 1):
			var incoming = route[i] - p
			var outgoing = route[i + 1] - route[i]
			if incoming.length_squared() < 81 or route[i].distance_squared_to(target) < 81:
				continue
			var bend = incoming.normalized().cross(outgoing.normalized())
			if outgoing.length_squared() >= 4.0 and absf(bend) > 0.55:
				target = route[i]
				turn = signi(roundi(bend))
				break
	if turn != 0:
		direction = turn * PI / 2.0
	if message.is_empty():
		var distance = p.distance_to(target)
		var meters = "%.1f km" % (distance / 1000.0) if distance >= 1000.0 else "%d m" % roundi(distance)
		message = ("Turn in " if turn != 0 else "") + meters
	var size = Vector2(166, 42)
	var o = center - size * 0.5
	navigation.draw_style_box(hud_glass, Rect2(o, size))
	_shape(navigation, o + Vector2(22, 21), [0, -9, 8, 2, 3, 1, 3, 8, -3, 8, -3, 1, -8, 2], ROUTE, 0, direction)
	navigation.draw_line(o + Vector2(40, 9), o + Vector2(40, 33), HUD_LINE)
	_text(navigation, o + Vector2(51, 27), message, 17, HUD_TEXT, user_font, 0, 0, 105)


func _minimap(o: Vector2, p: Vector2) -> void:
	var zoom_factor := 0.57
	if last_cache.distance_to(p) > RADAR_CACHE_STEP:
		# Preserve junction draw order but drop roads that cannot come into
		# view before the next refresh. road.pos is the closest point to p.
		var reach := RADAR_RADIUS / zoom_factor + RADAR_CACHE_STEP
		street_cache.clear()
		for road in roads.nearby(p, 220.0):
			if p.distance_to(road.pos) <= reach:
				street_cache.append(road)
		radar_areas = _areas(p, 220.0)
		last_cache = p
	navigation.draw_circle(o, RADAR_RADIUS, Color("#20353a"), true, -1, true)
	var spin: float = -d.angle
	var xf = Transform2D(spin, Vector2.ONE * zoom_factor, 0, -p.rotated(spin) * zoom_factor)
	for area in radar_areas:
		for ring in Geometry2D.intersect_polygons(xf * area[0], radar_ring):
			if ring.size() >= 3 and not Geometry2D.triangulate_polygon(ring).is_empty():
				navigation.draw_colored_polygon(Transform2D(0, o) * ring, area[1])
	var radius = RADAR_RADIUS - 4.0
	for road: Dictionary in street_cache:
		var a: Vector2 = road.a
		var b: Vector2 = road.b
		a = (a - p).rotated(spin) * zoom_factor
		b = (b - p).rotated(spin) * zoom_factor
		if Geometry2D.get_closest_point_to_segment(Vector2.ZERO, a, b).length_squared() > radius * radius:
			continue
		var u = (b - a).normalized()
		var mid = a - u * a.dot(u)
		var limit = sqrt(maxf(0.0, radius * radius - mid.length_squared()))
		var thick = clampf(road.width * zoom_factor * 0.74, 1.4, 7.0)
		var left = o + mid + u * maxf(-limit, a.dot(u))
		var right = o + mid + u * minf(limit, b.dot(u))
		var paving = Color("#bfc5ba") if road.rank >= 2 else Color("#6f8a8b")
		navigation.draw_line(left, right, HUD_DARK, thick + 1.2, true)
		navigation.draw_line(left, right, paving, thick, true)
	var prev = o
	for i in range(1, d.route.size()):
		var point: Vector2 = d.route[i]
		if p.distance_squared_to(point) < 12.25:
			continue
		var v: Vector2 = (point - p).rotated(spin) * zoom_factor
		var a = prev - o
		var dot = o + v
		var clipped = v.length_squared() > radius * radius
		if clipped:
			var edge = Geometry2D.segment_intersects_circle(a, v, Vector2.ZERO, radius)
			if edge >= 0.0:
				dot = o + a.lerp(v, edge)
			else:
				dot = o + v.limit_length(radius)
		navigation.draw_line(prev, dot, HUD_DARK, 6, true)
		navigation.draw_line(prev, dot, ROUTE, 3.0, true)
		prev = dot
		if clipped:
			break
	navigation.draw_arc(o, RADAR_RADIUS, 0, TAU, 84, HUD_LINE, 1.5, true)
	if not d.mission.is_empty():
		var objective: Vector2 = o + ((d.target - p).rotated(spin) * zoom_factor).limit_length(radius - 3.0)
		_shape(navigation, objective, [0, -5, 5, 0, 0, 5, -5, 0], ROUTE, 3)
	var north = o + Vector2.UP.rotated(spin) * RADAR_RADIUS
	navigation.draw_circle(north, 9, HUD_DARK, true, -1, true)
	_text(navigation, north + Vector2(0, 4), "N", 11, HUD_TEXT, BODY, 0.5)
	var heading: float = d.get("heading", d.angle)
	_shape(navigation, o, [0, -9, 6, 7, 0, 3, -6, 7], HUD_TEXT, 3, heading + spin)


func _unhandled_input(event: InputEvent) -> void:
	if (
		visible
		and is_instance_valid(canvas)
		and canvas.visible
		and mode == ""
		and event is InputEventMouseButton
		and event.pressed
		and event.button_index == MOUSE_BUTTON_LEFT
	):
		for entry in clip_buttons:
			if entry[0].has_point(canvas.get_local_mouse_position()):
				get_viewport().set_input_as_handled()
				action.emit(entry[1], null)
				break


# Menus are real Controls so tab navigation, scroll and text input stay native.
func _label(parent: Node, msg: String, font: Font = null, px := 16, color := WHITE, center := false) -> Label:
	var l = Label.new()
	l.text = msg
	l.add_theme_font_override("font", user_font if not font else font)
	l.add_theme_font_size_override("font_size", px)
	l.add_theme_color_override("font_color", color)
	l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER if center else HORIZONTAL_ALIGNMENT_LEFT
	parent.add_child(l)
	return l


func _row(parent: Node, gap := 8) -> HBoxContainer:
	var line = HBoxContainer.new()
	line.add_theme_constant_override("separation", gap)
	parent.add_child(line)
	return line


func _stack(parent: Node, gap := 9) -> VBoxContainer:
	var stack = VBoxContainer.new()
	stack.add_theme_constant_override("separation", gap)
	stack.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	parent.add_child(stack)
	return stack


func _click(
	parent: Node,
	title: String,
	callback: Callable,
	fill := TILE,
	color := WHITE,
	px := 16,
	height := 39,
	width := 0
) -> Button:
	var b = Button.new()
	b.text = title
	b.add_theme_font_override("font", user_font)
	b.add_theme_font_size_override("font_size", px)
	for key in ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color"]:
		b.add_theme_color_override(key, color)
	b.add_theme_stylebox_override("normal", _box(fill))
	b.add_theme_stylebox_override("pressed", _box(fill.darkened(0.13)))
	b.add_theme_stylebox_override("hover", _box(fill.lightened(0.13)))
	b.add_theme_stylebox_override("focus", _box(Color.TRANSPARENT, 7, Color("#ffffff80")))
	b.custom_minimum_size = Vector2(width, height)
	b.size_flags_horizontal = Control.SIZE_FILL if width else Control.SIZE_EXPAND_FILL
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.pressed.connect(callback)
	parent.add_child(b)
	return b


func _command(
	parent: Node,
	title: String,
	key: String,
	val = null,
	fill := TILE,
	color := WHITE,
	px := 16,
	height := 39,
	width := 0
) -> Button:
	var btn = _click(parent, title, func(): action.emit(key, val), fill, color, px, height, width)
	page_controls[key] = btn
	return btn


func _labels() -> void:
	if is_instance_valid(paint_info):
		var selected = clampi(d.get("paint", 0), 0, COLORS.size() - 1)
		var owned = d.get("owned", [0])
		paint_info.text = FINISHES[selected] + " equipped   ·   New colours cost ৳ 3,000"
		for i in paint_buttons.size():
			paint_buttons[i].text = "Equipped" if selected == i else "Owned" if owned.has(i) else "৳ 3k"
			paint_buttons[i].tooltip_text = FINISHES[i]
	if is_instance_valid(notices):
		notices.text = (
			d.toast if d.toast else "৳ " + _money(d.money) + "    ·    " + str(roundi(d.health)) + "% health"
		)
	for key in page_controls:
		var item: Button = page_controls[key]
		match key:
			"camera":
				item.text = "Camera  ·  " + d.get("camera", "Chase")
			"engine":
				item.text = "Engine upgraded" if d.get("engine", false) else "Engine   ·   ৳ 6,000"
			"body":
				item.text = "Body reinforced" if d.get("body", false) else "Reinforce body   ·   ৳ 4,500"
			"repair":
				item.text = "Full health" if d.health >= 100 else "Repair   ·   ৳ 400"
			"sky":
				item.text = "Sky  ·  " + d.sky
			"weather":
				item.text = "Weather  ·  " + d.weather
			"quality":
				item.text = "Graphics  ·  " + d.quality
			"radio":
				item.text = "Radio  ·  " + ("On" if d.radio else "Off")
			"mute":
				item.text = "Sound  ·  " + ("Off" if d.muted else "On")
			"assist":
				item.text = "Steering assist  ·  " + ("On" if d.get("assist", true) else "Off")
			"switch":
				item.text = "Full Dhaka map" if d.get("arcade", false) else "Arcade map"


func _clear(container: Node) -> void:
	for child in container.get_children():
		container.remove_child(child)
		child.queue_free()


func _build() -> void:
	notices = null
	paint_info = null
	selected_row = null
	paint_buttons.clear()
	map_view = null
	page_controls.clear()
	_clear(overlay)
	if mode == "" or d.is_empty():
		return
	var shade = ColorRect.new()
	shade.color = Color("#0e0a1cab")
	overlay.add_child(shade)
	shade.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var center = CenterContainer.new()
	overlay.add_child(center)
	center.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var panel = PanelContainer.new()
	var style = _box(PANEL, 22 if mode == "phone" else 12)
	style.set_content_margin_all(22)
	style.border_width_top = 4
	style.border_color = MINT if mode == "phone" else ROSE
	if mode == "phone":
		style.bg_color = Color("#191632")
		style.set_content_margin_all(16)
		style.set_border_width_all(4)
		style.border_color = Color("#605378")
	style.shadow_color = Color("#07001570")
	style.shadow_size = 22
	panel.add_theme_stylebox_override("panel", style)
	center.add_child(panel)
	if mode == "map":
		var layout = _row(panel, 20)
		_directory(_stack(layout), false)
		_map(_stack(layout, 10))
	elif mode == "phone":
		handset.build(_stack(panel))
	else:
		_pause(_stack(panel, 12))
	_labels()


func _heading(parent: Node, title: String, shade := WHITE) -> void:
	var row = _row(parent)
	var l = _label(row, title, FACE, 34, shade)
	l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_command(row, "×", "resume", null, INK, WHITE, 23, 36, 38).tooltip_text = "Back to the streets   Esc"


func _pause(stack: VBoxContainer) -> void:
	stack.custom_minimum_size.x = 524
	_heading(stack, "PAUSED")
	var row = _row(stack, 5)
	for i in 4:
		var choose = func():
			tab = i
			_build()
		_click(
			row,
			["Missions", "Garage", "Settings", "Controls"][i],
			choose,
			MINT if i == tab else TILE,
			INK if i == tab else LIGHT,
			15
		)
	var block = _stack(stack, 9)
	block.custom_minimum_size.y = 280
	match tab:
		0:
			var missions: Array = roads.missions
			chapter = clampi(chapter, 0, missions.size() - 1)
			var info: Dictionary = missions[chapter]
			var head = _row(block)
			_label(head, "CITY MISSIONS", FACE, 22, GOLD).size_flags_horizontal = Control.SIZE_EXPAND_FILL
			_label(
				head, "%d / %d COMPLETE" % [d.get("finished", []).size(), missions.size()], FACE, 20, LIGHT
			)
			var selector = _row(block)
			_click(selector, "<", func(): _cycle_mission(-1), TILE, MINT, 20, 43, 45)
			var done = d.get("finished", []).has(chapter)
			var s = _label(
				selector,
				"%02d   %s" % [chapter + 1, info.name] + ("   ·   Complete" if done else ""),
				BODY,
				18,
				MINT if done else WHITE,
				true
			)
			s.size_flags_horizontal = Control.SIZE_EXPAND_FILL
			_click(selector, ">", func(): _cycle_mission(1), TILE, MINT, 20, 43, 45)
			var details = _label(block, info.description, null, 16, LIGHT)
			details.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
			details.custom_minimum_size.y = 47
			var duration = "    ·    %d seconds" % info.limit if info.limit else ""
			_label(block, "Reward  ৳ " + _money(info.pay) + duration, null, 16, MINT)
			var play = _row(block)
			_command(play, "Start mission", "mission", chapter, GOLD, INK)
			_command(play, "Start taxi shift", "taxi")
			var where = _row(block)
			_command(where, "City map   M", "map")
			_command(where, "Open phone   T", "phone")
			_label(
				block,
				"Places visited    %d / %d" % [d.get("visited", 0), roads.places.size()],
				BODY,
				14,
				LIGHT
			)
		1:
			_label(block, "BENGAL GT", FACE, 22, GOLD)
			var swatches = _row(block, 10)
			for i in COLORS.size():
				var swatch = _command(swatches, "", "paint", i, COLORS[i], WHITE if i == 0 else INK, 14, 50)
				paint_buttons.append(swatch)
			paint_info = _label(block, "", null, 15, LIGHT)
			var options = _row(block)
			_command(options, "Engine   ·   ৳ 6,000", "engine")
			_command(options, "Reinforce body   ·   ৳ 4,500", "body")
			_command(block, "Repair   ·   ৳ 400", "repair")
			_command(block, "Call Bengal GT", "recall", null, TILE, MINT)
		2:
			_label(block, "DISPLAY & DRIVING", FACE, 22, GOLD)
			for pair in [["quality", "camera"], ["sky", "weather"], ["radio", "mute"], ["assist", "switch"]]:
				var controls = _row(block)
				for goal in pair:
					_command(
						controls,
						"Change camera" if goal == "camera" else "",
						goal,
						null,
						TILE,
						MINT if goal == "quality" else WHITE
					)
			_label(block, "F2   Toggle HUD      ·      F11   Full screen", BODY, 15, LIGHT)
		3:
			block.add_theme_constant_override("separation", 6)
			_label(block, "KEYBOARD", FACE, 22, GOLD)
			for pair in [
				["W A S D   /   Arrows", "Drive or walk"],
				["Space   /   Shift", "Handbrake or sprint on foot"],
				["E", "Exit or enter a vehicle"],
				["F   /   G", "Talk or enter a shop on foot"],
				["B   /   1 2 3", "Buy in shop or choose a reply"],
				["C   /   H", "Change camera or sound horn"],
				["M   /   T", "Open map or phone"],
				["Q   /   R", "Mute sound or toggle radio"],
				["V   /   F12", "Photo mode or capture a photo"],
				["Backspace   /   F5", "Recover vehicle or save game"],
				["Esc   /   P", "Pause or resume"]
			]:
				var controls = _row(block)
				_label(controls, pair[0], BODY, 16, MINT).custom_minimum_size.x = 182
				_label(controls, pair[1], BODY, 16, LIGHT)
	notices = _label(stack, "", null, 16, MINT, true)
	notices.clip_text = true
	notices.custom_minimum_size.y = 22
	var tools = _row(stack)
	_command(tools, "Recover vehicle", "recover")
	_command(tools, "Restart mission", "restart")
	_command(tools, "Quit", "quit", null, TILE, Color("#ffafce"), 16, 39, 100)
	_command(stack, "RESUME", "resume", null, ROSE, WHITE, 23, 47).add_theme_font_override("font", FACE)


func _cycle_mission(step: int) -> void:
	chapter = posmod(chapter + step, roads.missions.size())
	_build()


func _directory(stack: VBoxContainer, phone: bool) -> void:
	stack.custom_minimum_size.x = 352 if phone else 314
	if not phone:
		_heading(stack, "CITY MAP")
	_label(stack, "WHERE TO?" if phone else "FIND A DESTINATION", FACE, 20, GOLD)
	var search = LineEdit.new()
	search.placeholder_text = "Search places in Dhaka"
	search.clear_button_enabled = true
	search.custom_minimum_size.y = 41
	search.add_theme_font_override("font", user_font)
	search.add_theme_font_size_override("font_size", 16)
	var field = _box(INK, 6, Color("#695b80"))
	field.content_margin_left = 12
	field.content_margin_right = 8
	search.add_theme_stylebox_override("normal", field)
	search.add_theme_stylebox_override("focus", _box(Color.TRANSPARENT, 6, MINT))
	search.text_changed.connect(_filter)
	search.text_submitted.connect(
		func(_s):
			if result_list.get_child_count() and result_list.get_child(0) is Button:
				result_list.get_child(0).pressed.emit()
				search.release_focus()
	)
	stack.add_child(search)
	var scroll = ScrollContainer.new()
	scroll.custom_minimum_size.y = 162 if phone else 332
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	stack.add_child(scroll)
	result_list = _stack(scroll, 5)
	if chosen.is_empty():
		chosen = {"pos": d.target, "name": d.objective, "kind": "objective"}
	place_text = _label(stack, "", null, 16, MINT)
	place_text.clip_text = true
	_filter("")
	var paths = _row(stack)
	if phone:
		_click(paths, "Ride", handset.prepare_ride, ROSE, WHITE)
	_click(paths, "Set GPS", func(): action.emit("gps", chosen), MINT, INK)
	_click(paths, "Fast travel", func(): action.emit("travel", chosen), TILE if phone else ROSE, WHITE)
	_select(chosen)


func _filter(query: String) -> void:
	_clear(result_list)
	var found = []
	for place in roads.places:
		if query.strip_edges().is_empty() or place.name.findn(query.strip_edges()) >= 0:
			found.append(place)
	found.sort_custom(func(a, b): return d.pos.distance_squared_to(a.pos) < d.pos.distance_squared_to(b.pos))
	for place in found:
		var cb = func(): _select(place)
		var row = _click(result_list, "  " + place.name, cb, TILE, WHITE, 15, 36)
		row.alignment = HORIZONTAL_ALIGNMENT_LEFT
		row.clip_text = true
		row.tooltip_text = place.name + "  ·  " + _distance(place.pos)
		row.set_meta("place", place)
		if chosen.get("name", "") == place.name:
			_highlight(row)
	if found.is_empty():
		_label(result_list, "No matching places", BODY, 15, LIGHT, true)


func _distance(p: Vector2) -> String:
	var dist = d.pos.distance_to(p)
	return "%.1f km" % (dist / 1000.0) if dist > 1000 else "%d m" % roundi(dist)


func _highlight(row: Button) -> void:
	if is_instance_valid(selected_row):
		selected_row.add_theme_stylebox_override("normal", _box(TILE))
		selected_row.add_theme_color_override("font_color", WHITE)
	selected_row = row
	if row:
		row.add_theme_stylebox_override("normal", _box(Color("#29434b"), 7, MINT))
		row.add_theme_color_override("font_color", MINT)


func _select(place: Dictionary) -> void:
	chosen = place
	_highlight(null)
	for row in result_list.get_children():
		if row is Button and row.get_meta("place", {}).get("name", "") == place.name:
			_highlight(row)
			break
	place_text.text = chosen.name + "   ·   " + _distance(chosen.pos)
	if is_instance_valid(map_view):
		_detail(chosen.pos)


func _map(stack: VBoxContainer) -> void:
	var tools = _row(stack)
	_click(tools, "You", func(): _detail(d.pos), TILE, MINT)
	_click(tools, "Objective", func(): _detail(d.target), TILE, GOLD)
	_click(tools, "Selected", func(): _detail(chosen.pos), TILE, WHITE)
	_click(tools, "All Dhaka", _overview, TILE, MINT)
	_click(tools, "−", func(): _zoom(0.67, map_view.size / 2.0), INK, MINT, 23, 39, 44)
	_click(tools, "+", func(): _zoom(1.5, map_view.size / 2.0), INK, MINT, 23, 39, 44)
	map_view = Control.new()
	map_view.clip_contents = true
	map_view.custom_minimum_size = Vector2(766, 470)
	map_view.size_flags_vertical = Control.SIZE_EXPAND_FILL
	map_view.mouse_default_cursor_shape = Control.CURSOR_CROSS
	stack.add_child(map_view)
	map_view.draw.connect(_draw_map)
	map_view.gui_input.connect(_map_input)
	zoom = (
		0.9 if d.get("arcade", false) else clampf(355.0 / maxf(1.0, d.pos.distance_to(d.target)), 0.31, 0.7)
	)
	map_center = (d.pos + d.target) * .5
	if d.pos.distance_to(d.target) > 1260:
		map_center = d.pos
	last_map = Vector2.INF
	_label(
		stack,
		"Drag to pan    ·    Scroll to zoom    ·    Click to pin                       © OpenStreetMap contributors",
		BODY,
		13,
		LIGHT,
		true
	)


var major := PackedVector2Array()
var city_bounds := Rect2()

var map_hits: Array = []


func _cache_major_roads() -> void:
	if major.is_empty():
		var nodes: PackedVector2Array = roads.get("_node")
		var edges: PackedInt32Array = roads.get("_roads")
		city_bounds = Rect2(nodes[0], Vector2.ZERO)
		for pt in nodes:
			city_bounds = city_bounds.expand(pt)
		for i in range(0, edges.size(), 3):
			if (edges[i + 2] & 7) >= 2:
				major.append(nodes[edges[i]])
				major.append(nodes[edges[i + 1]])


func _overview() -> void:
	# The broad view shows the entire original street network's arterials.
	# Work with packed pairs once to avoid building 138,000 dictionaries.
	if d.get("arcade", false):
		zoom = 0.78
		_focus(Vector2(100, 250))
		return
	_cache_major_roads()
	zoom = minf((map_view.size.x - 42) / city_bounds.size.x, (map_view.size.y - 35) / city_bounds.size.y)
	_focus(city_bounds.get_center())


func _detail(point: Vector2) -> void:
	zoom = maxf(zoom, 0.38)
	_focus(point)


func _focus(p: Vector2) -> void:
	map_center = p
	map_view.queue_redraw()


func _zoom(factor: float, at: Vector2) -> void:
	var point = (at - map_view.size / 2.0) / zoom
	if zoom * factor < 0.24 and major.is_empty() and not d.get("arcade", false):
		_cache_major_roads()
	zoom = clampf(zoom * factor, 0.012 if not major.is_empty() else 0.24, 3.5)
	_focus(map_center + point - (at - map_view.size / 2.0) / zoom)


func _map_input(e: InputEvent) -> void:
	if e is InputEventMouseMotion and e.button_mask & MOUSE_BUTTON_MASK_LEFT:
		dragging += e.relative.length()
		_focus(map_center - e.relative / zoom)
	elif e is InputEventMouseButton:
		if e.button_index == MOUSE_BUTTON_WHEEL_UP and e.pressed:
			_zoom(1.26, e.position)
		elif e.button_index == MOUSE_BUTTON_WHEEL_DOWN and e.pressed:
			_zoom(0.79, e.position)
		elif e.button_index == MOUSE_BUTTON_LEFT:
			if e.pressed:
				dragging = 0.0
			elif dragging < 6.0:
				var point = map_center + (e.position - map_view.size / 2.0) / zoom
				for hit in map_hits:
					if hit[0].has_point(e.position):
						_select(hit[1])
						return
				var road = roads.nearest(point)
				if not road.is_empty():
					var title: String = road.name if road.name else roads.district(road.pos)
					_select({"name": title + " · Pin", "kind": "pin", "pos": road.pos})


var last_map := Vector2.INF
var map_radius := 0.0
var map_areas: Array = []


func _draw_map() -> void:
	var view = Rect2(Vector2.ZERO, map_view.size)
	var screen = view.size / 2.0
	var xf = Transform2D(0, Vector2.ONE * zoom, 0, screen - map_center * zoom)
	map_view.draw_rect(view, Color("#20353a"))
	if zoom < 0.24 and not major.is_empty():
		map_view.draw_multiline(xf * major, Color("#759196"), 1.2, true)
	else:
		_draw_streets(xf, screen)
	if d.route.size() >= 2:
		map_view.draw_polyline(xf * d.route, HUD_DARK, 9, true)
		map_view.draw_polyline(xf * d.route, ROUTE, 5, true)
	var used = []
	if zoom < 0.24:
		for position in [d.pos, chosen.pos, d.target]:
			used.append(Rect2(xf * position - Vector2(22, 22), Vector2(44, 44)))
	map_hits.clear()
	for place in roads.places:
		var pt = xf * place.pos
		if not view.has_point(pt):
			continue
		var district = place.kind == "district"
		if zoom < 0.08 and not district:
			continue
		var size = 13 if zoom < 0.08 else 16 if district else 14
		var loc = pt + Vector2(25 if pt.distance_to(xf * chosen.pos) < 12 else 9, 5)
		var bounds = Rect2(
			loc - Vector2(3, 18), Vector2(user_font.get_string_size(place.name, 0, -1, size).x + 8, 24)
		)
		var region = bounds.merge(Rect2(pt - Vector2(7, 9), Vector2(14, 18)))
		var free = view.encloses(region)
		for occupied in used:
			if occupied.intersects(region):
				free = false
				break
		if not free and zoom < 0.24:
			continue
		if free:
			used.append(region.grow(3.0))
		map_hits.append([region if free else Rect2(pt - Vector2(7, 7), Vector2(14, 14)), place])
		map_view.draw_circle(pt, 5, INK, true, -1, true)
		map_view.draw_circle(pt, 3, MINT if district else WHITE, true, -1, true)
		if free:
			map_view.draw_string_outline(user_font, loc, place.name, 0, -1, size, 5, INK)
			map_view.draw_string(user_font, loc, place.name, 0, -1, size, MINT if district else WHITE)
	var goal = xf * d.target
	map_view.draw_circle(goal, 10, INK, true, -1, true)
	map_view.draw_circle(goal, 7, ROUTE, true, -1, true)
	if chosen:
		var dest = xf * chosen.pos
		map_view.draw_circle(dest, 18, Color(MINT, 0.3), true, -1, true)
		map_view.draw_arc(dest, 17, 0, TAU, 50, MINT, 3, true)
	var me = xf * d.pos
	var marker = (
		Transform2D(d.angle, me)
		* PackedVector2Array([Vector2(0, -14), Vector2(10, 10), Vector2(0, 6), Vector2(-10, 10)])
	)
	map_view.draw_circle(me, 15, Color(INK, 0.7), true, -1, true)
	map_view.draw_colored_polygon(marker, WHITE)
	var meters := 10
	for rule in [5000, 2000, 1000, 500, 250, 100, 50, 25]:
		if rule * zoom < 120:
			meters = rule
			break
	var ruler = Vector2(15, map_view.size.y - 14)
	map_view.draw_line(ruler, ruler + Vector2(meters * zoom, 0), INK, 6, true)
	map_view.draw_line(ruler, ruler + Vector2(meters * zoom, 0), WHITE, 2, true)
	var scale_label = (str(int(meters / 1000.0)) + " km") if meters >= 1000 else (str(meters) + " m")
	map_view.draw_string_outline(BODY, ruler - Vector2(0, 7), scale_label, 0, -1, 13, 4, INK)
	map_view.draw_string(BODY, ruler - Vector2(0, 7), scale_label, 0, -1, 13, WHITE)


func _draw_streets(xf: Transform2D, screen: Vector2) -> void:
	var radius = screen.length() / zoom
	if map_center.distance_to(last_map) + radius > map_radius or radius * 2.4 < map_radius:
		last_map = map_center
		map_radius = radius * 1.28
		map_cache = roads.nearby(last_map, map_radius)
		map_areas = _areas(last_map, map_radius)
	for area in map_areas:
		map_view.draw_colored_polygon(xf * area[0], area[1])
	var groups = [
		PackedVector2Array(),
		PackedVector2Array(),
		PackedVector2Array(),
		PackedVector2Array(),
		PackedVector2Array()
	]
	for road in map_cache:
		var pts: PackedVector2Array = groups[road.rank]
		pts.append(xf * road.a)
		pts.append(xf * road.b)
	for pass_id in 2:
		for rank in 5:
			var points: PackedVector2Array = groups[rank]
			if points.is_empty():
				continue
			var width = maxf(1.5, (7 + rank * 2) * zoom)
			var color = Color("#819d9e") if rank < 2 else Color("#d0d0c1")
			map_view.draw_multiline(
				points, INK if pass_id == 0 else color, width + (1.5 if pass_id == 0 else 0.0), true
			)


# Clip the large waterways once per neighbourhood, outside the draw loop.
func _areas(center: Vector2, radius: float) -> Array:
	var bounds = PackedVector2Array()
	for sign_pair in [Vector2(-1, -1), Vector2(1, -1), Vector2(1, 1), Vector2(-1, 1)]:
		bounds.append(center + sign_pair * radius)
	var pieces = []
	for area in roads.polygons(center, radius):
		var color = Color("#205164") if area.water else Color("#315751")
		for piece in Geometry2D.intersect_polygons(area.points, bounds):
			if piece.size() >= 3 and not Geometry2D.triangulate_polygon(piece).is_empty():
				pieces.append([piece, color])
	return pieces


# The original Sadarghat wallpaper is baked into riverfront.svg at port time.
func _phone_header(stack: VBoxContainer) -> void:
	var title = Control.new()
	title.custom_minimum_size.y = 182
	stack.add_child(title)
	var picture_path := "res://ui/riverfront.svg"
	if ResourceLoader.exists(picture_path):
		var art: Texture2D = load(picture_path)
		title.draw.connect(
			func():
				var rect = Rect2(Vector2.ZERO, title.size)
				title.draw_texture_rect_region(art, rect, Rect2(0, 210, 720, 372))
				for upper in [true, false]:
					var y = 0 if upper else rect.size.y
					var end = 72 if upper else y - 60
					var shade = Color("#100f31cc")
					var clear = Color(shade, 0.0)
					title.draw_polygon(
						PackedVector2Array(
							[
								Vector2(0, y),
								Vector2(rect.size.x, y),
								Vector2(rect.size.x, end),
								Vector2(0, end)
							]
						),
						PackedColorArray([shade, shade, clear, clear])
					)
		)
	var brand = _label(title, "Dhaka", SCRIPT, 34, WHITE)
	brand.position = Vector2(14, 3)
	brand.add_theme_color_override("font_shadow_color", INK)
	brand.add_theme_constant_override("shadow_offset_y", 2)
	var close = _command(title, "×", "resume", null, Color("#17132ac9"), WHITE, 22, 33, 34)
	close.position = Vector2(308, 10)
	close.tooltip_text = "Back to the streets   Esc"
	var district = _label(title, d.district, user_font, 17, WHITE)
	district.position = Vector2(12, 151)
	district.size = Vector2(194, 23)
	district.clip_text = true
	var money = _label(title, "৳ " + _money(d.money), null, 18, MINT)
	money.size = Vector2(130, 23)
	money.position = Vector2(208, 151)
	money.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
