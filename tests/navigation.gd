extends SceneTree
## Run from the game root with godot --headless --script tests/navigation.gd
## Exercises both native datasets and mission logic without creating the city.

const Full = preload("res://scripts/roads.gd")
const Arcade = preload("res://scripts/arcade.gd")
const Missions = preload("res://scripts/missions.gd")

var failures := 0
var stars := 0
var cash := 0
var completions := 0


func _check(ok: bool, label: String) -> void:
	if not ok:
		failures += 1
		push_error(label)


func _initialize() -> void:
	seed(943)
	_run_map(Full.new(), Vector2(1016, 10446), false)
	_run_map(Arcade.new(), Vector2(-2, 372), true)
	print("Navigation checks finished with %d failures." % failures)
	quit(1 if failures else 0)


func _check_path(network, path: PackedVector2Array, start: Vector2, goal: Vector2, label: String) -> void:
	_check(path.size() >= 2 and path[0] == start and path[-1] == goal, label + " endpoints")
	# Crossing a river or block in a straight line between distant
	# checkpoints must fail, even if the two endpoints are valid.
	for i in range(1, path.size()):
		var midpoint := path[i - 1].lerp(path[i], 0.5)
		var road: Dictionary = network.nearest(midpoint)
		if midpoint.distance_to(road.pos) > 0.5 * road.width:
			_check(false, "%s leaves the roadway at %s" % [label, midpoint])
			break


func _run_map(network, spawn: Vector2, arcade: bool) -> void:
	var label := "Arcade" if arcade else "Full Dhaka"
	var gps := Missions.new()
	gps.reward.connect(func(n): cash += n)
	gps.pursuit.connect(func(n): stars = n)
	gps.completed.connect(func(): completions += 1)
	gps.setup(network, spawn)
	_check(network.missions.size() == (4 if arcade else 12), label + " chapter count")
	_check(network.district(spawn) == "Sadarghat", label + " spawn")
	_check(gps.turn == ("123 m" if arcade else "Turn in 404 m"), label + " first prompt")
	var pos := spawn
	var stops := 0
	for i in network.missions.size():
		var job: Dictionary = network.missions[i]
		var before := cash
		var count := completions
		_check(gps.chapter == i and gps.mission == job.name, job.name)
		for j in job.points.size():
			var stop: Dictionary = job.points[j]
			_check(gps.target == stop.pos and gps.objective == stop.text, stop.text)
			_check_path(network, gps.route, pos, stop.pos, stop.text)
			pos = stop.pos
			gps.tick(0.02, pos, false, stars)
			stops += 1
			if j == 0:
				_check(gps.time_left == job.limit, job.name + " timer")
				_check(stars == (3 if job.chase else 0), job.name + " pursuit")
		_check(completions == count + 1 and cash >= before + job.pay, job.name + " reward")
		_check(gps.finished.has(i) and gps.stage == 0 and stars == 0, job.name + " completion")
	_check(stops == (18 if arcade else 42) and gps.chapter == 0, label + " chapter loop")

	gps.start(2 if arcade else 3)
	gps.tick(1.0, gps.target, false, stars)
	var target := gps.target
	var journal: Dictionary = JSON.parse_string(JSON.stringify(gps.save_state()))
	gps.restart()
	gps.restore_state(journal, spawn)
	_check(gps.finished.size() == network.missions.size(), label + " persistent wins")
	_check(gps.stage == 1 and gps.target == target and stars == 3, label + " restored chase")
	gps.tick(gps.time_left + 0.1, spawn, false, stars)
	_check(gps.time_left == 0 and stars == 0 and gps.stage == 0, label + " timeout")

	target = gps.target
	gps.gps(network.places[2])
	gps.tick(0.02, gps.target, false, stars)
	_check(gps.target == target and gps.stage == 0, label + " GPS resumption")
	var balance := cash
	gps.taxi(spawn)
	gps.tick(0.02, gps.target, true, stars)
	_check(gps.mission == "Taxi shift" and gps.stage == 0, label + " taxi on foot")
	gps.tick(0.02, gps.target, false, stars)
	_check(gps.stage == 1, label + " pickup")
	gps.tick(0.02, gps.target, false, stars)
	_check(cash >= balance + 450 and gps.mission != "Taxi shift", label + " fare")
	print("%s tested %d missions and %d checkpoints." % [label, network.missions.size(), stops])
