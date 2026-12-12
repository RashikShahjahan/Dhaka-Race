extends RefCounted
## Shared chapter, discovery, navigation and fare logic for both city maps.
## Only the caller applies rewards, vehicle repairs and pursuit state.

signal reward(amount: int)
signal notice(text: String)
signal pursuit(stars: int)
signal completed

var chapter := 0
var finished: Array = []
var visited := 0
var route := PackedVector2Array()
var target := Vector2.ZERO
var mission := ""
var objective := ""
var time_left := 0.0
var turn := ""
var turn_target := Vector2.ZERO
var turn_direction := 0
var stage := 0
var _roads
var _arcade := false
var _seen := {}
var _fare := {}
var _custom := {}
var _pos := Vector2.ZERO
var _last_plan := Vector2.ZERO
var _plan_age := 0.0
var _scan_age := 0.0
var _walking := false
var _heat := 0


func setup(roads, pos: Vector2) -> void:
	_roads = roads
	_arcade = roads.missions.size() == 4
	_pos = pos
	_finished_reset()
	_plan()


func _finished_reset() -> void:
	chapter = 0
	stage = 0
	time_left = 0.0
	_walking = false
	_heat = 0
	_custom = {}
	_fare = {}
	finished = []
	_seen = {}
	visited = 0
	_scan_age = 0.8


func _job() -> Dictionary:
	return _roads.missions[chapter] if _fare.is_empty() else _fare


func _goal() -> Dictionary:
	return _job().points[stage] if _custom.is_empty() else _custom


func _plan() -> void:
	var goal := _goal()
	target = goal.pos
	mission = _job().name
	objective = goal.get("text", goal.name)
	if _walking and not _fare.is_empty() and _custom.is_empty():
		objective = "Enter a vehicle to continue"
	route = _roads.route(_pos, target)
	_last_plan = _pos
	_plan_age = 0.0
	_update_turn()


func _update_turn() -> void:
	turn_target = target
	turn_direction = 0
	# A short link from the car to the road centre or out to the
	# final kerbside pickup should not be reported as a junction.
	for i in range(1, route.size() - 1):
		var incoming := route[i] - _pos
		var outgoing := route[i + 1] - route[i]
		if incoming.length_squared() < 81.0 or outgoing.length_squared() < 4.0:
			continue
		if route[i].distance_squared_to(target) < 81.0:
			continue
		var bend := incoming.normalized().cross(outgoing.normalized())
		if absf(bend) > .55:
			turn_target = route[i]
			turn_direction = signi(roundi(bend))
			break
	var distance := turn_target.distance_to(_pos)
	var meters := "%.1f km" % (distance / 1000.0) if distance > 999 else "%d m" % roundi(distance)
	turn = ("Turn in " if turn_direction != 0 else "") + meters


func _visit() -> void:
	_scan_age = 0.0
	_seen[_roads.district(_pos)] = true
	for place in _roads.places:
		if _seen.has(place.name) or _pos.distance_squared_to(place.pos) >= 72.0 * 72.0:
			continue
		_seen[place.name] = true
		if place.kind == "landmark" and not _arcade:
			visited = _seen.size()
			reward.emit(500)
			notice.emit(place.name + "  +৳500")
	visited = _seen.size()


func _clear_pursuit() -> void:
	_heat = 0
	pursuit.emit(0)


func _reset_stage() -> void:
	stage = 0
	time_left = 0.0
	_custom = {}
	_clear_pursuit()
	_plan()


func start(index: int) -> void:
	if index < 0 or index >= _roads.missions.size():
		return
	chapter = index
	_fare = {}
	_reset_stage()
	notice.emit(mission)


func restart() -> void:
	_reset_stage()
	notice.emit("Mission restarted" if _arcade else mission)


func gps(place: Dictionary) -> void:
	_custom = {}
	if not place.is_empty():
		var label: String = place.get("name", "Destination")
		_custom = {"pos": place.pos, "name": label, "text": label}
	_plan()


func relocate(pos: Vector2, fast_travel: bool = false) -> void:
	_pos = pos
	if fast_travel:
		_custom = {}
		if time_left > 0.0 or not _fare.is_empty():
			_fare = {}
			stage = 0
			time_left = 0.0
			_clear_pursuit()
	_visit()
	_plan()


func taxi(pos: Vector2) -> void:
	_pos = pos
	var candidates := []
	for place in _roads.places:
		var d := _pos.distance_to(place.pos)
		if d > (90.0 if _arcade else 430.0) and d < 4700.0:
			candidates.append(place)
	if candidates.is_empty():
		for place in _roads.places:
			if place.kind == "landmark":
				candidates.append(place)
	if candidates.is_empty():
		notice.emit("No fares available nearby")
		return
	var pickup: Dictionary = candidates[0]
	for place in candidates:
		if _pos.distance_squared_to(place.pos) < _pos.distance_squared_to(pickup.pos):
			pickup = place
	var dropoff: Dictionary = candidates.pick_random()
	# Two nearby names can share a road entrance. Always choose two
	# separate stops even on the compact grid.
	var min_trip := 95.0 if _arcade else 650.0
	if pickup.pos.distance_to(dropoff.pos) < 27.0:
		for place in _roads.places:
			if pickup.pos.distance_to(place.pos) > min_trip:
				dropoff = place
				break
	var start_point := pickup.duplicate()
	var end_point := dropoff.duplicate()
	start_point.text = "Pick up at " + pickup.name
	end_point.text = "Drop off at " + dropoff.name
	_fare = {
		"name": "Taxi shift",
		"limit": 0,
		"chase": false,
		"pay": roundi(450.0 + pickup.pos.distance_to(dropoff.pos) * .55),
		"points": [start_point, end_point]
	}
	_reset_stage()
	notice.emit(mission)


func _money(amount: int) -> String:
	var digits := str(amount)
	var out := ""
	while digits.length() > 3:
		out = "," + digits.right(3) + out
		digits = digits.left(digits.length() - 3)
	return "৳" + digits + out


func _complete(job: Dictionary) -> void:
	var label: String = job.name
	if _fare.is_empty():
		var first_win := not finished.has(chapter)
		if first_win:
			finished.append(chapter)
			if finished.size() == _roads.missions.size():
				label = "All city missions"
		chapter = (chapter + 1) % _roads.missions.size()
	else:
		_fare = {}
	_reset_stage()
	completed.emit()
	reward.emit(job.pay)
	notice.emit(label + " complete  +" + _money(job.pay))


func tick(dt: float, pos: Vector2, foot: bool, heat: int) -> void:
	var changed_vehicle := foot != _walking
	_walking = foot
	_heat = heat
	_pos = pos
	_scan_age += dt
	_plan_age += dt
	if _scan_age >= .8:
		_visit()
	if time_left > 0.0:
		time_left -= dt
		if time_left <= 0.0:
			_reset_stage()
			notice.emit("Time up!  Return to the start")
			return
	# The first stop starts the timed leg. Reaching a navigation pin
	# only clears the pin and resumes the underlying mission.
	var radius := 10.5 if _arcade else 13.5
	if _pos.distance_squared_to(target) <= radius * radius:
		if not _custom.is_empty():
			gps({})
			notice.emit("Destination reached")
			return
		if _fare.is_empty() or not foot:
			var job := _job()
			if stage == 0:
				time_left = float(job.limit)
				if job.chase:
					_heat = 3
					pursuit.emit(3)
			stage += 1
			if stage >= job.points.size():
				_complete(job)
			else:
				_plan()
				notice.emit(objective)
			return
	if (
		changed_vehicle
		or (_arcade and _plan_age >= .32)
		or (_plan_age >= .52 and _last_plan.distance_squared_to(_pos) > 16.0)
	):
		_plan()
	else:
		_update_turn()


func save_state() -> Dictionary:
	# Custom pins and temporary fares are deliberately session-only,
	# matching the original offline saves. Values are JSON-safe.
	return {
		"chapter": chapter,
		"finished": finished.duplicate(),
		"visited": _seen.keys(),
		"stage": stage if _fare.is_empty() else 0,
		"time_left": time_left if _fare.is_empty() else 0.0,
		"heat": _heat if _fare.is_empty() else 0
	}


func restore_state(state: Dictionary, pos: Vector2) -> void:
	_finished_reset()
	_pos = pos
	chapter = posmod(int(state.get("chapter", state.get("job", 0))), _roads.missions.size())
	var job := _job()
	for index in state.get("finished", []):
		var value := int(index)
		if value >= 0 and value < _roads.missions.size() and not finished.has(value):
			finished.append(value)
	var known: Variant = state.get("visited", [])
	if known is Array:
		for place in _roads.places:
			if known.has(place.name):
				_seen[place.name] = true
	visited = _seen.size()
	stage = clampi(int(state.get("stage", 0)), 0, job.points.size() - 1)
	if stage > 0 and job.limit > 0:
		time_left = clampf(float(state.get("time_left", state.get("remaining", 0.0))), 0.0, float(job.limit))
		if time_left <= 0.0:
			stage = 0
		elif job.chase:
			_heat = clampi(int(state.get("heat", 3)), 0, 5)
			pursuit.emit(_heat)
	_plan()
