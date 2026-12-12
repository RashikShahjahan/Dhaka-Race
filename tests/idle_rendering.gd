extends "res://tests/gameplay.gd"
## This check needs a real renderer. Keep the game window visible and idle.

var draws := 0


func frames(count: int):
	for i in count:
		await process_frame


func check_idle(label: String):
	# Allow incremental reflections and the menu layout to settle. Count
	# actual presentations separately from the loop that still handles input.
	await frames(16)
	var before := draws
	await frames(24)
	check(OS.low_processor_usage_mode and draws == before, label + " stops redrawing")


func run():
	if DisplayServer.get_name() == "headless":
		push_error("Run without --headless to measure rendered frames")
		quit(1)
		return
	RenderingServer.frame_post_draw.connect(func(): draws += 1)
	load_game()
	game.set_process_input(false)
	await frames(12)
	game._action("resume")
	game._action("weather")
	game.speed = 18.0
	await frames(20)
	check(draws > 0 and game.vehicle_fx._trails[0].emitting, "Driving with visible spray")
	game._notification(Node.NOTIFICATION_WM_WINDOW_FOCUS_OUT)
	await check_idle("Pause with spray")
	var before := draws
	game._action("sky") # Cycle to Sunset
	game._action("sky") # Sunset to Night
	await check_idle("Sky preview")
	check(draws > before and game.sky.reflections_ready(), "Settings refresh the lighting before idling")
	game._action("resume")
	key(KEY_V)
	await check_idle("Photo Mode")
	before = draws
	game.cam.drag(Vector2(90, 30))
	await frames(8)
	check(draws > before, "Orbit wakes the renderer")
	await frames(75)
	await check_idle("Settled camera")
	key(KEY_V)
	key(KEY_T)
	await check_idle("Phone")
	key(KEY_M)
	await check_idle("Map")
	before = draws
	key(KEY_ESCAPE)
	await frames(8)
	check(
		draws > before and game.city.view.render_target_update_mode == SubViewport.UPDATE_ALWAYS,
		"Driving resumes with live reflections"
	)
	await unload()
	DirAccess.remove_absolute(ProjectSettings.globalize_path(test_path))
	quit(1 if failed else 0)
