extends RefCounted
## The original compact Arcade grid. Coordinates use X and Z in metres,
## with north along negative Z. This has the same query API as roads.gd.

const SPAWN := Vector2(-2, 372)
const FERRIES := [
	Vector3(-48, 312, -1.29), Vector3(-149, 172, 1.35), Vector3(-40, 35, 1.84), Vector3(-139, 450, -1.62)
]
const RIVER_RECT := Rect2(-188, -275, 176, 1050)
const AREAS := [
	["Keraniganj", -200, 250, "mill"],
	["Gulshan", 400, 100, "luxury"],
	["Motijheel", 400, 350, "office"],
	["Ramna", 200, 100, "luxury"],
	["Paltan", 200, 350, "office"],
	["Lalbagh", 0, 50, "old"],
	["Old Dhaka", 0, 250, "old"],
	["Sadarghat", 0, 350, "old"]
]
const HERITAGE := [
	["Ahsan Manzil", 50, 250, 30, 58, "palace"],
	["Star Mosque", 50, 50, 31, 42, "mosque"],
	["City Hall", 250, 350, 58, 30, "palace"],
	["Baitul Aman", 250, 150, 43, 31, "mosque"]
]
const CHAPTERS := [
	[
		"Riverfront Run",
		1500,
		0,
		false,
		[
			[-2, 249, "Reach Ahsan Manzil"],
			[3, 154, "Collect the parcel"],
			[145, 102, "Deliver to Ramna Market"]
		]
	],
	[
		"Bridge Blitz",
		3000,
		67,
		false,
		[
			[49, 98, "Start the time trial"],
			[-110, 98, "Cross the north bridge"],
			[-203, 283, "Race past Keraniganj"],
			[-73, 398, "Cross the south bridge"],
			[0, 449, "Finish at Sadarghat"]
		]
	],
	[
		"Hot Wheels",
		4500,
		84,
		true,
		[
			[91, 498, "Meet the driver"],
			[301, 404, "Outrun the patrol"],
			[399, 229, "Pass through Motijheel"],
			[272, 1, "Reach the safe house"]
		]
	],
	[
		"Last Launch",
		6000,
		88,
		false,
		[
			[202, 48, "Pick up the crew"],
			[98, 178, "Head to Paltan"],
			[162, 299, "Reach City Hall"],
			[302, 383, "Collect the tickets"],
			[90, 402, "Race to the river"],
			[-4, 348, "Catch the ferry"]
		]
	]
]

var places: Array = []
var missions: Array = []
var _districts := {}
var _streets := []
var _nodes := PackedVector2Array()
var _neighbors := []
var _river := {}


func _place(label: String, pos: Vector2, kind: String, style: String) -> Dictionary:
	return {"name": label, "pos": pos, "anchor": pos, "kind": kind, "style": style, "yaw": 0.0}


func _init() -> void:
	for area in AREAS:
		var place := _place(area[0], Vector2(area[1], area[2]), "district", area[3])
		places.append(place)
		_districts[place.name] = place
	for site in HERITAGE:
		var center := Vector2(site[1], site[2])
		var west: bool = site[1] == 50
		var stop := center + (Vector2.LEFT if west else Vector2.DOWN) * 50.0
		var landmark := _place(site[0], stop, "landmark", site[5])
		landmark.anchor = center
		landmark.yaw = -PI / 2.0 if west else 0.0
		landmark.door = center + (Vector2.LEFT if west else Vector2.DOWN) * 40.0
		landmark.size = Vector2(site[3], site[4])
		places.append(landmark)
	for site in [
		["North Bridge", -100, 100],
		["South Bridge", -100, 400],
		["Ramna Market", 145, 100],
		["Sadarghat Launch Terminal", 0, 348]
	]:
		places.append(_place(site[0], Vector2(site[1], site[2]), "sight", ""))
	for chapter in CHAPTERS:
		var points := []
		for entry in chapter[4]:
			var pos := Vector2(entry[0], entry[1])
			var point := _place(entry[2], pos, "objective", district_place(pos).style)
			point.text = entry[2]
			points.append(point)
		missions.append(
			{
				"name": chapter[0],
				"pay": chapter[1],
				"limit": chapter[2],
				"chase": chapter[3],
				"description": points[-1].text,
				"points": points
			}
		)

	# Preserve the original intersection and segment order for route ties.
	for z in range(0, 501, 100):
		for x in range(0, 401, 100):
			_nodes.append(Vector2(x, z))
	for z in range(100, 401, 100):
		_nodes.append(Vector2(-200, z))
	for i in _nodes.size():
		_neighbors.append([])
	for i in 30:
		if i % 5 < 4:
			_add_road(i, i + 1)
		if i < 25:
			_add_road(i, i + 5)
	for i in range(30, 34):
		if i < 33:
			_add_road(i, i + 1)
		if i == 30 or i == 33:
			_add_road(i, 5 if i == 30 else 20, true)
	var corners := PackedVector2Array()
	for i in 4:
		corners.append(
			RIVER_RECT.position + RIVER_RECT.size * Vector2(1 if i in [1, 2] else 0, 1 if i >= 2 else 0)
		)
	_river = {"water": true, "points": corners, "id": 0}


func _add_road(u: int, v: int, bridge: bool = false) -> void:
	var a := _nodes[u]
	var b := _nodes[v]
	var label := ("North Bridge" if a.y == 100 else "South Bridge") if bridge else ""
	_streets.append(
		{
			"id": _streets.size(),
			"a": a,
			"b": b,
			"pos": (a + b) * .5,
			"name": label,
			"rank": 3,
			"width": 16.0,
			"length": a.distance_to(b),
			"bridge": bridge,
			"u": u,
			"v": v
		}
	)
	_neighbors[u].append(v)
	_neighbors[v].append(u)


func district(p: Vector2) -> String:
	if p.x < -20:
		return "Keraniganj"
	if p.x > 300:
		return "Gulshan" if p.y < 215 else "Motijheel"
	if p.x > 105:
		return "Ramna" if p.y < 205 else "Paltan"
	if p.y < 133:
		return "Lalbagh"
	return "Old Dhaka" if p.y < 298 else "Sadarghat"


func district_place(p: Vector2) -> Dictionary:
	return _districts[district(p)]


func nearest(p: Vector2) -> Dictionary:
	var best := INF
	var result := {}
	var pos := Vector2.ZERO
	for road in _streets:
		var q := Geometry2D.get_closest_point_to_segment(p, road.a, road.b)
		var d := p.distance_squared_to(q)
		if d < best:
			best = d
			result = road
			pos = q
	var found := result.duplicate()
	found.pos = pos
	return found


func nearby(p: Vector2, radius: float) -> Array:
	var result := []
	for road in _streets:
		var q := Geometry2D.get_closest_point_to_segment(p, road.a, road.b)
		if p.distance_squared_to(q) <= radius * radius:
			var found: Dictionary = road.duplicate()
			found.pos = q
			result.append(found)
	return result


func polygons(p: Vector2, radius: float) -> Array:
	if RIVER_RECT.intersects(Rect2(p - Vector2.ONE * radius, Vector2.ONE * 2.0 * radius), true):
		return [_river]
	return []


func route(start: Vector2, goal: Vector2) -> PackedVector2Array:
	var origin := nearest(start)
	var target := nearest(goal)
	var path := PackedVector2Array([start])
	if start != origin.pos:
		path.append(origin.pos)
	if origin.id != target.id:
		# The original Arcade directions use Dijkstra with both endpoints
		# seeded, so the closer side of either bridge is always considered.
		var costs := PackedFloat32Array()
		var prev := PackedInt32Array()
		var done := PackedByteArray()
		costs.resize(_nodes.size())
		prev.resize(_nodes.size())
		done.resize(_nodes.size())
		costs.fill(INF)
		prev.fill(-1)
		for i in [origin.u, origin.v]:
			costs[i] = _nodes[i].distance_to(origin.pos)
		for step in _nodes.size():
			var best := INF
			var u := -1
			for i in _nodes.size():
				if done[i] == 0 and costs[i] < best:
					best = costs[i]
					u = i
			if u < 0:
				break
			done[u] = 1
			for v in _neighbors[u]:
				var new_cost := best + _nodes[u].distance_to(_nodes[v])
				if new_cost < costs[v]:
					costs[v] = new_cost
					prev[v] = u
		var ca := costs[target.u] + _nodes[target.u].distance_to(target.pos)
		var cb := costs[target.v] + _nodes[target.v].distance_to(target.pos)
		var cur: int = target.u if ca < cb else target.v
		var backtrack := PackedVector2Array()
		while cur >= 0:
			backtrack.append(_nodes[cur])
			cur = prev[cur]
		backtrack.reverse()
		for v in backtrack:
			if path[-1] != v:
				path.append(v)
	if path[-1] != target.pos:
		path.append(target.pos)
	if path.size() == 1 or goal != path[-1]:
		path.append(goal)
	return path
