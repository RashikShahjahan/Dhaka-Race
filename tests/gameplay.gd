extends SceneTree
## Exercise the actual game scene. A separate ConfigFile keeps normal saves intact.
var failed := false
var game
var test_path := "user://test-%d.cfg" % OS.get_process_id()


func _initialize():
	run.call_deferred()


func check(ok: bool, message: String):
	print("PASS " if ok else "FAIL ", message)
	if not ok:
		failed = true
		push_error(message)


func load_game():
	game = load("res://main.tscn").instantiate()
	game.save_path = test_path
	root.add_child(game)
	game.set_physics_process(false)


func key(code: Key):
	var event = InputEventKey.new()
	event.physical_keycode = code
	event.pressed = true
	game._input(event)


func unload():
	await process_frame
	await create_timer(.1).timeout
	game.stopping = true
	game.audio.shutdown()
	await create_timer(.15).timeout
	game.queue_free()
	await process_frame
	await process_frame


func run():
	load_game()
	var start = game.pos
	check(
		game.jobs.mission == "Riverfront Run" and game.city.props.size() > 100,
		"Riverfront, street population and mission loaded"
	)
	for step in 75:
		game._step(1. / 60, 0., 1., false, false)
	check(game.pos.distance_to(start) > 6. and game.speed > 7., "Accelerate on Ahsanullah Road")
	var old_angle = game.angle
	for step in 10:
		game._step(1. / 60, 1., 0., true, false)
	check(game.angle != old_angle and game.drift, "Steer with handbrake")
	for step in 80:
		game._step(1. / 60, 0., 0., true, false)
	check(absf(game.speed) < .01, "Brake to a stop")
	key(KEY_E)
	check(game.foot and game.traffic.has_vehicle(game.pos), "Park and leave the car")
	key(KEY_E)
	check(not game.foot, "Enter nearby vehicle")
	key(KEY_E)
	game.pos = game.traffic.people[0].pos
	key(KEY_F)
	check(game.dialogue != null, "Talk on the street")
	key(KEY_1)
	key(KEY_2)
	key(KEY_1)
	check(game.dialogue == null and game.parcel.has("pay"), "Accept a parcel from a pedestrian")
	var offer = game.parcel
	var starting_cash = game.money
	game.pos = offer.place.pos
	game._deliver()
	check(game.money == starting_cash + offer.pay and not game.parcel, "Payment on parcel delivery")
	var gate = game.city.gates.filter(func(spot): return spot.type == "tea")[0]
	game.pos = gate.pos
	game._ui()
	key(KEY_G)
	check(game.room != null and game.shop != null, "Enter a shop")
	var money = game.money
	var item_id = game.shop.item().id
	var cost = game.shop.item().cost
	key(KEY_B)
	check(game.money == money - cost, "Buy an item at the listed price")
	key(KEY_F)
	key(KEY_2)
	key(KEY_3)
	key(KEY_G)
	check(game.cam.current and game.room == null, "Return to the street")
	key(KEY_M)
	check(game.hud.mode == "map", "Map hotkey")
	key(KEY_ESCAPE)
	key(KEY_T)
	check(game.hud.mode == "phone", "Phone hotkey")
	var phone = game.hud.handset
	phone._open("bag")
	check(game.bag.has(item_id), "Purchase stored in bag")
	var fullness = game.food
	game._action("consume", item_id)
	check(game.food > fullness and not game.bag.has(item_id), "Consume food from the bag")
	phone._open("ride")
	game.hud._select(game.roads.places[15])
	phone.prepare_ride()
	var ride = phone._quote("cng")
	starting_cash = game.money
	game._action("ride", ride)
	check(
		game.money == starting_cash - ride.price and game.kind == "cng",
		"Book an auto-rickshaw at the quoted fare"
	)
	start = game.pos
	for i in 30:
		game._ride_step(1. / 60.)
	check(game.pos.distance_to(start) > .3, "Passenger ride follows route")
	key(KEY_SPACE)
	check(game.foot and game.pos.distance_to(ride.pos) < 18., "Skip ride and alight at destination")
	check(phone.chats.size() > 0 and phone.history.size() > 0, "Chats and wallet updated")
	key(KEY_P)
	check(game.hud.mode == "pause", "Pause hotkey")
	game._action("quality")
	game._action("weather")
	game._action("camera")
	game.money = 16000
	game._action("engine")
	game._action("paint", 1)
	game._action("body")
	check(game.money == 2500 and game.engine and game.body and game.paint == 1, "Bengal GT upgrades")
	game._action("recall")
	var goal = game.jobs.target
	game._jump(goal)
	game._step(.016, 0., 0., false, false)
	check(game.jobs.stage == 1, "First checkpoint reached")
	var destination = game.roads.places[15]
	game._action("gps", destination)
	check(game.jobs.target == destination.pos, "Place search and GPS")
	game._action("travel", destination)
	check(game.pos.distance_to(game.roads.nearest(destination.pos).pos) < 4., "Fast travel")
	game._action("taxi")
	check(game.jobs.mission == "Taxi shift", "Taxi shift")
	game._action("mission", 2)
	game._save()
	var last = game.pos
	await unload()
	load_game()
	check(
		game.pos == last and game.jobs.chapter == 2 and game.paint == 1 and game.engine, "Saved game restored"
	)
	var settings = game.config
	settings.set_value("settings", "arcade", true)
	settings.save(test_path)
	await unload()
	load_game()
	check(
		game.arcade and game.roads.missions.size() == 4 and game.city.props.size() > 20,
		"Arcade map with separate save"
	)
	for step in 180:
		game._step(1. / 60, 0., 1., false, false)
	check(game.pos.y < 350, "Arcade movement")
	await unload()
	DirAccess.remove_absolute(ProjectSettings.globalize_path(test_path))
	DirAccess.remove_absolute(ProjectSettings.globalize_path(test_path + ".phone"))
	quit(1 if failed else 0)
