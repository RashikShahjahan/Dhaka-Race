extends SceneTree
## Reproduce traffic interactions on the actual Arcade graph without a player save.
const Traffic = preload("res://scripts/traffic.gd")
const Roads = preload("res://scripts/arcade.gd")
const Actors = preload("res://scripts/actors.gd")
const OBSERVER := Vector2(103, 140)
var failed := false


func _initialize() -> void:
	run.call_deferred()


func check(ok: bool, message: String) -> void:
	print("PASS " if ok else "FAIL ", message)
	failed = failed or not ok


func new_traffic() -> Node3D:
	var traffic := Traffic.new()
	root.add_child(traffic)
	traffic.setup(Roads.new(), Actors)
	traffic._refill = 100.0
	traffic._first = false
	traffic._started = true
	return traffic


func tick(traffic: Node3D) -> void:
	traffic.step(1.0 / 60.0, OBSERVER, 0.0, 0.0, 0, false)


func run() -> void:
	var traffic = new_traffic()
	var west: Dictionary = traffic._roads.nearest(Vector2(36, 100))
	traffic._spawn("sedan", west, Vector2(0, 100), Vector2(100, 100), 36.0, false, true)
	var follower: Dictionary = traffic.cars[0]
	var obstruction := Vector2(61, follower.pos.y)
	traffic.park("sedan", obstruction, follower.angle)
	for frame in 360:
		tick(traffic)
	check(follower.speed < 0.15 and follower.pos.distance_to(obstruction) > 4.2,
		"Follower stops with clearance behind a parked vehicle")
	check(follower.model.get_meta(&"brake_lenses").visible, "Queued vehicle shows brake lamps")
	traffic.take_vehicle(obstruction)
	var stopped: Vector2 = follower.pos
	for frame in 100:
		tick(traffic)
	check(follower.pos.distance_to(stopped) > 2.0, "Traffic moves once the lane clears")
	traffic.queue_free()

	traffic = new_traffic()
	west = traffic._roads.nearest(Vector2(79, 100))
	var north: Dictionary = traffic._roads.nearest(Vector2(100, 79))
	var joint := Vector2(100, 100)
	traffic._spawn("sedan", west, Vector2(0, 100), joint, 79.0, false, true)
	traffic._spawn("taxi", north, Vector2(100, 0), joint, 79.0, false, true)
	var from_west: Dictionary = traffic.cars[0]
	var from_north: Dictionary = traffic.cars[1]
	var west_used := false
	var north_used := false
	var overlap := false
	var stopped_for_crossing := false
	for frame in 600:
		tick(traffic)
		var west_crossing: bool = from_west.junction == joint and from_west.crossing
		var north_crossing: bool = from_north.junction == joint and from_north.crossing
		west_used = west_used or west_crossing
		north_used = north_used or north_crossing
		overlap = overlap or (west_crossing and north_crossing)
		stopped_for_crossing = stopped_for_crossing or (west_crossing and from_north.speed < 0.4)
		stopped_for_crossing = stopped_for_crossing or (north_crossing and from_west.speed < 0.4)
	check(stopped_for_crossing and not overlap, "Competing approaches yield at the stop line")
	check(west_used and north_used, "Both approaches eventually clear the junction")
	traffic.queue_free()

	traffic = new_traffic()
	traffic._spawn("sedan", west, Vector2(0, 100), joint, 79.0, false, true)
	tick(traffic)
	var queued: Dictionary = traffic.cars[0]
	var blocked_exit: Vector2 = queued.exit + queued.dir * 1.75
	var entered := false
	for frame in 240:
		traffic.step(1.0 / 60.0, blocked_exit, 0.0, 0.0, 0, false)
		entered = entered or queued.crossing
	check(not entered and queued.speed < 0.4, "Drivers leave the junction open when their exit is blocked")
	for frame in 240:
		tick(traffic)
		entered = entered or queued.crossing
	check(entered, "Queued traffic uses the junction when the exit opens")
	traffic.queue_free()
	await process_frame
	quit(1 if failed else 0)
