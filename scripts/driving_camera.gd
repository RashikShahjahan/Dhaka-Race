extends Camera3D

const DRIVE_VIEWS := [Vector3(7.3, 2.65, 1.36), Vector3(9.8, 5.2, 1.62), Vector3(5.6, 1.94, 1.16)]
const WALK_VIEWS := [Vector3(4.3, 2.36, 1.55), Vector3(6.45, 4.05, 1.55), Vector3(2.85, 1.97, 1.4)]

var yaw := 0.0
var photo := false
var photo_moving := false
var _orbit := 0.0
var _tilt := 0.0
var _photo_zoom := 6.0
var _travel := 0.0
var _last_mode := -1


func reset(heading: float) -> void:
	yaw = heading
	_orbit = 0.0
	_tilt = 0.0
	_last_mode = -1


func set_photo(active: bool) -> void:
	photo = active
	photo_moving = false
	_photo_zoom = 6.0
	_tilt = 0.0
	_orbit = 0.0
	_last_mode = -1


func drag(motion: Vector2) -> void:
	_orbit = wrapf(_orbit - motion.x * 0.0065, -PI, PI)
	if photo:
		_tilt = clampf(_tilt + motion.y * 0.0065, -0.18, 1.1)
		photo_moving = true


func zoom(steps: float) -> void:
	_photo_zoom = clampf(_photo_zoom * pow(0.86, steps), 2.2, 19.0)
	photo_moving = photo


func follow(
	point: Vector2, heading: float, kind: String, extent: float, speed: float, steer: float,
	mode: int, roads, dt: float
) -> void:
	var walking := kind == "foot"
	var hood := mode == 3 and not walking and not photo
	var orbiting := photo or Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT)
	var snap := dt == 0.0 or _last_mode != mode
	_last_mode = mode
	if not orbiting:
		_orbit *= exp(-dt * 3.5)
	var lead := 0.0 if orbiting or walking else steer * clampf(speed / 90.0, -0.24, 0.24)
	var desired_yaw := heading + _orbit + lead
	yaw = desired_yaw if snap else lerp_angle(yaw, desired_yaw, 1.0 - exp(-dt * (17.0 if orbiting else 7.5)))
	if photo:
		# Finish the easing at its exact destination instead of requesting
		# frames forever for changes smaller than a float32 camera angle.
		photo_moving = absf(angle_difference(yaw, desired_yaw)) > 1e-8
		if not photo_moving:
			yaw = desired_yaw
	var forward := Vector2(sin(yaw), -cos(yaw))
	var base := Vector3(point.x, 0.0, point.y)
	var pace := smoothstep(2.0, 36.0, absf(speed))
	var target_fov := 54.0 + (0.0 if photo else pace * 9.0)
	if hood:
		var nose := Vector2(sin(heading), -cos(heading)) * extent * 0.56
		var roof := 2.83 if kind == "bus" else (1.52 if kind in ["cng", "rickshaw"] else 1.2)
		position = base + Vector3(nose.x, roof, nose.y)
		rotation = Vector3(-0.023, -yaw, -steer * pace * 0.021)
		target_fov += 9.0
	else:
		var profile: Vector3 = (WALK_VIEWS if walking else DRIVE_VIEWS)[mini(mode, 2)]
		var scale_factor := 1.5 if kind == "bus" else (1.12 if kind == "rickshaw" else 1.0)
		var height := profile.y * scale_factor
		var desired := profile.x * scale_factor + (0.0 if walking else pace * 0.85)
		if photo:
			desired = _photo_zoom * cos(_tilt)
			height = maxf(0.45, profile.z + _photo_zoom * sin(_tilt))
		var clear_distance := _clear_distance(point, forward, desired, height, roads)
		# Move in immediately at a wall, then ease back once the view is clear.
		if snap or photo or clear_distance < _travel:
			_travel = clear_distance
		else:
			_travel = lerpf(_travel, clear_distance, 1.0 - exp(-dt * 6.0))
		var raise := (desired - _travel) * 0.24
		var lift := 0.0 if photo or not walking else sin(Time.get_ticks_msec() * 0.011) * minf(absf(speed) * 0.004, 0.022)
		position = base + Vector3(-forward.x * _travel, height + raise + lift, -forward.y * _travel)
		var aim := Vector3(forward.x, 0.0, forward.y) * (0.0 if photo else 2.2 + pace * 2.1)
		look_at(base + aim + Vector3.UP * profile.z * scale_factor)
		if not photo:
			rotate_object_local(Vector3.BACK, -steer * pace * 0.017)
	fov = target_fov if snap else lerpf(fov, target_fov, 1.0 - exp(-dt * 5.5))


func _clear_distance(point: Vector2, forward: Vector2, distance: float, height: float, roads) -> float:
	if photo and height > 7.0:
		return distance
	var sample := minf(1.3, distance)
	while sample <= distance:
		var world_point := point - forward * sample
		var edge: Dictionary = roads.nearest(world_point)
		if world_point.distance_to(edge.pos) > edge.width * 0.5 + 2.2:
			return clampf(sample - 0.62, minf(1.1, distance), distance)
		if sample == distance:
			break
		sample = minf(distance, sample + 0.72)
	return distance
