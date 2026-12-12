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
var cars: Array = []
var people: Array = []
var patrols: Array = []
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
		"cruise": float(CRUISE.get(kind, 10.0)) * _rng.randf_range(0.9, 1.1),
		"length": LENGTHS.get(kind, 2.1),
		"width": WIDTHS.get(kind, 0.96),
		"serial": _serial,
		"path": [],
		"timer": 0.0,
		"jam": 0.0
	}
	if kind == "person":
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
	if kind == "rickshaw":
		return minf(4.0, curb)
	if kind == "bike":
		return width * 0.32
	if r.rank >= 3:
		return minf(curb, width * (0.365 if kind in ["bus", "cng"] else 0.135))
	return minf(curb, clampf(width * 0.2, 1.55, 2.6))


func _spawn(
	kind: String, r: Dictionary, from: Vector2, to: Vector2, s: float, parked: bool, initial: bool
) -> bool:
	if kind == "bus" and r.rank < 2:
		return false
	if parked and (r.width < 10.0 or r.bridge or s < 5 or from.distance_to(to) - s < 5):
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
	# Follow connected OSM ways, joining offset lane segments with a cubic turn.
	var joint: Vector2 = t.end
	var incoming: Vector2 = t.dir
	var next: Dictionary = t.road
	var target: Vector2 = next.a if joint == next.b else next.b
	var best := -INF
	for r in _roads.nearby(joint, 0.1):
		if r.id == t.road.id or (r.a != joint and r.b != joint):
			continue
		if t.kind == "bus" and r.rank < 2:
			continue
		var dest: Vector2 = r.b if joint == r.a else r.a
		var score := incoming.dot(joint.direction_to(dest)) + _rng.randf() * 0.72
		if r.name != "" and r.name == t.road.name:
			score += 0.32
		if score > best:
			best = score
			next = r
			target = dest
	var outgoing := joint.direction_to(target)
	var uturn := incoming.dot(outgoing) < -0.9
	var off: float = (
		t.offset if t.kind == "person" and t.road.width == next.width else _offset(t.kind, next, false)
	)
	var corner := (
		0.0
		if uturn
		else minf(6.0, minf(joint.distance_to(target) * 0.4, maxf(0.0, (joint - t.pos).dot(incoming) * 0.48)))
	)
	var p: Vector2 = joint + _left(incoming) * t.offset - incoming * corner
	var q := joint + _left(outgoing) * off + outgoing * corner
	var arm: float = t.offset * 1.28 if uturn else p.distance_to(q) * 0.38
	t.path.append(p)
	for i in range(1, 7):
		t.path.append(p.bezier_interpolate(p + incoming * arm, q - outgoing * arm, q, float(i) / 6.0))
	t.dir = outgoing
	t.end = target
	t.offset = off
	t.road = next


func _move(t: Dictionary, dt: float) -> void:
	var remaining: float = t.speed * dt
	for i in 16:
		if t.path.is_empty():
			_extend(t)
		var target: Vector2 = t.path[0]
		var dist: float = t.pos.distance_to(target)
		if dist > remaining:
			t.angle = rotate_toward(t.angle, _heading(target - t.pos), dt * 3.3)
			t.pos = t.pos.move_toward(target, remaining)
			break
		t.pos = target
		remaining -= dist
		t.path.pop_front()


func _desired(t: Dictionary) -> float:
	var cap: float = minf(t.cruise, 5.5 + float(t.road.rank) * 2.9)
	if t.path.size() > 1 and t.pos.distance_to(t.path[0]) < 8.0 and t.dir.dot(_forward(t.angle)) < 0.8:
		cap = minf(cap, 4.3)
	var dir := _forward(t.angle)
	for other in cars:
		var delta: Vector2 = other.pos - t.pos
		if delta.length_squared() > 361.0:
			continue
		var ahead := delta.dot(dir)
		if ahead <= 0.0:
			continue
		var cross_dist := absf(delta.cross(dir))
		if cross_dist > t.width + other.width + 0.18:
			continue
		var gap: float = ahead - t.length - other.length - 0.9
		if dir.dot(_forward(other.angle)) < -0.85:
			cap = minf(cap, 4.7)
			continue
		cap = minf(cap, maxf(0.0, gap * 1.35))
	var delta: Vector2 = _player - t.pos
	var ahead := delta.dot(dir)
	if ahead > 0.0 and ahead < 18 and absf(delta.cross(dir)) < t.width + (0.54 if _foot else 1.05):
		var gap: float = ahead - t.length - (1.0 if _foot else 3.2)
		cap = minf(cap, maxf(0.0, gap * 1.45))
	return cap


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
		var dist: float = pos.distance_to(car.pos)
		if car.mine:
			car.model.visible = dist <= 154.0
			if not car.model.visible:
				continue
		if dist > 154 or (car.jam > 23.0 and dist > 45.0):
			_discard(cars, i)
			continue
		if not car.parked and sim > 0.0:
			var cap := _desired(car)
			var brake: bool = cap < car.speed - 0.5
			car.speed = move_toward(car.speed, cap, sim * (8.0 if brake else 2.6))
			car.jam = car.jam + dt if car.speed < 0.2 else 0.0
			_move(car, sim)
			_place(car)
			if dist < 78.0:
				_actors.update_car(car.model, car.speed, sim, 0.0, brake)
		impact = maxf(impact, _collision(car, angle, speed))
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
		person.speed = 0.0 if dist < 1.55 or not _started else person.cruise
		if sim > 0.0 and person.speed > 0:
			_move(person, sim)
		elif dist < 2.8 and foot:
			person.angle = rotate_toward(person.angle, _heading(pos - person.pos), dt * 4.0)
		_place(person)
		if dist < 57.0:
			_actors.walk(person.model, person.speed, _time + person.serial * 0.45)
	if _refill <= 0.0:
		_refill = 0.62
		_replenish()
	var pursuit := _patrols(dt, angle, speed, heat)
	return -1.0 if pursuit < 0.0 else maxf(impact, pursuit)
