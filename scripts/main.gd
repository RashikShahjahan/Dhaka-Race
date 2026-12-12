extends Node3D
## Game coordinates are metres in the original map's horizontal X/Z plane.
## A positive heading turns clockwise from north (-Z).
const Actors = preload("res://scripts/actors.gd")
const Screens = preload("res://scripts/hud.gd")
const VEHICLES = {
	"coupe": ["Bengal GT", 39.0, 1.04, 1.23],
	"bus": ["Dhaka Express", 24.0, 1.23, 2.68],
	"bike": ["Motorbike", 33.0, .42, .60],
	"cng": ["CNG", 21.0, .74, .65],
	"rickshaw": ["Rickshaw", 12.0, .72, .70],
	"sedan": ["City Sedan", 32.0, .96, 1.13],
	"taxi": ["City Taxi", 32.0, .96, 1.13],
	"police": ["Patrol", 34.0, .98, 1.12],
	"foot": ["foot", 6.0, .36, 0.0]
}
const CAMERAS := ["Chase", "High", "Close", "Hood"]
const SETTINGS = {
	"sky": ["Cycle", "Sunset", "Night", "Day"],
	"weather": ["Clear", "Rain", "Auto"],
	"quality": ["High", "Ultra", "Performance"]
}
const PHOTO_CONTROLS := "DRAG  Orbit     ·     SCROLL  Zoom     ·     F12  Save photo     ·     V  Exit"
const NUTRITION = {"drink": [5, 18], "snack": [26, 7], "meal": [60, 14], "food": [18, 6]}
var bag: Dictionary = {}
var food := 56.
var energy := 67.
var save_path := "user://drive.cfg"
var config = ConfigFile.new()
var roads
var jobs = preload("res://scripts/missions.gd").new()
var city = preload("res://scripts/city.gd").new()
var sky = preload("res://scripts/sky.gd").new()
var traffic = preload("res://scripts/traffic.gd").new()
var audio = preload("res://scripts/audio.gd").new()
var hud = Screens.new()
var cam = preload("res://scripts/driving_camera.gd").new()
var vehicle_fx = preload("res://scripts/vehicle_effects.gd").new()
var driver: Node3D
var ring = MeshInstance3D.new()
var photo_hint := Label.new()
var capturing := false
var room
var shop
var dialogue
var door := {}
var arcade := false
var pos := Vector2(1016, 10446)
var angle := -1.055
var kind := "coupe"
var foot := false
var speed := 0.0
var steer := 0.0
var throttle := 0.0
var braking := false
var drift := 0.0
var travel_heading := 0.0
var previous_pos := Vector2.ZERO
var previous_angle := 0.0
var shown_speed := 0.0
var suspension_pitch := 0.0
var suspension_roll := 0.0
var wetness := 0.0
var money := 2500
var health := 100.0
var heat := 0
var cooldown := 0.0
var hit_timer := 0.0
var owned := [0]
var paint := 0
var engine := false
var body := false
var prefs := {
	"sky": "Cycle",
	"weather": "Clear",
	"quality": "High",
	"camera": 0,
	"radio": true,
	"muted": false,
	"assist": true
}
var elapsed := 0.0
var silent_hud := false
var ride := {}
var waypoint := 0
var parcel := {}
var parcels_done := 0
var running := false
var stopping := false
var toast := ""
var toast_time := 0.0
var save_time := 0.0
var _original_low_usage := false
var _original_sleep_usec := 0
var _idle := false


func _ready():
	_original_low_usage = OS.low_processor_usage_mode
	_original_sleep_usec = OS.low_processor_usage_mode_sleep_usec
	get_tree().auto_accept_quit = false
	config.load(save_path)
	arcade = config.get_value("settings", "arcade", false)
	for option in prefs:
		prefs[option] = config.get_value("settings", option, prefs[option])
	prefs.camera = clampi(int(prefs.camera), 0, CAMERAS.size() - 1)
	if arcade:
		roads = preload("res://scripts/arcade.gd").new()
		pos = Vector2(-2, 372)
		angle = 0
	else:
		roads = preload("res://scripts/roads.gd").new()
	jobs.setup(roads, pos)
	jobs.reward.connect(func(amount): money += amount)
	jobs.pursuit.connect(_pursuit)
	jobs.notice.connect(_notice)
	jobs.completed.connect(_win)
	_restore()
	wetness = _weather_target()
	add_child(cam)
	cam.far = 375.
	cam.near = .09
	cam.current = true
	add_child(sky)
	sky.setup(cam, arcade)
	add_child(city)
	city.setup(roads, arcade)
	add_child(traffic)
	traffic.setup(roads, Actors)
	add_child(audio)
	audio.set_muted(prefs.muted)
	audio.set_radio(prefs.radio)
	add_child(vehicle_fx)
	add_child(ring)
	var mesh = TorusMesh.new()
	mesh.inner_radius = 3.45
	mesh.outer_radius = 3.83
	ring.mesh = mesh
	var glow = StandardMaterial3D.new()
	glow.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	glow.albedo_color = Color(2.2, 1.38, .12)
	ring.material_override = glow
	ring.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(hud)
	hud.setup(roads)
	hud.action.connect(_action)
	_setup_photo()
	_swap(kind)
	if foot:
		traffic.park("coupe", roads.nearest(pos).pos, angle)
	traffic.step(0.0, pos, angle, speed, heat, foot)
	_render(0.)
	_ui()
	get_viewport().size_changed.connect(_viewport_resized)


func _exit_tree():
	_set_idle(false)


func _swap(next: String):
	if driver:
		driver.queue_free()
	kind = next
	foot = kind == "foot"
	driver = Actors.person() if foot else Actors.vehicle(kind)
	add_child(driver)
	if kind == "coupe" and paint != 0:
		Actors.paint(driver, Screens.COLORS[paint])
	audio.vehicle = kind
	speed = 0.
	steer = 0.
	drift = 0.
	throttle = 0.
	braking = false
	travel_heading = angle
	shown_speed = 0.0
	suspension_pitch = 0.0
	suspension_roll = 0.0
	cam.reset(angle)
	vehicle_fx.set_vehicle(kind, VEHICLES[kind][2], VEHICLES[kind][3])


func _face(a: float) -> Vector2:
	return Vector2(sin(a), -cos(a))


func _weather_target() -> float:
	if prefs.weather == "Auto":
		var clock := fposmod(elapsed, 720.0)
		return smoothstep(110.0, 190.0, clock) - smoothstep(373.0, 485.0, clock)
	return float(prefs.weather == "Rain")


func _render(dt: float):
	if dt == 0.0:
		previous_pos = pos
		previous_angle = angle
	var fraction := Engine.get_physics_interpolation_fraction()
	var point := previous_pos.lerp(pos, fraction)
	var heading := lerp_angle(previous_angle, angle, fraction)
	driver.position = Vector3(point.x, 0.0, point.y)
	if foot:
		driver.rotation.y = -heading
		Actors.walk(driver, speed, elapsed)
	else:
		var response := 1.0 - exp(-dt * 8.0)
		var acceleration := clampf((speed - shown_speed) * 0.094, -1.0, 1.0)
		shown_speed = lerpf(shown_speed, speed, response)
		suspension_pitch = lerpf(suspension_pitch, acceleration * 0.053, response)
		suspension_roll = lerpf(suspension_roll, -steer * smoothstep(1.0, 23.0, absf(speed)) * 0.041, response)
		driver.rotation = Vector3(suspension_pitch, -heading, suspension_roll)
		Actors.update_car(driver, speed, dt, steer, braking)
	cam.follow(point, heading, kind, VEHICLES[kind][3], speed, steer, prefs.camera, roads, dt)
	if dt > 0.0:
		wetness = lerpf(wetness, _weather_target(), 1.0 - exp(-dt * 0.45))
	_update_world()
	vehicle_fx.position = driver.position
	vehicle_fx.rotation.y = -heading
	vehicle_fx.show_drive(sky.night, wetness, absf(speed), drift, braking, prefs.quality)
	ring.position = Vector3(jobs.target.x, .07, jobs.target.y)
	ring.visible = not cam.photo and not ride and pos.distance_to(jobs.target) < 150.0


func _update_world():
	RenderingServer.global_shader_parameter_set(&"city_time", elapsed)
	sky.apply(prefs.sky, prefs.weather, prefs.quality, elapsed, wetness)
	audio.raining = wetness > 0.2
	city.update(pos, cam, sky.night, wetness, prefs.quality)


func _viewport_resized():
	if not room and (cam.photo or hud.mode or dialogue):
		_update_world()


func _setup_photo():
	var layer := CanvasLayer.new()
	layer.layer = 20
	add_child(layer)
	layer.add_child(photo_hint)
	photo_hint.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_WIDE)
	photo_hint.offset_top = -58.0
	photo_hint.offset_bottom = -21.0
	photo_hint.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	photo_hint.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	photo_hint.mouse_filter = Control.MOUSE_FILTER_IGNORE
	photo_hint.add_theme_font_size_override("font_size", 16)
	photo_hint.add_theme_color_override("font_outline_color", Color(0.03, 0.055, 0.06, 0.92))
	photo_hint.add_theme_constant_override("outline_size", 7)
	photo_hint.hide()


func _toggle_photo():
	if capturing:
		return
	cam.set_photo(not cam.photo)
	photo_hint.text = PHOTO_CONTROLS
	photo_hint.visible = cam.photo
	if cam.photo:
		audio.update(0.0, speed, throttle, drift, heat, foot, true)
	# Snap the frozen subject and its effects to the simulation pose before orbiting.
	_render(0.0)
	_ui()


func _capture_photo():
	if capturing or DisplayServer.get_name() == "headless":
		return
	capturing = true
	photo_hint.hide()
	await RenderingServer.frame_post_draw
	var image := get_viewport().get_texture().get_image()
	var folder := ProjectSettings.globalize_path("user://photos")
	var result := DirAccess.make_dir_recursive_absolute(folder)
	var stamp := Time.get_datetime_string_from_system().replace(":", "-")
	var file := "Dhaka-%s-%03d.png" % [stamp, Time.get_ticks_msec() % 1000]
	if result == OK and not image.is_empty():
		result = image.save_png(folder.path_join(file))
	photo_hint.text = ("Saved in photos/" + file if result == OK and not image.is_empty() else "Could not save photo") + "     ·     V  Exit"
	photo_hint.show()
	capturing = false


func _ui():
	var prompt = ""
	if foot:
		door = {}
		var reach = 4.0
		for gate in city.gates:
			var d = pos.distance_to(gate.pos)
			if d < reach:
				door = gate
				reach = d
		var choices = []
		if door:
			choices.append("G   " + door.en)
		if traffic.has_person(pos):
			choices.append("F   Talk")
		if traffic.has_vehicle(pos):
			choices.append("E   Get in")
		prompt = "     ·     ".join(choices)
	var same_location: bool = hud.d.get("pos") == pos
	hud.visible = not cam.photo and not room and not dialogue and (not silent_hud or hud.mode != "")
	var data = {
		"bag": bag,
		"food": food,
		"energy": energy,
		"pos": pos,
		"angle": cam.yaw,
		"heading": angle,
		"speed": speed,
		"speed_limit": VEHICLES[kind][1] + (9.0 if engine and kind == "coupe" else 0.0),
		"vehicle": VEHICLES[kind][0],
		"elapsed": elapsed,
		"gates": city.gates,
		"district": hud.d.district if same_location else roads.district(pos),
		"street": hud.d.street if same_location else roads.nearest(pos).name,
		"money": money,
		"health": health,
		"heat": heat,
		"route": jobs.route,
		"target": jobs.target,
		"mission": jobs.mission,
		"objective": jobs.objective,
		"time_left": jobs.time_left,
		"chapter": jobs.chapter,
		"finished": jobs.finished,
		"visited": jobs.visited,
		"turn": jobs.turn,
		"turn_direction": jobs.turn_direction,
		"prompt": prompt,
		"toast": toast,
		"paint": paint,
		"owned": owned,
		"body": body,
		"engine": engine,
		"arcade": arcade,
		"radio": prefs.radio,
		"muted": prefs.muted,
		"sky": prefs.sky,
		"weather": prefs.weather,
		"quality": prefs.quality,
		"camera": CAMERAS[prefs.camera],
		"assist": prefs.assist
	}
	if save_path != "user://drive.cfg":
		data.phone_path = save_path + ".phone"
	if parcel:
		data.mission = "Parcel delivery"
		data.objective = "Deliver to " + parcel.place.name
	if ride:
		data.mission = "Passenger ride"
		data.objective = ride.name
		data.route = ride.route.slice(maxi(0, waypoint - 1))
		data.target = ride.pos
		data.prompt = "SPACE   Skip ride     ·     E   Get out"
	hud.refresh(data)
	if shop:
		shop.visible = not dialogue
		shop.refresh(money, health, toast)


func _notice(msg: String):
	toast = msg
	toast_time = 3.


func _win():
	health = 100.
	audio.chime()


func _pursuit(stars: int):
	heat = clampi(stars, 0, 5)
	cooldown = 18. if arcade else 33.


func _restore():
	var slot = "arcade" if arcade else "dhaka"
	var save = config.get_value(slot, "state", {})
	if not save:
		return
	bag = save.get("bag", {})
	food = save.get("food", 56.)
	energy = save.get("energy", 67.)
	parcels_done = save.get("parcels_done", 0)
	pos = save.pos
	angle = save.angle
	kind = save.kind
	money = save.money
	owned = save.owned
	paint = save.paint
	engine = save.engine
	body = save.body
	health = save.health
	elapsed = save.elapsed
	jobs.restore_state(save.jobs, pos)
	_pursuit(save.heat)


func _save():
	var slot = "arcade" if arcade else "dhaka"
	for name_key in prefs:
		config.set_value("settings", name_key, prefs[name_key])
	config.set_value("settings", "arcade", arcade)
	config.set_value(
		slot,
		"state",
		{
			"bag": bag,
			"food": food,
			"energy": energy,
			"pos": pos,
			"angle": angle,
			"kind": "foot" if ride else kind,
			"parcels_done": parcels_done,
			"money": money,
			"owned": owned,
			"paint": paint,
			"engine": engine,
			"body": body,
			"heat": heat,
			"health": health,
			"elapsed": elapsed,
			"jobs": jobs.save_state()
		}
	)
	if config.save(save_path) != OK:
		_notice("Unable to save game")
	save_time = 0.


func _jump(p: Vector2, travel = false):
	var road = roads.nearest(p)
	pos = road.pos
	jobs.relocate(pos, travel)
	var axis = (road.b - road.a).normalized()
	for target in jobs.route:
		if target.distance_to(pos) > 7.:
			if (target - pos).dot(axis) < 0:
				axis = -axis
			break
	angle = atan2(axis.x, -axis.y)
	pos += Vector2(axis.y, -axis.x) * minf(2.1, road.width * .22)
	_swap("coupe" if foot else kind)
	traffic.step(0., pos, angle, speed, heat, foot)
	_render(0.)
	_save()


func _interact():
	if foot:
		var car = traffic.take_vehicle(pos)
		if not car:
			_notice("Move closer to a vehicle")
			return
		pos = car.pos
		angle = car.angle
		_swap(car.kind)
	else:
		if absf(speed) > 4.:
			_notice("Slow down to get out")
			return
		traffic.park(kind, pos, angle)
		pos += Vector2(cos(angle), sin(angle)) * (VEHICLES[kind][2] + .68)
		_swap("foot")
		_constrain()
	_render(0.)
	_ui()


func _damage(amount: float, traffic_hit = false):
	if hit_timer > 0 or foot:
		return
	hit_timer = 1.25
	audio.collision()
	health -= ceilf(amount * (.65 if body and kind == "coupe" else 1.))
	if traffic_hit:
		_pursuit(heat + 1)
	if health <= 0:
		money = maxi(0, money - 500)
		health = 100.
		_pursuit(0)
		_jump(pos)
		_notice("Wrecked!   Repairs −৳500")


# Project the front and rear axle into the union of nearby road strips.
# Using the whole junction lets the car cross from one street into another.
func _constrain() -> float:
	var nearby = roads.nearby(pos, 18.)
	var axis = _face(angle)
	var extent = 2.8 if kind == "bus" else 1.12
	var severity = 0.
	for offset in [0.] if foot else [extent, -extent]:
		var sample = pos + axis * offset
		var best = INF
		var normal = Vector2.ZERO
		for edge in nearby:
			var d = sample - Geometry2D.get_closest_point_to_segment(sample, edge.a, edge.b)
			var excess = d.length() - edge.width * .5 - (2.62 if foot else -.68)
			if excess < best:
				best = excess
				normal = d.normalized()
		if best > 0. and best < INF:
			pos -= normal * best
			severity = maxf(severity, absf(normal.dot(axis)))
	return severity


func _drive(dt: float, turn: float, gas: float, handbrake: bool, sprint: bool):
	steer = move_toward(steer, turn, dt * (5.2 if turn else 8.5))
	throttle = gas
	braking = gas < 0. or handbrake
	if foot:
		var run_speed = 4.45 if minf(food, energy) < 15. else 6.5
		speed = move_toward(speed, gas * (run_speed if sprint or handbrake else 3.55), dt * 22.)
		angle += steer * dt * 2.72
	else:
		if prefs.assist and speed > 1. and is_zero_approx(turn):
			var r = roads.nearest(pos)
			var axis = r.b - r.a
			var err = wrapf(atan2(axis.x, -axis.y) - angle, -PI / 2, PI / 2)
			if absf(err) < .46:
				angle += err * minf(.15, dt * 4.6)
		var top = VEHICLES[kind][1] + (9. if engine and kind == "coupe" else 0.)
		var pace = absf(speed)
		var sliding := handbrake and pace > 6.0
		drift = move_toward(drift, smoothstep(5.0, 18.0, pace) if sliding else 0.0, dt * 5.0)
		if handbrake:
			speed = move_toward(speed, 0., dt * 14.)
		elif is_zero_approx(gas):
			speed = move_toward(speed, 0., dt * (1.85 + pace * .048))
		else:
			var rate = 20. if gas * speed < 0. else 4.15 + top * .184 - pace * .121
			speed = move_toward(speed, gas * top * (1. if gas > 0 else .32), dt * rate)
		var agility := 0.73 if kind == "bus" else (1.17 if kind in ["bike", "cng"] else 1.0)
		angle += dt * steer * clampf(speed * .22, -1., 1.) * (2.48 if sliding else 2.02 - pace * .021) * agility
	angle = wrapf(angle, -PI, PI)
	if foot or absf(speed) < 3.0:
		travel_heading = angle
	else:
		var grip := lerpf(21.0 - wetness * 9.0, 3.8 - wetness * 1.4, drift)
		travel_heading = lerp_angle(travel_heading, angle, 1.0 - exp(-grip * dt))
	pos += _face(travel_heading) * speed * dt
	var severity = _constrain()
	if severity > .02:
		var v = absf(speed)
		if severity * v > 6.:
			_damage(v * severity * .63)
		if severity > .7 and v > 4.:
			speed *= -.22
		elif v > 3.:
			speed *= maxf(0., 1. - severity * .78)


func _step(dt: float, turn: float, gas: float, handbrake: bool, sprint: bool):
	previous_pos = pos
	previous_angle = angle
	hit_timer -= dt
	if heat > 0:
		cooldown -= dt
		if cooldown <= 0:
			heat -= 1
			cooldown = 8.
	var last = pos
	_drive(dt, turn, gas, handbrake, sprint)
	var impact = traffic.step(dt, pos, angle, speed, heat, foot)
	if impact < 0:
		money = maxi(0, money - 500)
		jobs.restart()
		_jump(pos)
		_notice("Caught   ·   Fine −৳500")
	elif impact > 0.:
		pos = last
		speed *= -.29
		if impact > 4.:
			_damage(.53 * impact, true)
	if parcel:
		_deliver()
		if parcel and jobs.target != parcel.place.pos:
			jobs.gps(parcel.place)
	var stage = jobs.stage
	jobs.tick(dt, pos, foot, heat)
	if jobs.stage != stage:
		if jobs.stage > 0:
			audio.chime()
		_save()
	save_time += dt
	if save_time >= 6.:
		_save()


func _pressed(a: Key, b: Key) -> bool:
	return Input.is_physical_key_pressed(a) or Input.is_physical_key_pressed(b)


func _physics_process(dt):
	if stopping or cam.photo or hud.mode or room or dialogue:
		return
	var turn = float(_pressed(KEY_D, KEY_RIGHT)) - float(_pressed(KEY_A, KEY_LEFT))
	var gas = float(_pressed(KEY_W, KEY_UP)) - float(_pressed(KEY_S, KEY_DOWN))
	var handbrake = Input.is_physical_key_pressed(KEY_SPACE)
	if turn or gas or handbrake:
		running = true
	if running:
		_daily(dt)
	if ride:
		_ride_step(dt)
	elif running:
		_step(dt, turn, gas, handbrake, Input.is_key_pressed(KEY_SHIFT))
	else:
		traffic.step(dt, pos, angle, speed, heat, foot)


func _set_idle(enabled: bool):
	if _idle == enabled:
		return
	_idle = enabled
	OS.low_processor_usage_mode = enabled or _original_low_usage
	if enabled:
		# Without GPU presentation to pace the loop, wake for input at the
		# display rate. Keep at least 60 Hz on displays with no reported rate.
		var refresh := DisplayServer.screen_get_refresh_rate(get_window().current_screen)
		OS.low_processor_usage_mode_sleep_usec = floori(1e6 / maxf(60.0, refresh))
	else:
		OS.low_processor_usage_mode_sleep_usec = _original_sleep_usec


func _process(dt):
	if stopping:
		return
	var frozen: bool = cam.photo or not hud.mode.is_empty() or dialogue != null
	# Let Godot redraw on input, UI changes and camera movement while the
	# street is frozen. Interiors have a moving camera even during dialogue.
	_set_idle(frozen and not room and not cam.photo_moving and sky.reflections_ready())
	vehicle_fx.set_frozen(frozen)
	if _idle and city.view.render_target_update_mode == SubViewport.UPDATE_ALWAYS:
		city.view.render_target_update_mode = SubViewport.UPDATE_ONCE
	if cam.photo:
		if cam.photo_moving:
			cam.follow(pos, angle, kind, VEHICLES[kind][3], 0.0, 0.0, prefs.camera, roads, dt)
			_update_world()
		return
	if toast:
		toast_time -= dt
		if toast_time <= 0:
			toast = ""
	audio.update(dt, speed, throttle, drift, heat, foot, hud.mode not in ["", "phone"])
	if room:
		room.step(dt)
	elif not frozen:
		elapsed += dt
		_render(dt)
		_ui()
		return
	# Menu actions refresh their own controls. Only expiring notices and
	# keyboard purchases can change the displayed data between actions.
	if toast != hud.d.toast or money != hud.d.money:
		_ui()


func _enter():
	if not foot or door.is_empty():
		_notice("Walk to a shop entrance")
		return
	room = preload("res://scripts/interior.gd").new()
	add_child(room)
	room.position.y = 2500.
	room.setup(door.en, door.type)
	sky.hide()
	city.view.render_target_update_mode = SubViewport.UPDATE_DISABLED
	shop = preload("res://scripts/shop.gd").new()
	add_child(shop)
	shop.setup(door)
	shop.action.connect(_action)
	speed = 0.
	toast = ""
	audio.activity("entry")
	_ui()


func _leave():
	if room:
		shop.queue_free()
		room.queue_free()
		shop = null
		room = null
		sky.show()
		cam.make_current()
		_render(0.)
		_ui()


func _talk():
	var context = roads.district(pos)
	var serial = 4
	if room:
		context = door.type
		serial = 4 if room._style == "tea" else posmod(door.en.hash(), 11) + 1
	else:
		var npc = traffic.nearest_person(pos)
		if not foot or not npc:
			_notice("Walk up to someone to talk")
			return
		serial = npc.serial
	dialogue = preload("res://scripts/dialogue.gd").new()
	add_child(dialogue)
	dialogue.delivery_requested.connect(_accept)
	dialogue.start(audio, context, serial, _offer(serial))
	dialogue.closed.connect(
		func():
			hud.remember(dialogue)
			dialogue = null
			_ui()
	)
	_ui()


func _pay(price: int) -> bool:
	if money < price:
		_notice("Insufficient cash")
		return false
	money -= price
	return true


func _buy():
	if not shop:
		return
	var item = shop.item()
	if item.group == "repair" and health >= 100.:
		return
	if item.group == "sleep" and jobs.time_left > 0:
		_notice("Finish the timed trip first")
		return
	if not _pay(item.cost):
		return
	if item.group in ["sleep", "repair"]:
		if item.group == "sleep":
			_rest(8)
		else:
			health = 100.
		audio.activity(item.sound)
		_notice(item.name + "    −৳" + str(item.cost))
	else:
		if not bag.has(item.id):
			bag[item.id] = item
			item.count = 0
		bag[item.id].count += 1
		audio.activity("cup")
		_notice("Added to bag   ·   " + item.name + "   −৳" + str(item.cost))
	_save()


func _rest(hours: int):
	var nap = hours == 2
	var fixed_hour = {"Night": 1., "Sunset": 18., "Day": 13.}
	if prefs.sky in fixed_hour:
		elapsed += fposmod(fixed_hour[prefs.sky] - (18. + elapsed / 30.), 24.) * 30.
	prefs.sky = "Cycle"
	elapsed += hours * 30.
	food = maxf(0., food - hours * 1.8)
	energy = minf(100., energy + hours * (8 if nap else 13))
	health = minf(100., health + hours * (1 if nap else 3))
	speed = 0.


func _consume(id: String):
	if not bag.has(id):
		return
	var item = bag[id]
	if not NUTRITION.has(item.group):
		return
	food = minf(100., food + NUTRITION[item.group][0])
	energy = minf(100., energy + NUTRITION[item.group][1])
	health = minf(100., health + item.heal)
	item.count -= 1
	if item.count <= 0:
		bag.erase(id)
	audio.activity(item.sound)
	_notice(item.name + "   ·   " + str(roundi(food)) + "% full")
	_ui()
	hud._build()


func _daily(dt: float):
	var before = minf(food, energy)
	food = maxf(0., food - dt * .16)
	energy = maxf(0., energy - dt * (.21 if foot and absf(speed) > 4. else .108))
	if before > 15. and minf(food, energy) <= 15.:
		_notice("Low " + ("fullness" if food <= 15 else "energy") + "   ·   T → Bag")


func _action(command: String, value = null):
	if stopping or dialogue:
		return
	if command in ["mission", "restart", "travel", "taxi", "gps"]:
		parcel = {}
	if command in ["mission", "recover", "restart", "travel", "taxi", "gps", "ride", "recall"] and ride:
		_end_ride(false)
	match command:
		"ride":
			_start_ride(value)
		"resume":
			hud.toggle("")
		"pause", "phone", "map":
			hud.toggle("" if hud.mode == command else command)
		"travel":
			_jump(value.pos, true)
			_notice(value.name)
		"gps":
			jobs.gps(value)
			_notice("GPS   ·   " + value.name)
		"recover":
			_jump(pos)
			_notice("Back on the road")
		"restart":
			jobs.restart()
		"mission":
			jobs.start(value)
		"taxi":
			jobs.taxi(pos)
		"camera":
			prefs.camera = (prefs.camera + 1) % CAMERAS.size()
			_notice(CAMERAS[prefs.camera] + " camera")
		"quality", "sky", "weather":
			var options = SETTINGS[command]
			prefs[command] = options[(options.find(prefs[command]) + 1) % options.size()]
			if command == "weather":
				wetness = _weather_target()
		"assist":
			prefs.assist = not prefs.assist
		"mute":
			prefs.muted = not prefs.muted
			audio.set_muted(prefs.muted)
			_notice("Sound off" if prefs.muted else "Sound on")
		"radio":
			prefs.radio = not prefs.radio
			audio.set_radio(prefs.radio)
			_notice("Radio Dhaka" if prefs.radio else "Radio off")
		"paint":
			if not owned.has(value):
				if not _pay(3000):
					return
				owned.append(value)
			paint = value
			if kind == "coupe":
				Actors.paint(driver, Screens.COLORS[paint])
				if prefs.quality != "Performance":
					city.view.render_target_update_mode = SubViewport.UPDATE_ONCE
			_notice("Bengal GT   ·   " + Screens.FINISHES[paint])
		"engine":
			if not engine and _pay(6000):
				engine = true
				_notice("Engine upgraded")
		"body":
			if not body and _pay(4500):
				body = true
				_notice("Body reinforced")
		"repair":
			if health < 100. and _pay(400):
				health = 100.
				_notice("Repaired")
		"recall":
			_swap("coupe")
			_jump(pos)
			_notice("Bengal GT")
		"buy":
			_buy()
		"consume":
			_consume(value)
		"nap":
			if not foot and not ride and absf(speed) < .25 and not jobs.time_left:
				_rest(2)
				_notice("Rested for two hours")
				hud.toggle("")
		"leave":
			_leave()
		"talk":
			_talk()
		"switch":
			_save()
			config.set_value("settings", "arcade", not arcade)
			config.save(save_path)
			stopping = true
			audio.shutdown()
			get_tree().reload_current_scene.call_deferred()
			return
		"quit":
			_quit()
			return
	if command in ["recover", "restart", "recall", "mission", "travel", "gps", "taxi"]:
		running = true
		hud.toggle("")
	if command in ["sky", "weather", "quality", "camera", "nap"]:
		_render(0.)
	if command not in ["pause", "phone", "map", "talk", "leave"]:
		_save()
	_ui()


func _input(event):
	if stopping:
		return
	if (
		event is InputEventMouseMotion
		and (event.button_mask & MOUSE_BUTTON_MASK_LEFT)
		and not hud.mode
		and not room
		and not dialogue
	):
		cam.drag(event.relative)
	if cam.photo and event is InputEventMouseButton and event.pressed:
		if event.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
			cam.zoom(event.factor * (1.0 if event.button_index == MOUSE_BUTTON_WHEEL_UP else -1.0))
			get_viewport().set_input_as_handled()
		return
	if not event is InputEventKey or not event.pressed or event.echo:
		return
	var key = event.physical_keycode
	if not key:
		key = event.keycode
	if key == KEY_F11 or (event.meta_pressed and event.ctrl_pressed and key == KEY_F):
		var win = get_window()
		win.mode = Window.MODE_WINDOWED if win.mode == Window.MODE_FULLSCREEN else Window.MODE_FULLSCREEN
	elif cam.photo:
		match key:
			KEY_V, KEY_ESCAPE:
				_toggle_photo()
			KEY_F12:
				_capture_photo()
			_:
				return
	elif dialogue:
		if key in [KEY_1, KEY_2, KEY_3]:
			dialogue.answer(key - KEY_0)
		elif key == KEY_ESCAPE:
			dialogue.answer(0)
		else:
			return
	elif ride and not hud.mode and key in [KEY_E, KEY_SPACE, KEY_F, KEY_G, KEY_B]:
		_end_ride(key != KEY_E)
	elif room:
		match key:
			KEY_ESCAPE, KEY_G:
				_leave()
			KEY_F:
				_talk()
			KEY_B:
				_buy()
			_:
				return
	elif key == KEY_ESCAPE:
		_action("resume" if hud.mode else "pause")
	elif get_viewport().gui_get_focus_owner() is LineEdit:
		return
	elif key == KEY_P:
		_action("resume" if hud.mode else "pause")
	elif key == KEY_M:
		_action("map")
	elif key == KEY_T:
		_action("phone")
	elif key == KEY_V and not hud.mode:
		_toggle_photo()
	elif not hud.mode:
		match key:
			KEY_C:
				_action("camera")
			KEY_H:
				audio.horn()
			KEY_Q:
				_action("mute")
			KEY_R:
				_action("radio")
			KEY_E:
				running = true
				_interact()
			KEY_F:
				_talk()
			KEY_G:
				_enter()
			KEY_BACKSPACE:
				_action("recover")
			KEY_F2:
				silent_hud = not silent_hud
			KEY_F5:
				_notice("Game saved")
				_save()
			_:
				return
	else:
		return
	get_viewport().set_input_as_handled()


func _notification(what):
	if what == NOTIFICATION_WM_CLOSE_REQUEST and is_node_ready():
		_quit()
	elif (
		what == NOTIFICATION_WM_WINDOW_FOCUS_OUT
		and is_node_ready()
		and not stopping
		and not cam.photo
		and not hud.mode
		and not dialogue
		and not room
	):
		_action("pause")


func _quit():
	if stopping:
		return
	stopping = true
	_save()
	audio.shutdown()
	await get_tree().create_timer(.12, true).timeout
	get_tree().quit()


# Hired transport is steered along the route priced in the phone. Keep the
# underlying mission in place so the trip can be cancelled at any junction.


func _start_ride(request: Dictionary):
	if absf(speed) > 5. or money < request.price or request.route.size() < 2:
		return
	if not foot:
		traffic.park(kind, pos, angle)
	ride = request
	waypoint = 1
	angle = _ride_heading()
	_swap(request.ride_kind)
	money -= request.price
	_notice("On board   ·   " + request.name + "   −৳" + str(request.price))
	hud.toggle("")
	running = true
	_save()


func _ride_heading() -> float:
	var point = ride.route[waypoint]
	for i in range(waypoint, ride.route.size()):
		point = ride.route[i]
		if point.distance_to(pos) > 3.:
			break
	return atan2(point.x - pos.x, pos.y - point.y)


func _ride_step(dt: float):
	previous_pos = pos
	previous_angle = angle
	var next = _ride_heading()
	var turn = angle_difference(angle, next)
	steer = clampf(turn * 2., -1., 1.)
	angle = rotate_toward(angle, next, dt * 3.1)
	var cruise = clampf(ride.distance / (ride.minutes * 22.), 7., 16.)
	var goal = cruise * clampf(1. - absf(turn) * .4, .38, 1.)
	braking = speed > goal
	throttle = .42
	speed = move_toward(speed, goal, dt * (8. if braking else 4.8))
	var travel = speed * dt
	while travel > 0.:
		var point = ride.route[waypoint]
		var dist = pos.distance_to(point)
		pos = pos.move_toward(point, travel)
		travel -= dist
		if travel < 0.:
			break
		waypoint += 1
		if waypoint >= ride.route.size():
			_end_ride(true)
			return
	traffic.step(dt, pos, angle, speed, 0, false)


func _end_ride(arrive: bool):
	if not ride:
		return
	if arrive:
		pos = ride.pos
		audio.chime()
	var road = roads.nearest(pos)
	var side = (road.b - road.a).normalized().rotated(-PI / 2)
	pos = road.pos + side * (road.width * .5 + 1.)
	_notice("Arrived   ·   " + ride.name if arrive else "Ride cancelled")
	ride = {}
	_swap("foot")
	jobs.relocate(pos)
	traffic.step(0., pos, angle, speed, heat, foot)
	_render(0.)
	_save()


func _offer(serial: int) -> Dictionary:
	if parcel or room or jobs.time_left > 0:
		return {}
	var choices = []
	for p in roads.places:
		var d = p.pos.distance_to(pos)
		if d > (75. if arcade else 180.) and d < 2000.:
			choices.append(p)
	if not choices:
		return {}
	var place = choices[(serial + parcels_done) % choices.size()]
	return {"place": place, "pay": roundi(180. + place.pos.distance_to(pos) * .45)}


func _accept(person: String, place: Dictionary, pay: int):
	parcel = {"person": person, "place": place, "pay": pay}
	jobs.gps(place)
	_notice("Delivery accepted   ·   " + place.name)


func _deliver():
	if pos.distance_to(parcel.place.pos) > 13.5:
		return
	money += parcel.pay
	parcels_done += 1
	_notice("Parcel delivered   +৳" + str(parcel.pay))
	parcel = {}
	jobs.gps({})
	audio.chime()
	_save()
