extends RefCounted
## Native spatial index and GPS for the original Dhaka Drive street graph.
## Vector2 maps to the horizontal X/Z plane of the 3D scene. The data is
## derived from OpenStreetMap contributors under ODbL 1.0, as in the source.

const WIDTHS := [7.0, 8.0, 10.0, 12.0, 14.0]
const DATA := "res://world/dhaka.bin"
var places: Array = []
var missions: Array = []
var _districts: Array = []
var _names: Array = []
var _node := PackedVector2Array()
# Three integers per road: start vertex, end vertex, name ID / bridge / rank.
var _roads := PackedInt32Array()
var _grid := PackedInt32Array()
var _segments := PackedInt32Array()
var _x0: int
var _z0: int
var _cols: int
var _rows: int
var _cell: float
var _seen := PackedInt64Array()
var _query_id := 0
var _last_cells := Vector4i(-1, -1, -1, -1)
var _last_candidates := PackedInt32Array()
var _areas: Array = []
var _bounds: Array[Rect2] = []

# Packed adjacency and reusable A* scratch space. An epoch avoids a full
# graph reset when a driver misses a turn and the GPS recalculates.
var _links := PackedInt32Array()
var _adj := PackedInt32Array()
var _cost := PackedFloat32Array()
var _mark := PackedInt64Array()
var _previous := PackedInt32Array()
var _distance := PackedFloat64Array()
var _heap := PackedInt32Array()
var _priority := PackedFloat64Array()
var _epoch := 0
var _size := 0
var _destination: Vector2


func _bytes(file: FileAccess) -> PackedByteArray:
	var length := file.get_32()
	return file.get_buffer(length)


func _vectors(file: FileAccess) -> PackedVector2Array:
	var data := _bytes(file).to_float32_array()
	var result := PackedVector2Array()
	result.resize(data.size() >> 1)
	for i in result.size():
		result[i] = Vector2(data[2 * i], data[2 * i + 1])
	return result


func _init() -> void:
	var file := FileAccess.open(DATA, FileAccess.READ)
	if file == null or file.get_buffer(4).get_string_from_ascii() != "DHK1":
		push_error("Dhaka street data is missing or invalid: " + DATA)
		return
	var info: Dictionary = JSON.parse_string(_bytes(file).get_string_from_utf8())
	_names = info.names
	_x0 = int(info.x0)
	_z0 = int(info.z0)
	_cols = int(info.columns)
	_rows = int(info.rows)
	_cell = float(info.cell_size)
	_node = _vectors(file)
	_roads = _bytes(file).to_int32_array()
	_grid = _bytes(file).to_int32_array()
	_segments = _bytes(file).to_int32_array()
	_links = _bytes(file).to_int32_array()
	_adj = _bytes(file).to_int32_array()
	_cost = _bytes(file).to_float32_array()
	_seen.resize(_roads.size() / 3)
	_previous.resize(_node.size())
	_mark.resize(_node.size())
	_distance.resize(_node.size())
	_heap.resize(4096)
	_priority.resize(4096)
	for i in file.get_32():
		var water := bool(file.get_32())
		var points := _vectors(file)
		var box := Rect2(points[0], Vector2.ZERO)
		for point in points:
			box = box.expand(point)
		_bounds.append(box)
		_areas.append({"water": water, "points": points, "id": i})
	file.close()
	var index := {}
	for entry in info.places:
		var anchor := Vector2(entry[1], entry[2])
		var road := nearest(anchor)
		var place := {
			"name": entry[0], "kind": entry[3], "style": entry[4], "anchor": anchor, "pos": road.pos
		}
		places.append(place)
		if place.kind == "district":
			_districts.append(place)
		index[place.name] = place
	for i in info.missions.size():
		var record: Array = info.missions[i]
		var stops := []
		for j in range(3, record.size() - 1):
			var place: Dictionary = index[record[j]].duplicate()
			var label: String = "Shahjalal Airport" if place.style == "airport" else place.name
			place.text = ("Reach " if j == 3 else "To ") + label
			stops.append(place)
		missions.append(
			{
				"name": record[0],
				"pay": int(record[1]),
				"limit": int(record[2]),
				"chase": i == 3 or i == 8,
				"description": record[-1],
				"points": stops
			}
		)


func _road(id: int, pos: Vector2) -> Dictionary:
	var offset := id * 3
	var flags := _roads[offset + 2]
	var street: String = _names[flags >> 8]
	var rank := flags & 7
	var a := _node[_roads[offset]]
	var b := _node[_roads[offset + 1]]
	return {
		"id": id,
		"pos": pos,
		"a": a,
		"b": b,
		"name": street,
		"rank": rank,
		"width": 16.0 if street == "Ahsanullah Road" else WIDTHS[rank],
		"bridge": bool(flags & 8),
		"length": a.distance_to(b)
	}


func _candidates(p: Vector2, radius: float) -> PackedInt32Array:
	var xmin := maxi(0, floori((p.x - radius) / _cell) - _x0)
	var xmax := mini(_cols - 1, floori((p.x + radius) / _cell) - _x0)
	var zmin := maxi(0, floori((p.y - radius) / _cell) - _z0)
	var zmax := mini(_rows - 1, floori((p.y + radius) / _cell) - _z0)
	# Successive camera probes usually touch the same grid cells. Only
	# reuse the ordered segment IDs, never a previous point's distances.
	var cells := Vector4i(xmin, xmax, zmin, zmax)
	if cells == _last_cells:
		return _last_candidates
	var found := PackedInt32Array()
	_query_id += 1
	for x in range(xmin, xmax + 1):
		for z in range(zmin, zmax + 1):
			var cell := z * _cols + x
			for j in range(_grid[cell], _grid[cell + 1]):
				var id := _segments[j]
				if _seen[id] != _query_id:
					_seen[id] = _query_id
					found.append(id)
	_last_cells = cells
	_last_candidates = found
	return found


func nearest(p: Vector2) -> Dictionary:
	var best := INF
	var hit := -1
	var pos := Vector2.ZERO
	var radius := 27.0
	while true:
		var all_roads := radius >= 3000.0
		var candidates := PackedInt32Array() if all_roads else _candidates(p, radius)
		var count := _seen.size() if all_roads else candidates.size()
		for k in count:
			var id := k if all_roads else candidates[k]
			var q := Geometry2D.get_closest_point_to_segment(
				p, _node[_roads[id * 3]], _node[_roads[id * 3 + 1]]
			)
			var dist := p.distance_squared_to(q)
			if dist < best:
				best = dist
				hit = id
				pos = q
		if all_roads or best <= radius * radius:
			break
		radius *= 2.0
	return _road(hit, pos) if hit >= 0 else {}


func nearby(p: Vector2, radius: float) -> Array:
	var found := []
	var radius_sq := radius * radius
	for id in _candidates(p, radius):
		var q := Geometry2D.get_closest_point_to_segment(p, _node[_roads[id * 3]], _node[_roads[id * 3 + 1]])
		if p.distance_squared_to(q) <= radius_sq:
			found.append(_road(id, q))
	return found


func district_place(p: Vector2) -> Dictionary:
	var best := INF
	var result := {}
	for place in _districts:
		var dist := p.distance_squared_to(place.pos)
		if dist < best:
			result = place
			best = dist
	return result


func district(p: Vector2) -> String:
	return district_place(p).get("name", "Dhaka")


func polygons(p: Vector2, radius: float) -> Array:
	var found := []
	var box := Rect2(p - Vector2.ONE * radius, Vector2.ONE * 2. * radius)
	for i in _areas.size():
		if box.intersects(_bounds[i], true):
			found.append(_areas[i])
	return found


func _offer(id: int, distance: float, prev: int) -> void:
	if _mark[id] == _epoch and _distance[id] <= distance:
		return
	_mark[id] = _epoch
	_distance[id] = distance
	_previous[id] = prev
	var score := distance + _node[id].distance_to(_destination) * 1.13
	var i := _size
	if i == _heap.size():
		_heap.resize(i * 2)
		_priority.resize(i * 2)
	_size += 1
	while i > 0:
		var parent := (i - 1) >> 1
		if score >= _priority[parent]:
			break
		_heap[i] = _heap[parent]
		_priority[i] = _priority[parent]
		i = parent
	_heap[i] = id
	_priority[i] = score


func _take() -> int:
	var id := _heap[0]
	var score := _priority[0]
	_size -= 1
	var last := _heap[_size]
	var last_score := _priority[_size]
	var i := 0
	while i * 2 + 1 < _size:
		var child := i * 2 + 1
		if child + 1 < _size and _priority[child + 1] < _priority[child]:
			child += 1
		if last_score <= _priority[child]:
			break
		_heap[i] = _heap[child]
		_priority[i] = _priority[child]
		i = child
	_heap[i] = last
	_priority[i] = last_score
	if score > _distance[id] + _node[id].distance_to(_destination) * 1.13:
		return -1
	return id


func route(start: Vector2, goal: Vector2) -> PackedVector2Array:
	var first := nearest(start)
	var end := nearest(goal)
	var path := PackedVector2Array([start])
	if start.distance_squared_to(first.pos) > .0001:
		path.append(first.pos)
	if first.id != end.id:
		_epoch += 1
		_size = 0
		_destination = end.pos
		var target_a := _roads[3 * end.id]
		var target_b := _roads[3 * end.id + 1]
		for j in 2:
			var from_id := _roads[3 * first.id + j]
			_offer(from_id, _node[from_id].distance_to(first.pos), -1)
		while _size > 0:
			var here := _take()
			if here < 0:
				continue
			if here == target_a or here == target_b:
				var backtrack := PackedVector2Array()
				while here >= 0:
					backtrack.append(_node[here])
					here = _previous[here]
				backtrack.reverse()
				for waypoint in backtrack:
					if path[-1].distance_squared_to(waypoint) > .0001:
						path.append(waypoint)
				break
			for j in range(_links[here], _links[here + 1]):
				_offer(_adj[j], _distance[here] + _cost[j], here)
	if path[-1].distance_squared_to(end.pos) > .0001:
		path.append(end.pos)
	if path.size() == 1 or goal != path[-1]:
		path.append(goal)
	return path
