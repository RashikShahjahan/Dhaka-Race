extends Node3D
## Dhaka Drive's street population. All motion is in the map's X/Z coordinates.
## Roads are directed at runtime, keeping the left lane in either direction.

const FIRST := ["cng", "rickshaw", "bus", "taxi", "sedan", "bike", "cng", "sedan", "rickshaw", "bike", "bus"]
const SPACING := [16.0, 25.0, 47.0, 84.0, 98.0, 57.0, 70.0, 42.0, 77.0, 116.0, 126.0]
const FLEET := ["cng", "rickshaw", "sedan", "taxi", "bike", "sedan", "bus"]
const CRUISE := {
	"cng": 7.6, "rickshaw": 3.55, "sedan": 10.0, "taxi": 10.0, "bus": 8.3, "bike": 9.5, "person": 1.25
}
const LENGTHS := {"bus": 4.0, "bike": 1.02, "cng": 1.4, "rickshaw": 1.52, "coupe": 2.33}
const WIDTHS := {"bus": 1.25, "bike": 0.42, "cng": 0.74, "rickshaw": 0.72, "coupe": 1.04}
const PARK_LIMIT := 10
const PERSON_LIMIT := 22
const CAR_LIMIT := 16
const BRAKE_DECEL := 7.5
const COMFORT_DECEL := 3.3
const TRAFFIC_LOOKAHEAD := 31.0
const PEDESTRIAN_LOOKAHEAD := 15.0
var cars: Array = []
var people: Array = []
var patrols: Array = []
var _moving_cars: Array[Dictionary] = []
var _people_positions := PackedVector2Array()
var _junctions: Dictionary = {}
var _roads
var _actors
var _rng := RandomNumberGenerator.new()
var _time := 0.0
var _wait := 0.0
var _refill := 0.0
var _anchor := Vector2.INF
var _started := false
var _first := true
var _player := Vector2.ZERO
var _player_velocity := Vector2.ZERO
var _foot := false
var _serial := 0
var _capture := 0.0
var _caught := false


func setup(roads, actors) -> void:
	for list in [cars, people, patrols]:
		for t in list:
			t.model.queue_free()
		list.clear()
	_time = 0.0
	_wait = 0.0
	_refill = 0.0
	_junctions.clear()
	_moving_cars.clear()
	_capture = 0.0
	_caught = false
	_serial = 0
	_started = false
	_first = true
	_roads = roads
	_actors = actors
	_rng.seed = 2625


func _forward(a: float) -> Vector2:
	return Vector2(sin(a), -cos(a))


func _heading(v: Vector2) -> float:
	return atan2(v.x, -v.y)


func _left(d: Vector2) -> Vector2:
	return Vector2(d.y, -d.x)


func _place(t: Dictionary) -> void:
	t.model.position = Vector3(t.pos.x, -0.045 if t.kind == "person" else 0.0, t.pos.y)
	t.model.rotation.y = -t.angle


func _make(kind: String, p: Vector2, a: float, parked: bool = false) -> Dictionary:
	var model: Node3D = _actors.person(_serial % 11) if kind == "person" else _actors.vehicle(kind)
	add_child(model)
	_serial += 1
	var t := {
		"kind": kind,
		"pos": p,
		"angle": a,
		"model": model,
		"parked": parked,
		"mine": false,
		"speed": 0.0,
		"cruise": float(CRUISE.get(kind, 10.0)) * _rng.randf_range(0.83, 1.17),
		"length": LENGTHS.get(kind, 2.1),
		"width": WIDTHS.get(kind, 0.96),
		"serial": _serial,
		"path": [],
		"junction": Vector2.INF,
		"crossing": false,
		"arrival": INF,
		"timer": 0.0,
		"jam": 0.0
	}
	if kind == "person":
		t.pause_at = _time + _rng.randf_range(4.0, 18.0)
		t.pause_left = 0.0
		people.append(t)
	elif kind == "police" and not parked:
		patrols.append(t)
	else:
		cars.append(t)
	_place(t)
	return t


func _discard(list: Array, i: int) -> void:
	list[i].model.queue_free()
	list.remove_at(i)


func _nearest(list: Array, p: Vector2, radius: float) -> int:
	var best := -1
	var limit := radius
	for i in list.size():
		var t: Dictionary = list[i]
		var delta: Vector2 = p - t.pos
		var dist := delta.length()
		if t.kind != "person":
			if dist > limit + t.length:
				continue
			var axis := _forward(t.angle)
			dist = (delta - axis * clampf(axis.dot(delta), -t.length + 0.8, t.length - 0.8)).length()
		if dist < limit:
			best = i
			limit = dist
	return best


func has_person(pos: Vector2) -> bool:
	return _nearest(people, pos, 3.7) >= 0


func nearest_person(pos: Vector2) -> Dictionary:
	var idx := _nearest(people, pos, 3.7)
	return people[idx] if idx >= 0 else {}


func has_vehicle(pos: Vector2) -> bool:
	return _nearest(cars, pos, 3.6) >= 0


func take_vehicle(pos: Vector2) -> Dictionary:
	var idx := _nearest(cars, pos, 3.6)
	if idx < 0:
		return {}
	var t: Dictionary = cars[idx]
	var result := {"kind": t.kind, "pos": t.pos, "angle": t.angle}
	_discard(cars, idx)
	_wait = 0.75
	return result


func park(kind: String, pos: Vector2, angle: float) -> void:
	var t := _make(kind, pos, angle, true)
	t.mine = true
	_wait = 0.8
	var n := 0
	for i in range(cars.size() - 1, -1, -1):
		if cars[i].mine:
			n += 1
			if n > PARK_LIMIT:
				_discard(cars, i)


func _offset(kind: String, r: Dictionary, parked: bool) -> float:
	var width: float = r.width
	if kind == "person":
		return width * 0.5 + _rng.randf_range(0.67, 1.12)
	var curb: float = width * 0.5 - float(WIDTHS.get(kind, 0.96)) - 0.22
	if parked:
		return curb
	if r.rank >= 3 and width >= 13.5:
		return minf(curb, width * (0.30 if kind in ["cng", "rickshaw"] else 0.145))
	return minf(curb, clampf(width * 0.2, 1.55, 2.6))


func _spawn(
	kind: String, r: Dictionary, from: Vector2, to: Vector2, s: float, parked: bool, initial: bool
) -> bool:
	if kind == "bus" and r.rank < 2:
		return false
	if parked and (r.width < 12.0 or r.bridge or s < 8.5 or from.distance_to(to) - s < 8.5):
		return false
	var dir := from.direction_to(to)
	var offset := _offset(kind, r, parked)
	var p := from + dir * s + _left(dir) * offset
	var dist := _player.distance_to(p)
	var walk := kind == "person"
	if not initial and (dist < (35.0 if walk else 66.0) or dist > (79.0 if walk else 145.0)):
		return false
	if walk and _nearest(people, p, 1.25) >= 0:
		return false
	for other in cars:
		var min_gap: float = other.length + (0.7 if walk else float(LENGTHS.get(kind, 2.1)) + 1.35)
		if other.pos.distance_squared_to(p) < min_gap * min_gap:
			return false
	var t := _make(kind, p, _heading(dir), parked)
	t.road = r
	t.dir = dir
	t.end = to
	t.offset = offset
	if walk:
		t.sidewalk = offset - float(r.width) * 0.5
	t.speed = 0.0 if parked else t.cruise
	return true


func _opening(angle: float) -> void:
	var road: Dictionary = _roads.nearest(_player)
	var from: Vector2 = road.a
	var to: Vector2 = road.b
	if _forward(angle).dot(to - from) < 0.0:
		from = road.b
		to = road.a
	var length := from.distance_to(to)
	var mark := (_player - from).dot(from.direction_to(to))
	# Original starting street composition at Sadarghat.
	for i in FIRST.size():
		var s: float = mark + SPACING[i]
		if s > length - 2.0:
			continue
		if i % 2 == 0:
			_spawn(FIRST[i], road, to, from, length - s, false, true)
		else:
			_spawn(FIRST[i], road, from, to, s, false, true)
	for i in 18:
		var s := mark + 6.0 + i * 3.75
		if s > length - 1.0:
			break
		var count := people.size()
		if i % 2 == 0:
			_spawn("person", road, to, from, length - s, false, true)
		else:
			_spawn("person", road, from, to, s, false, true)
		# Pairs on either side of the opening waterfront promenade.
		if i < 2 and count < people.size():
			var adult: Dictionary = people[-1]
			var child := _make("person", adult.pos + _left(adult.dir) * 0.75, adult.angle)
			child.model.scale = Vector3.ONE * 0.69
			child.companion = adult
	if mark > 19.0:
		_spawn("taxi", road, from, to, mark - 15.0, true, true)
	if mark > 34.0:
		_spawn("cng", road, to, from, length - mark + 29.0, true, true)


func _replenish() -> void:
	var active := 0
	var parked := 0
	for t in cars:
		if t.parked:
			if t.model.visible:
				parked += 1
		else:
			active += 1
	if active >= CAR_LIMIT and parked >= 3 and people.size() >= PERSON_LIMIT:
		return
	var links: Array = _roads.nearby(_player, 143.0)
	if links.is_empty():
		return
	for i in 85:
		var walk := people.size() < PERSON_LIMIT and i % 2 == 0
		var park_it := not walk and parked < 3 and i % 3 == 0
		if active >= CAR_LIMIT and not walk and not park_it:
			if parked >= 3 and people.size() >= PERSON_LIMIT:
				break
			continue
		var r: Dictionary = links[_rng.randi_range(0, links.size() - 1)]
		if walk and r.bridge:
			continue
		var a: Vector2 = r.a
		var b: Vector2 = r.b
		var total := a.distance_to(b)
		if total < (4.0 if walk else 12.0):
			continue
		var kind: String = "person" if walk else FLEET[_rng.randi_range(0, FLEET.size() - 1)]
		if park_it:
			kind = "sedan"
		if _rng.randf() > 0.5:
			a = r.b
			b = r.a
		if _spawn(kind, r, a, b, _rng.randf_range(1.0, total - 1.0), park_it, false) and not walk:
			if park_it:
				parked += 1
			else:
				active += 1


func _extend(t: Dictionary) -> void:
	# Select a connected street, giving through traffic more weight than side streets.
	var joint: Vector2 = t.end
	var incoming: Vector2 = t.dir
	var next: Dictionary = t.road
	var target: Vector2 = next.a if joint == next.b else next.b
	var branches := 0
	var total_weight := 0.0
	var walking: bool = t.kind == "person"
	for r in _roads.nearby(joint, 0.1):
		if r.id == t.road.id or (r.a != joint and r.b != joint):
			continue
		branches += 1
		if (walking and r.bridge) or (t.kind == "bus" and r.rank < 2):
			continue
		var dest: Vector2 = r.b if joint == r.a else r.a
		var straight := maxf(0.0, incoming.dot(joint.direction_to(dest)))
		var weight := 0.75 + 2.8 * straight * straight
		if not walking:
			weight *= 1.0 + 0.18 * r.rank
		if r.name != "" and r.name == t.road.name:
			weight *= 1.55
		total_weight += weight
		if _rng.randf() * total_weight < weight:
			next = r
			target = dest
	var outgoing := joint.direction_to(target)
	var uturn := incoming.dot(outgoing) < -0.9
	var off: float
	if walking:
		var side := signf(t.offset) * (-1.0 if uturn else 1.0)
		off = (next.width * 0.5 + t.sidewalk) * side
	else:
		off = _offset(t.kind, next, false)
	var corner := (
		0.0
		if uturn
		else minf(6.0, minf(joint.distance_to(target) * 0.4, maxf(0.0, (joint - t.pos).dot(incoming) * 0.48)))
	)
	var p: Vector2 = joint + _left(incoming) * t.offset - incoming * corner
	var q := joint + _left(outgoing) * off + outgoing * corner
	var arm: float = absf(t.offset) * 1.28 if uturn else p.distance_to(q) * 0.38
	if walking and uturn:
		arm = 0.0
	if not walking and branches >= 2:
		var stop_line := maxf(corner, float(t.road.width) * 0.32) + float(t.length) + 0.35
		var approach := maxf(0.0, (joint - t.pos).dot(incoming))
		t.junction = joint
		t.gate = joint + _left(incoming) * t.offset - incoming * minf(stop_line, approach)
		t.incoming = incoming
		t.exit = q
		t.arrival = INF
	t.path.append(p)
	for i in range(1, 7):
		t.path.append(p.bezier_interpolate(p + incoming * arm, q - outgoing * arm, q, float(i) / 6.0))
	t.dir = outgoing
	t.end = target
	t.offset = off
	t.road = next


func _gate_distance(t: Dictionary) -> float:
	return (t.gate - t.pos).dot(t.incoming)


func _exit_clear(t: Dictionary) -> bool:
	# Leave the intersection open when the next lane is backed up.
	var inside: float = maxf(0.0, (t.exit - t.junction).dot(t.dir))
	var player_delta: Vector2 = _player - t.exit
	var player_ahead: float = player_delta.dot(t.dir)
	var player_width := 0.45 if _foot else 1.05
	if player_ahead >= -inside and player_ahead < t.length + 3.8:
		if absf(player_delta.cross(t.dir)) < t.width + player_width and _player_velocity.dot(t.dir) < 1.5:
			return false
	for other in cars:
		if other.serial == t.serial:
			continue
		var delta: Vector2 = other.pos - t.exit
		var ahead: float = delta.dot(t.dir)
		if ahead < -inside or ahead > t.length + other.length + 3.0:
			continue
		if absf(delta.cross(t.dir)) < t.width + other.width and other.speed < 1.5:
			return false
	return true


func _prepare_traffic() -> void:
	# Pedestrians move only after all drivers have checked the same positions.
	_people_positions.resize(people.size())
	for i in people.size():
		_people_positions[i] = people[i].pos
	_junctions.clear()
	for car in cars:
		if car.parked:
			continue
		if car.path.is_empty():
			_extend(car)
		if car.crossing:
			_junctions[car.junction] = car
	for car in cars:
		if car.parked or car.crossing or car.junction == Vector2.INF:
			continue
		if _gate_distance(car) > maxf(5.0, float(car.speed) * 0.9 + 1.5):
			continue
		if car.arrival == INF:
			car.arrival = _time
		var choice: Dictionary = _junctions.get(car.junction, {})
		if not choice.is_empty() and (choice.crossing or choice.arrival <= car.arrival):
			continue
		if _exit_clear(car):
			_junctions[car.junction] = car


func _can_cross(t: Dictionary) -> bool:
	return t.junction == Vector2.INF or int(_junctions.get(t.junction, {}).get("serial", -1)) == t.serial


func _move(t: Dictionary, dt: float) -> void:
	var remaining: float = t.speed * dt
	if remaining <= 0.0:
		return
	if not _can_cross(t):
		remaining = minf(remaining, maxf(0.0, _gate_distance(t)))
	elif t.junction != Vector2.INF and _gate_distance(t) <= remaining:
		t.crossing = true
	for i in 16:
		if t.path.is_empty():
			t.junction = Vector2.INF
			t.crossing = false
			break
		var target: Vector2 = t.path[0]
		var dist: float = t.pos.distance_to(target)
		if dist > remaining:
			t.angle = rotate_toward(t.angle, _heading(target - t.pos), dt * 3.3)
			t.pos = t.pos.move_toward(target, remaining)
			break
		t.pos = target
		remaining -= dist
		t.path.pop_front()


func _following_speed(gap: float, lead_speed: float, headway: float) -> float:
	var reaction := COMFORT_DECEL * headway
	var budget := reaction * reaction + lead_speed * lead_speed + 2.0 * COMFORT_DECEL * maxf(0.0, gap)
	return maxf(0.0, sqrt(budget) - reaction)


func _desired(t: Dictionary) -> float:
	var cap: float = minf(t.cruise, 5.5 + float(t.road.rank) * 2.9)
	var dir := _forward(t.angle)
	var origin: Vector2 = t.pos
	var width: float = t.width
	if dir.dot(t.dir) < 0.83:
		var bend: float = origin.distance_to(t.path[0]) if t.path.size() == 7 else 0.0
		cap = minf(cap, sqrt(4.1 * 4.1 + 2.0 * COMFORT_DECEL * bend))
	if not _can_cross(t):
		cap = minf(cap, sqrt(2.0 * COMFORT_DECEL * maxf(0.0, _gate_distance(t))))
	for other in cars:
		var delta: Vector2 = other.pos - origin
		if delta.length_squared() > TRAFFIC_LOOKAHEAD * TRAFFIC_LOOKAHEAD:
			continue
		var ahead := delta.dot(dir)
		if ahead <= 0.0:
			continue
		var cross_dist := absf(delta.cross(dir))
		if cross_dist > width + other.width + 0.18:
			continue
		var gap: float = ahead - t.length - other.length - 0.85
		var alignment := dir.dot(_forward(other.angle))
		# An oncoming lane is briefly centered over our nose at sharp bends.
		if alignment < -0.85 and cross_dist > 0.6:
			cap = minf(cap, 4.7)
		else:
			cap = minf(cap, _following_speed(gap, maxf(0.0, other.speed * alignment), 0.55))
	var delta: Vector2 = _player - origin
	var ahead := delta.dot(dir)
	var player_width := 0.54 if _foot else 1.05
	if ahead > 0.0 and ahead < TRAFFIC_LOOKAHEAD and absf(delta.cross(dir)) < width + player_width:
		var gap: float = ahead - t.length - (1.0 if _foot else 2.8)
		cap = minf(cap, _following_speed(gap, maxf(0.0, _player_velocity.dot(dir)), 0.55))
	var lane := width + 0.55
	var reach := PEDESTRIAN_LOOKAHEAD + lane
	var reach_squared := reach * reach
	for point in _people_positions:
		delta = point - origin
		if delta.length_squared() > reach_squared:
			continue
		ahead = delta.dot(dir)
		if ahead > 0.0 and ahead < PEDESTRIAN_LOOKAHEAD and absf(delta.cross(dir)) < lane:
			cap = minf(cap, _following_speed(ahead - t.length - 0.95, 0.0, 0.45))
	return cap


func _walk_pace(person: Dictionary, dt: float, player_dist: float) -> float:
	if player_dist < 1.55:
		return 0.0
	if person.pause_left > 0.0:
		person.pause_left -= dt
		return 0.0
	var next: Vector2 = person.path[0]
	if _time > person.pause_at and person.path.size() == 7 and person.pos.distance_to(next) > 4.0:
		person.pause_at = _time + _rng.randf_range(9.0, 24.0)
		person.pause_left = _rng.randf_range(0.75, 2.6)
		return 0.0
	var step: Vector2 = person.pos.move_toward(next, 0.85)
	for car in _moving_cars:
		var delta: Vector2 = step - car.pos
		if delta.length_squared() > car.reach_squared:
			continue
		var facing: Vector2 = car.facing
		var ahead := delta.dot(facing) - float(car.length)
		# Wait at the kerb for a moving lane to clear. Once in the lane,
		# finish crossing while drivers give way.
		var lane: float = car.wait_width
		if ahead > -0.8 and ahead < car.wait_distance and absf(delta.cross(facing)) < lane:
			if absf((person.pos - car.pos).cross(facing)) >= lane:
				return 0.0
	return person.cruise


func _patrols(dt: float, angle: float, speed: float, heat: int) -> float:
	if heat == 0:
		_caught = false
	for i in range(patrols.size() - 1, -1, -1):
		if patrols[i].pos.distance_to(_player) > 180.0:
			_discard(patrols, i)
	var count := clampi(ceili(heat * 0.5), 0, 3)
	while patrols.size() > count:
		_discard(patrols, patrols.size() - 1)
	while patrols.size() < count:
		var i := patrols.size()
		var p := _player
		for attempt in 4:
			var candidate := _player - _forward(angle + i * 0.8 + attempt * PI * 0.5) * (42.0 + i * 13.0)
			p = _roads.nearest(candidate).pos
			if p.distance_to(_player) > 31.0:
				break
		var car := _make("police", p, _heading(_player - p))
		car.speed = 10.0
	var near := false
	var impact := 0.0
	for car in patrols:
		var dist: float = car.pos.distance_to(_player)
		car.timer -= dt
		if dist < 14.0:
			car.target = _player
		elif car.timer <= 0.0 or not car.has("target") or car.pos.distance_to(car.target) < 2.0:
			car.timer = 0.31
			car.target = _player
			for point in _roads.route(car.pos, _player):
				if car.pos.distance_to(point) > 6.5:
					car.target = point
					break
		var face := _heading(car.target - car.pos)
		car.angle = rotate_toward(car.angle, face, dt * 3.0)
		var cruise := minf(23.0 + 1.8 * heat, dist * 0.8 + 8.0)
		if absf(angle_difference(car.angle, face)) > 1.0:
			cruise = 5.0
		var close: bool = dist < 4.5 and (_foot or absf(speed) < 2.5)
		if close:
			near = true
			cruise = 0.0
		car.speed = move_toward(car.speed, cruise, dt * (24.0 if close else 9.0))
		if dist < 3.2 and not close and _wait <= 0.0:
			impact = maxf(impact, 8.0)
			car.speed = -5.5
			_wait = 1.15
		if dist > 2.9 or not close:
			car.pos += _forward(car.angle) * car.speed * dt
		var road: Dictionary = _roads.nearest(car.pos)
		var shift: Vector2 = car.pos - road.pos
		car.pos = road.pos + shift.limit_length(road.width * 0.5 - 0.65)
		_place(car)
		_actors.update_car(car.model, car.speed, dt, 0.0, close)
	_capture = _capture + dt if near else 0.0
	if _capture > 0.55 and not _caught:
		_capture = 0.0
		_caught = true
		return -1.0
	return impact


func _collision(t: Dictionary, angle: float, speed: float) -> float:
	if _foot or _wait > 0.0 or absf(speed) < 1.4 or t.pos.distance_squared_to(_player) > 49.0:
		return 0.0
	var other := _forward(t.angle)
	var axis := _forward(angle)
	var pts := Geometry2D.get_closest_points_between_segments(
		_player - axis * 1.05,
		_player + axis * 1.05,
		t.pos - other * (t.length - t.width),
		t.pos + other * (t.length - t.width)
	)
	if pts[0].distance_to(pts[1]) > 0.95 + t.width:
		return 0.0
	var relative: Vector2 = axis * speed - other * t.speed
	if relative.dot(t.pos - _player) <= 0.0:
		return 0.0
	_wait = 1.25
	t.speed *= 0.45
	return relative.length()


func step(dt: float, pos: Vector2, angle: float, speed: float, heat: int, foot: bool) -> float:
	_time += dt
	_wait -= dt
	_refill -= dt
	_player = pos
	_player_velocity = _forward(angle) * speed
	_foot = foot
	var fresh := _first or _anchor.distance_to(pos) > 160
	if fresh:
		_first = false
		_refill = 0.0
		_opening(angle)
	_anchor = pos
	_started = _started or foot or absf(speed) > 0.1 or heat > 0 or _time > 2.2
	# Give the starting arrangement a moment to settle, then let the city run.
	var sim := dt if _started else 0.0
	var impact := 0.0
	for i in range(cars.size() - 1, -1, -1):
		var car: Dictionary = cars[i]
		var dist_sq: float = pos.distance_squared_to(car.pos)
		if car.mine:
			car.model.visible = dist_sq <= 154.0 * 154.0
			if not car.model.visible:
				continue
		if dist_sq > 154.0 * 154.0 or (car.jam > 23.0 and dist_sq > 45.0 * 45.0):
			_discard(cars, i)
	if sim > 0.0:
		_prepare_traffic()
	_moving_cars.clear()
	for car in cars:
		if not car.model.visible:
			continue
		if not car.parked and sim > 0.0:
			var cap := _desired(car)
			var brake: bool = cap < car.speed - 0.5
			var acceleration := 1.6 if car.kind in ["bus", "rickshaw"] else 2.6
			car.speed = move_toward(car.speed, cap, sim * (BRAKE_DECEL if brake else acceleration))
			car.jam = car.jam + dt if car.speed < 0.2 else 0.0
			var heading: float = car.angle
			_move(car, sim)
			_place(car)
			if pos.distance_squared_to(car.pos) < 78.0 * 78.0:
				var turn := clampf(angle_difference(heading, car.angle) / sim, -1.0, 1.0)
				_actors.update_car(car.model, car.speed, sim, turn, brake or cap < 0.3)
		impact = maxf(impact, _collision(car, angle, speed))
		# Every pedestrian sees the same post-collision traffic this tick. A
		# conservative radius encloses each car's crossing test rectangle.
		if sim > 0.0 and car.speed >= 0.9:
			car.facing = _forward(car.angle)
			car.wait_distance = 2.0 + car.speed * 1.15
			car.wait_width = car.width + 0.52
			var reach: float = car.length + car.wait_distance + car.wait_width
			car.reach_squared = reach * reach
			_moving_cars.append(car)
	for i in range(people.size() - 1, -1, -1):
		var person: Dictionary = people[i]
		var dist: float = pos.distance_to(person.pos)
		if dist > 85.0:
			_discard(people, i)
			continue
		if person.has("companion"):
			var adult: Dictionary = person.companion
			if not is_instance_valid(adult.model) or adult.model.is_queued_for_deletion():
				_discard(people, i)
				continue
			person.angle = adult.angle
			person.pos = adult.pos + _left(_forward(adult.angle)) * 0.75
			_place(person)
			if dist < 57.0:
				_actors.walk(person.model, adult.speed * 1.3, _time + person.serial * 0.45)
			continue
		if sim > 0.0:
			if person.path.is_empty():
				_extend(person)
			person.speed = move_toward(person.speed, _walk_pace(person, sim, dist), sim * 3.2)
			if person.speed > 0.0:
				_move(person, sim)
		if person.speed <= 0.0 and dist < 2.8 and foot:
			person.angle = rotate_toward(person.angle, _heading(pos - person.pos), dt * 4.0)
		_place(person)
		if dist < 57.0:
			_actors.walk(person.model, person.speed, _time + person.serial * 0.45)
	if _refill <= 0.0:
		_refill = 0.62
		_replenish()
	var pursuit := _patrols(dt, angle, speed, heat)
	return -1.0 if pursuit < 0.0 else maxf(impact, pursuit)
