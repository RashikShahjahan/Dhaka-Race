extends RefCounted
## Offline phone apps. All fares, timestamps and payment history refer to
## in-game trips. The phone never accesses an external service.
const DATA = preload("res://scripts/phone_data.gd")
const MINT = Color("#59ffcb")
const ROSE = Color("#ff397e")
const GOLD = Color("#ffe451")
const INK = Color("#19152d")
const TILE = Color("#382f50")
const LIGHT = Color("#cec7df")
const WHITE = Color.WHITE
const HEAD = preload("res://ui/head.ttf")
const BODY = preload("res://ui/barlow.ttf")
const BN = preload("res://ui/bn.ttf")
const APPS = {
	"ride": "Ride",
	"traffic": "Traffic",
	"atlas": "Map",
	"bag": "Bag",
	"wallet": "Wallet",
	"messages": "Chats",
	"camera": "Camera",
	"radio": "Radio"
}
const VEHICLES = {"cng": "CNG", "bike": "Motorbike", "sedan": "Car"}
const DAYS = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"]

var host
var current := ""
var inventory := true
var textures := {}
var history: Array = []
var chats: Array = []
var path := ""
var balance := -1
var ride_kind := "cng"
var route := PackedVector2Array()
var distance := 0.0
var travel_time := 0.0
var snapshot: Image
var sound
var d: Dictionary = {}


func setup(hud):
	host = hud
	reset()


func reset():
	if current == "messages" and is_instance_valid(sound):
		sound.stop_speech()
	current = ""
	snapshot = null
	ride_kind = "cng"


func update(data: Dictionary):
	d = data
	var slot = "user://phone-arcade.json" if d.get("arcade", false) else "user://phone-dhaka.json"
	slot = data.get("phone_path", slot)
	if slot != path:
		path = slot
		history = []
		chats = []
		balance = d.money
		if FileAccess.file_exists(path):
			var stored = JSON.parse_string(FileAccess.get_file_as_string(path))
			if stored is Dictionary:
				history = stored.get("history", [])
				chats = stored.get("chats", [])
	if balance != d.money:
		var diff = d.money - balance
		var what: String = d.get("toast", "").split("−৳")[0].split("+৳")[0].strip_edges()
		if what.is_empty():
			what = "Expense" if diff < 0 else "Payment"
		history.push_front({"name": what, "amount": diff, "where": d.district, "at": _time()})
		while history.size() > 30:
			history.pop_back()
		balance = d.money
		_store()


func _store():
	var file = FileAccess.open(path, FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify({"history": history, "chats": chats}))
		file.close()


func remember(dialogue):
	if not is_instance_valid(dialogue) or d.is_empty():
		return
	var speaker: String = dialogue.speaker_name
	var text: String = dialogue._words.text
	sound = dialogue._audio
	if not chats.is_empty() and chats[0].speaker == speaker and text == chats[0].text:
		return
	chats.push_front(
		{
			"speaker": speaker,
			"text": text,
			"at": _time(),
			"where": d.district,
			"voice": dialogue._voice,
			"pitch": dialogue._pitch,
			"detail": dialogue._brief.text if dialogue._reviewing else ""
		}
	)
	while chats.size() > 32:
		chats.pop_back()
	_store()


func _day() -> int:
	return (2 + floori((18.0 + float(d.get("elapsed", 0)) / 30.0) / 24.0)) % 7


func _hour() -> float:
	return {"Day": 13.0, "Sunset": 18.0, "Night": 1.0}.get(
		d.sky, fposmod(18.0 + float(d.get("elapsed", 0)) / 30.0, 24.0)
	)


func _time() -> String:
	var h = _hour()
	return "%s   %02d:%02d" % [DAYS[_day()], floori(h), floori(h * 60) % 60]


func _open(page: String):
	if current == "messages" and is_instance_valid(sound):
		sound.stop_speech()
	if page == "atlas":
		host.action.emit("map", null)
		return
	if page == "camera":
		host.overlay.hide()
		await RenderingServer.frame_post_draw
		if not is_instance_valid(host) or host.mode != "phone":
			return
		snapshot = host.get_viewport().get_texture().get_image()
		host.overlay.show()
	current = page
	host._build()


func _icon(key: String):
	if not textures.has(key):
		var img = Image.new()
		if img.load_svg_from_string(DATA.ICONS[key]) == OK:
			textures[key] = ImageTexture.create_from_image(img)
	return textures.get(key)


func _copy(parent: Node, s: String, color := LIGHT, size := 15):
	var l = host._label(parent, s, null, size, color)
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	return l


func _scroll(parent: Node):
	var list = ScrollContainer.new()
	list.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	list.size_flags_vertical = Control.SIZE_EXPAND_FILL
	parent.add_child(list)
	return host._stack(list, 10)


func build(stack: VBoxContainer):
	stack.custom_minimum_size = Vector2(352, 566)
	if current == "":
		host._phone_header(stack)
		var strip = host._row(stack)
		host._label(strip, _time(), BODY, 15, LIGHT).size_flags_horizontal = Control.SIZE_EXPAND_FILL
		host._label(strip, d.weather + "   ·   " + d.sky, BODY, 15, MINT)
		var grid = GridContainer.new()
		grid.columns = 4
		grid.add_theme_constant_override("h_separation", 4)
		grid.add_theme_constant_override("v_separation", 7)
		stack.add_child(grid)
		for app in APPS:
			var btn = host._click(grid, APPS[app], _open.bind(app), Color("#191632"), WHITE, 15, 86)
			btn.icon = _icon(app)
			btn.icon_alignment = HORIZONTAL_ALIGNMENT_CENTER
			btn.vertical_icon_alignment = VERTICAL_ALIGNMENT_TOP
			btn.add_theme_constant_override("icon_max_width", 52)
			btn.add_theme_constant_override("v_separation", 4)
			btn.add_theme_stylebox_override("normal", host._box(Color.TRANSPARENT))
		var space = Control.new()
		space.size_flags_vertical = Control.SIZE_EXPAND_FILL
		stack.add_child(space)
		var title = host._label(stack, d.mission.to_upper(), HEAD, 20, GOLD)
		title.clip_text = true
		var detail = host._label(stack, d.objective, null, 15, LIGHT)
		detail.clip_text = true
		var apps = host._row(stack)
		host._command(apps, "Missions", "pause", null, TILE, GOLD)
		host._command(apps, "Start taxi shift", "taxi", null, TILE, MINT)
		return
	var row = host._row(stack)
	host._click(row, "<", _open.bind("ride" if current == "book" else ""), TILE, MINT, 19, 37, 40).tooltip_text = "Back"
	var key = "ride" if current == "book" else current
	var icon = TextureRect.new()
	icon.texture = _icon(key)
	icon.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	icon.custom_minimum_size.x = 36
	row.add_child(icon)
	host._label(row, APPS[key], HEAD, 24).size_flags_horizontal = Control.SIZE_EXPAND_FILL
	host._label(row, "৳ " + host._money(d.money), null, 18, MINT)
	host._command(row, "×", "resume", null, TILE, WHITE, 20, 37, 37)
	stack.add_child(HSeparator.new())
	match current:
		"ride":
			if d.mission == "Passenger ride":
				_active_ride(stack)
			else:
				host._directory(stack, true)
		"book":
			_booking(stack)
		"wallet":
			_wallet(stack)
		"messages":
			_chats(stack)
		"bag":
			_bag(stack)
		"camera":
			_photo(stack)
		"radio":
			_radio(stack)
		"traffic":
			_traffic(stack)
	var nav = host._row(stack)
	host._click(nav, "Home", _open.bind(""), TILE, MINT, 15, 35)
	host._command(nav, "Close", "resume", null, TILE, WHITE, 15, 35)


func _wallet(parent: Node):
	host._label(parent, "Available cash", BODY, 16, LIGHT)
	host._label(parent, "৳ " + host._money(d.money), null, 32, MINT)
	host._label(parent, "RECENT ACTIVITY", HEAD, 21, GOLD)
	var rows = _scroll(parent)
	if history.is_empty():
		_copy(rows, "Earn a mission reward, book a ride or shop to see your transactions here.")
	for receipt in history:
		var line = host._row(rows)
		var entry = host._label(line, receipt.name, null, 15)
		entry.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		entry.clip_text = true
		var amount = int(receipt.amount)
		host._label(
			line,
			("−" if amount < 0 else "+") + "৳ " + host._money(absi(amount)),
			null,
			16,
			ROSE if amount < 0 else MINT
		)
		host._label(rows, receipt.where + "   ·   " + receipt.at, BODY, 13, LIGHT)
		rows.add_child(HSeparator.new())


func _chats(parent: Node):
	host._label(parent, "RECENT CONVERSATIONS", HEAD, 21, GOLD)
	var rows = _scroll(parent)
	if chats.is_empty():
		_copy(rows, "শহরের মানুষের সঙ্গে কথা বললে এখানে সেই কথাগুলো দেখতে পাবেন।", WHITE, 18)
		_copy(
			rows,
			"Press E to leave your car, then F near someone to talk. You can replay the latest line from each conversation here."
		)
		return
	for message in chats:
		host._label(rows, message.speaker, BN, 20, MINT)
		host._label(rows, message.where + "    ·    " + message.at, BODY, 14, LIGHT)
		_copy(rows, message.text, WHITE, 18)
		if not message.get("detail", "").is_empty():
			_copy(rows, message.detail, GOLD, 14)
		var replay = host._click(rows, "আবার শুনুন   ·   Replay", _listen.bind(message), TILE, MINT)
		if d.muted:
			replay.text = "Sound is muted"
			replay.disabled = true
		rows.add_child(HSeparator.new())


func _listen(message: Dictionary):
	if not is_instance_valid(sound):
		sound = host.get_parent().get("audio")
	if is_instance_valid(sound):
		sound.speak(message.text, int(message.voice), message.pitch)


func _bag(parent: Node):
	var tabs = host._row(parent)
	host._click(
		tabs,
		"In my bag",
		_show_inventory.bind(true),
		MINT if inventory else TILE,
		INK if inventory else WHITE
	)
	host._click(
		tabs,
		"Nearby shops",
		_show_inventory.bind(false),
		TILE if inventory else MINT,
		WHITE if inventory else INK
	)
	if not inventory:
		_nearby(parent)
		return
	host._label(
		parent, "Fullness  %d%%     Energy  %d%%" % [roundi(d.food), roundi(d.energy)], BODY, 17, GOLD
	)
	var rows = _scroll(parent)
	if not d.bag:
		_copy(rows, "Your bag is empty. Walk to a shop, use G to enter, then press B to buy an item.")
	for item in d.bag.values():
		_copy(rows, item.name + "   × " + str(item.count), WHITE, 17)
		_copy(rows, item.bn + "   ·   " + item.unit)
		if item.heal > 0:
			host._command(
				rows, "Drink" if item.group == "drink" else "Eat", "consume", item.id, TILE, MINT, 16, 35
			)
		rows.add_child(HSeparator.new())
	if d.vehicle != "foot" and d.mission != "Passenger ride" and absf(d.speed) < .25 and not d.time_left:
		host._command(parent, "Nap in vehicle   ·   2 hours", "nap", null, TILE, GOLD)


func _show_inventory(on: bool):
	inventory = on
	host._build()


func _nearby(parent: Node):
	host._label(parent, "NEARBY SHOPS & PLACES", HEAD, 21, GOLD)
	_copy(parent, "Select a place for GPS. On foot, press G at the entrance and B to buy.")
	var rows = _scroll(parent)
	var doors = d.get("gates", []).duplicate()
	doors.sort_custom(func(a, b): return d.pos.distance_to(a.pos) < d.pos.distance_to(b.pos))
	var seen = {}
	for gate in doors:
		if seen.has(gate.en):
			continue
		seen[gate.en] = true
		var place = {"name": gate.en, "pos": gate.pos, "kind": gate.type}
		var text = gate.en + "    ·    " + host._distance(gate.pos)
		var btn = host._command(rows, text, "gps", place, TILE, MINT, 15, 40)
		btn.clip_text = true
		if seen.size() >= 28:
			break
	if seen.is_empty():
		_copy(rows, "No shops close by. Try the city map to explore a different district.")


func _radio(parent: Node):
	var box = CenterContainer.new()
	box.size_flags_vertical = Control.SIZE_EXPAND_FILL
	parent.add_child(box)
	var art = TextureRect.new()
	art.texture = _icon("radio")
	box.add_child(art)
	host._label(parent, "PADMA NIGHTS", HEAD, 31, WHITE, true)
	host._label(parent, "Radio Dhaka", BODY, 18, LIGHT, true)
	host._command(parent, "Radio", "radio", null, MINT, INK)
	host._command(parent, "Sound", "mute")


func _photo(parent: Node):
	if snapshot == null:
		_copy(parent, "Camera unavailable.")
		return
	var photo = TextureRect.new()
	photo.texture = ImageTexture.create_from_image(snapshot)
	photo.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	photo.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	photo.custom_minimum_size.y = 206
	parent.add_child(photo)
	host._label(parent, d.district + "    ·    " + _time(), BODY, 16, MINT)
	var caption = _copy(parent, "A photo of your current view. Close the phone to change the camera angle.")
	caption.size_flags_vertical = Control.SIZE_EXPAND_FILL
	host._click(parent, "Save photo", _save_photo.bind(caption), ROSE, WHITE)


func _save_photo(caption: Label):
	var folder = OS.get_system_dir(OS.SYSTEM_DIR_PICTURES)
	var filename = "Dhaka-Drive-" + Time.get_datetime_string_from_system().replace(":", "-") + ".png"
	if folder.is_empty() or snapshot.save_png(folder.path_join(filename)) != OK:
		folder = OS.get_user_data_dir()
		if snapshot.save_png(folder.path_join(filename)) != OK:
			caption.text = "Unable to save the photo."
			return
	caption.text = "Saved in " + folder.path_join(filename)


# The offline game uses half-hour index samples, with separate profiles for
# workdays and Friday/Saturday. Interpolate the closest corridors by distance.
func _profile(pos: Vector2) -> Dictionary:
	var basis := "Dhaka"
	var profiles = []
	var best_dist = 1440000.0
	var total = 0.0
	var peak = 0.0
	for area in DATA.AREAS:
		var nearest = 1440000.0
		var xy = area.xy
		for i in range(0, xy.size(), 2):
			nearest = minf(nearest, pos.distance_squared_to(Vector2(xy[i], xy[i + 1])))
		if nearest >= 1440000.0:
			continue
		best_dist = minf(best_dist, nearest)
		var score = pow((1 - nearest / 1440000.0) / (1 + nearest / 32400.0), 2.0)
		if score > peak:
			basis = area.name
			peak = score
		total += score
		profiles.append([area.mci, score])
	var weight = 0.9 * (1.0 - best_dist / 1440000.0)
	for value in profiles:
		value[1] *= weight / total
	return {"basis": basis, "curves": profiles, "base": 1.0 - weight, "rank": host.roads.nearest(pos).rank}


func _sample(curve: Array, index: int) -> float:
	var day = posmod(_day() + floori(index / 48.0), 7)
	return curve[posmod(index, 48) + (48 if day >= 5 else 0)] / 1000.0


func _traffic_speed(profile: Dictionary, hour: float) -> int:
	if d.arcade:
		return 24
	var x = hour * 2.0 - 0.5
	var index = floori(x)
	var level = 0.0
	for j in 2:
		var reading = _sample(DATA.CITY, index + j) * profile.base
		for curve in profile.curves:
			reading += _sample(curve[0], index + j) * curve[1]
		level += reading * ((x - index) if j else (1.0 - x + index))
	level = clampf(level, 1.0, 4.0)
	var bucket = mini(2, floori(level) - 1)
	var speeds = [30.0, 15.0, 7.0, 4.0]
	var pace = lerpf(speeds[bucket], speeds[bucket + 1], level - bucket - 1.0) / 30.0
	var free = [15.12, 18.36, 29.0, 26.0, 30.0][profile.rank]
	return roundi(free * pace * (0.81 if d.weather == "Rain" else 1.0))


func _traffic(parent: Node):
	if d.arcade:
		_copy(parent, "Traffic profiles cover Full Dhaka. Arcade uses a fictional road grid.").size_flags_vertical = (
			Control.SIZE_EXPAND_FILL
		)
		return
	var profile = _profile(d.pos)
	var data = []
	for hour in 24:
		data.append(_traffic_speed(profile, hour))
	host._label(parent, d.district + "    ·    " + _time(), BODY, 18, LIGHT)
	host._label(parent, "%d KM/H" % _traffic_speed(profile, _hour()), HEAD, 38, MINT)
	_copy(parent, "Estimated speed  ·  " + profile.basis + " profile")
	var chart = Control.new()
	chart.custom_minimum_size.y = 131
	parent.add_child(chart)
	chart.draw.connect(
		func():
			var width = chart.size.x / 24.0
			for i in 24:
				var height = 96.0 * data[i] / maxf(1.0, data.max())
				chart.draw_style_box(
					host._box(GOLD if i == int(_hour()) else MINT, 3),
					Rect2(i * width, 103 - height, width - 4, height)
				)
				if i % 6 == 0 or i == 23:
					chart.draw_string(BODY, Vector2(i * width - 1, 123), "%02d" % i, 0, -1, 13, LIGHT)
	)
	_copy(parent, "Fastest at %02d:00    ·    %d km/h" % [data.find(data.max()), data.max()], GOLD)
	host._label(parent, "AROUND DHAKA", HEAD, 19, MINT)
	var cities = host._row(parent, 5)
	for key in ["Farmgate", "Shahbagh", "Gabtoli"]:
		for place in host.roads.places:
			if place.name.trim_suffix(" Roundabout") == key:
				var label = key + "\n" + str(_traffic_speed(_profile(place.pos), _hour())) + " km/h"
				var loc = host._command(cities, label, "gps", place, TILE, WHITE, 14, 51)
				loc.tooltip_text = "Set GPS to " + place.name
				break
	_copy(parent, "Estimates use the original game’s 81 offline route profiles, weather and weekday.", LIGHT, 14).size_flags_vertical = (
		Control.SIZE_EXPAND_FILL
	)


func _active_ride(parent: Node):
	host._label(parent, "ON THE WAY", HEAD, 22, GOLD)
	_copy(parent, d.objective, WHITE, 20)
	route = d.route.duplicate()
	if not route.is_empty():
		route[0] = d.pos
	distance = 0.0
	for i in range(1, route.size()):
		distance += route[i - 1].distance_to(route[i])
	var track = Control.new()
	track.custom_minimum_size.y = 138
	track.clip_contents = true
	track.size_flags_vertical = Control.SIZE_EXPAND_FILL
	parent.add_child(track)
	track.draw.connect(_draw_route.bind(track))
	var left = "%.1f km" % (distance / 1000.0) if distance > 999 else "%d m" % roundi(distance)
	host._label(parent, left + " left   ·   Fare paid", BODY, 17, MINT)
	_copy(parent, "Resume the ride, then press Space to skip to your destination or E to get out.")
	host._command(parent, "Resume ride", "resume", null, ROSE, WHITE)


func prepare_ride():
	route = host.roads.route(d.pos, host.chosen.pos)
	distance = 0.0
	for i in range(1, route.size()):
		distance += route[i - 1].distance_to(route[i])
	var count = clampi(ceili(distance / 500.0), 1, 24)
	var index = 1
	var along = 0.0
	travel_time = 0.0
	for i in count:
		var meter = distance * (i + 0.5) / count
		while index < route.size() - 1 and along + route[index - 1].distance_to(route[index]) < meter:
			along += route[index - 1].distance_to(route[index])
			index += 1
		if route.size() < 2:
			break
		var sample = route[index - 1].move_toward(route[index], meter - along)
		var pace = 24 if d.arcade else _traffic_speed(_profile(sample), _hour())
		travel_time += (distance / count) * 3.6 / maxf(4, pace)
	_open("book")


func _quote(kind: String) -> Dictionary:
	var pace = {"cng": 1.0, "bike": 1.23, "sedan": 1.11}[kind]
	var minutes = maxi(1, ceili(travel_time / 60.0 / pace))
	var km = distance / 1000.0
	# No waiting charge is added at unsimulated traffic lights.
	var cost = 40.0 + 12.0 * maxf(0, km - 2)
	if kind == "bike":
		cost = 30.0 + 12.0 * km + 0.5 * minutes
	if kind == "sedan":
		cost = 40.0 + 18.0 * km + 3.0 * minutes
	var request = host.chosen.duplicate()
	request.merge(
		{"price": roundi(cost), "ride_kind": kind, "route": route, "minutes": minutes, "distance": distance},
		true
	)
	return request


func _booking(parent: Node):
	var name_row = host._row(parent)
	var location = host._label(name_row, host.chosen.name, null, 18, WHITE)
	location.clip_text = true
	location.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	host._click(name_row, "Edit", _open.bind("ride"), TILE, MINT, 15, 31, 56)
	host._label(
		parent,
		(
			("%.1f km" % (distance / 1000.0) if distance > 999 else "%d m" % roundi(distance))
			+ " by road  ·  "
			+ d.weather
		),
		BODY,
		15,
		LIGHT
	)
	var track = Control.new()
	track.custom_minimum_size.y = 116
	track.clip_contents = true
	track.size_flags_vertical = Control.SIZE_EXPAND_FILL
	parent.add_child(track)
	track.draw.connect(_draw_route.bind(track))
	for kind in VEHICLES:
		var trip = _quote(kind)
		var selected = ride_kind == kind
		var caption = (
			"%s     ·     ~%d min     ·     ৳ %s" % [VEHICLES[kind], trip.minutes, host._money(trip.price)]
		)
		var choose = func():
			ride_kind = kind
			host._build()
		host._click(parent, caption, choose, MINT if selected else TILE, INK if selected else WHITE, 16, 37)
	var request = _quote(ride_kind)
	var reason = ""
	if absf(d.speed) > 5:
		reason = "Slow down before booking"
	elif d.pos.distance_to(host.roads.nearest(d.pos).pos) > 12:
		reason = "Walk closer to a road"
	elif distance < 12:
		reason = "You are already there"
	elif request.price > d.money:
		reason = "Not enough cash"
	var title = "Request " + VEHICLES[ride_kind] + "    ·    ৳ " + host._money(request.price)
	var button = host._command(parent, reason if reason else title, "ride", request, ROSE, WHITE, 17, 43)
	button.disabled = not reason.is_empty()
	_copy(
		parent, "Game fare estimate based on the original rate schedule. Trip times vary by route.", LIGHT, 13
	)


func _draw_route(track: Control):
	track.draw_style_box(host._box(Color("#2a2449")), Rect2(Vector2.ZERO, track.size))
	if route.size() < 2:
		return
	var bounds = Rect2(route[0], Vector2.ZERO)
	for p in route:
		bounds = bounds.expand(p)
	var extent = track.size - Vector2(38, 32)
	var scale = minf(extent.x / maxf(1, bounds.size.x), extent.y / maxf(1, bounds.size.y))
	var xf = Transform2D(0, Vector2.ONE * scale, 0, track.size * 0.5 - bounds.get_center() * scale)
	var points = xf * route
	var center = bounds.get_center()
	var radius = track.size.length() / (2.0 * scale)
	if radius < 1750 or d.arcade:
		for area in host._areas(center, radius):
			var color = Color("#285472") if area[1].b > area[1].g else Color("#32464b")
			track.draw_colored_polygon(xf * area[0], color)
		var streets = PackedVector2Array()
		for street in host.roads.nearby(center, radius):
			streets.append(xf * street.a)
			streets.append(xf * street.b)
		if not streets.is_empty():
			track.draw_multiline(streets, Color("#554d72"), clampf(7 * scale, 1.0, 7.5), true)
	else:
		host._cache_major_roads()
		track.draw_multiline(xf * host.major, Color("#554d72"), 1.1, true)
	if distance > 0.5:
		track.draw_polyline(points, INK, 8, true)
		track.draw_polyline(points, MINT, 4, true)
	for i in [0, -1]:
		track.draw_circle(points[i], 7, WHITE, true, -1, true)
		track.draw_circle(points[i], 5, ROSE if i else MINT, true, -1, true)
