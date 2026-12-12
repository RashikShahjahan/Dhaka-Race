extends RefCounted
## Native models recovered from the Dhaka Drive scene. All units are metres, forward is -Z.

const KINDS := ["coupe", "sedan", "bus", "cng", "bike", "rickshaw", "taxi", "police"]
const OUTFITS := 11
# Centre of each red rear lens in the imported vehicle, forward is -Z.
const BRAKE_LENS := {
	"sedan": [Vector3(0.62, 0.625, 2.081), Vector2(0.40, 0.105)],
	"taxi": [Vector3(0.62, 0.625, 2.081), Vector2(0.40, 0.105)],
	"bus": [Vector3(1.0, 1.145, 3.961), Vector2(0.165, 0.155)],
	"cng": [Vector3(0.585, 0.891, 1.360), Vector2(0.105, 0.111)],
	"bike": [Vector3(0.0, 0.741, 0.945), Vector2(0.175, 0.064)]
}
static var _assets: Dictionary = {}
static var _brake_material: StandardMaterial3D


static func _model(asset: String) -> Node3D:
	if not _assets.has(asset):
		_assets[asset] = load("res://vehicles/%s.glb" % asset)
	var result: Node3D = _assets[asset].instantiate()
	result.name = asset
	var shade := result.find_child("ContactShade", true, false) as MeshInstance3D
	if shade:
		shade.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		shade.get_active_material(0).render_priority = -2
	# The original traffic and people use linear per-vertex colour in addition to UV atlases.
	if asset != "coupe":
		for part: MeshInstance3D in result.find_children("*", "MeshInstance3D", true, false):
			if part.mesh.surface_get_format(0) & Mesh.ARRAY_FORMAT_COLOR:
				var material := part.get_active_material(0) as StandardMaterial3D
				material.vertex_color_use_as_albedo = true
				material.vertex_color_is_srgb = false
				if part.name == &"Part2":
					part.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return result


static func _local_material(model: Node3D, key: String) -> StandardMaterial3D:
	var part := model.find_child(key, true, false) as MeshInstance3D
	var material := part.get_active_material(0).duplicate() as StandardMaterial3D
	part.material_override = material
	return material


static func vehicle(kind: String) -> Node3D:
	if kind not in KINDS:
		kind = "sedan"
	var model := _model(kind)
	model.set_meta(&"kind", kind)
	if kind == "coupe" or kind == "bike":
		model.set_meta(&"wheel_angle", 0.0)
		model.set_meta(&"wheels", model.find_children("Wheel??", "Node3D", true, false))
		if kind == "bike":
			model.set_meta(&"frame", model.find_child("BikeFrame", true, false))
		else:
			model.set_meta(&"knuckles", model.find_children("KnuckleF?", "Node3D", true, false))
			var finish := _local_material(model, "BodyPaint")
			finish.clearcoat_enabled = true
			finish.clearcoat = 0.98
			finish.clearcoat_roughness = 0.14
			model.set_meta(&"finish", finish)
			var lights: Array[StandardMaterial3D] = []
			for key in ["TailLamp", "TailCore", "TailLens", "TailHalo", "TailSpill"]:
				var material := _local_material(model, key)
				if key in ["TailHalo", "TailSpill"]:
					var card := model.find_child(key, true, false) as MeshInstance3D
					card.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
					material.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
					material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
					material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
					material.render_priority = 1
				lights.append(material)
			model.set_meta(&"lamps", lights)
			_set_brake(model, false)
	elif kind == "police":
		var bar: Array[StandardMaterial3D] = []
		for key in ["lightRed", "lightBlue"]:
			var lens := _local_material(model, key)
			lens.shading_mode = BaseMaterial3D.SHADING_MODE_PER_PIXEL
			lens.emission_enabled = true
			lens.emission = lens.albedo_color
			bar.append(lens)
		model.set_meta(&"bar", bar)
		model.set_meta(&"blink", 0.0)
	if BRAKE_LENS.has(kind):
		_add_brake_lights(model, kind)
	return model


static func _add_brake_lights(model: Node3D, kind: String) -> void:
	if _brake_material == null:
		_brake_material = StandardMaterial3D.new()
		_brake_material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		_brake_material.albedo_color = Color(2.8, 0.16, 0.07)
	var lens: Array = BRAKE_LENS[kind]
	var mesh := QuadMesh.new()
	mesh.size = lens[1]
	var housing := Node3D.new()
	var mount: Node3D = model.get_meta(&"frame", model)
	mount.add_child(housing)
	for side in ([1.0] if kind == "bike" else [-1.0, 1.0]):
		var light := MeshInstance3D.new()
		light.mesh = mesh
		light.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		light.material_override = _brake_material
		light.position = lens[0]
		light.position.x *= side
		housing.add_child(light)
	housing.hide()
	model.set_meta(&"brake_lenses", housing)


static func _set_brake(model: Node3D, braking: bool) -> void:
	model.set_meta(&"braking", braking)
	var lights: Array = model.get_meta(&"lamps")
	lights[0].emission_energy_multiplier = 8.4 if braking else 2.5
	lights[1].emission_energy_multiplier = 5.0 if braking else 1.45
	lights[2].emission_energy_multiplier = 2.6 if braking else 0.36
	lights[3].albedo_color = Color(1, 1, 1, 0.39 if braking else 0.095)
	lights[4].albedo_color = Color(1, 1, 1, 0.34 if braking else 0.056)


static func paint(model: Node3D, color: Color) -> void:
	if model.has_meta(&"finish"):
		var finish: StandardMaterial3D = model.get_meta(&"finish")
		finish.albedo_color = color


static func update_car(model: Node3D, speed: float, dt: float, steer: float, braking: bool) -> void:
	var kind: String = model.get_meta(&"kind", "")
	if model.has_meta(&"brake_lenses"):
		var housing: Node3D = model.get_meta(&"brake_lenses")
		housing.visible = braking
	if kind == "police":
		var previous := float(model.get_meta(&"blink"))
		var timer := fposmod(previous + dt, 0.36)
		model.set_meta(&"blink", timer)
		if previous != 0.0 and (previous < 0.18) == (timer < 0.18):
			return
		var lenses: Array = model.get_meta(&"bar")
		lenses[0].emission_energy_multiplier = 5.0 if timer < 0.18 else 0.05
		lenses[1].emission_energy_multiplier = 5.0 if timer >= 0.18 else 0.05
		return
	if kind != "coupe" and kind != "bike":
		return
	var radius := 0.352 if kind == "coupe" else 0.304
	var angle := fposmod(float(model.get_meta(&"wheel_angle")) - dt * speed / radius, TAU)
	model.set_meta(&"wheel_angle", angle)
	var turn := -0.425 * clampf(steer, -1.0, 1.0)
	for wheel: Node3D in model.get_meta(&"wheels"):
		wheel.rotation = Vector3(angle, turn if wheel.position.z < 0 else 0.0, 0.0)
	if kind == "bike":
		var frame: Node3D = model.get_meta(&"frame")
		frame.rotation.z = -steer * minf(0.32, absf(speed) * 0.026)
	else:
		for joint: Node3D in model.get_meta(&"knuckles"):
			joint.rotation.y = turn
		if braking != model.get_meta(&"braking"):
			_set_brake(model, braking)


static func person(outfit: int = 0) -> Node3D:
	var index := posmod(outfit, OUTFITS)
	var model := _model("person" if index == 0 else "person%d" % index)
	var rig := model.find_child("Skeleton3D", true, false) as Skeleton3D
	var bones := {}
	for i in rig.get_bone_count():
		bones[rig.get_bone_name(i)] = i
	# Resolve the two sets of joint names once, before the walk cycle runs.
	bones.limbs = []
	for side in ["left", "right"]:
		bones.limbs.append({
			"right": side == "right",
			"thigh": bones[side + "Thigh"],
			"shin": bones[side + "Shin"],
			"foot": bones[side + "Foot"],
			"arm": bones[side + "Arm"],
			"forearm": bones[side + "Forearm"]
		})
	model.set_meta(&"rig", rig)
	model.set_meta(&"joints", bones)
	model.set_meta(&"height_scale", rig.get_parent().get_parent().scale.y)
	model.set_meta(&"phase", fposmod(index * 0.318, 1.0))
	walk(model, 0.0, 0.0)
	return model


static func _rotate(rig: Skeleton3D, index: int, x: float, y: float = 0, z: float = 0) -> void:
	var rotation := Basis.from_euler(Vector3(x, y, z), EULER_ORDER_XYZ)
	rig.set_bone_pose_rotation(index, rotation.get_rotation_quaternion())


## Adaptation of the original procedural two-bone foot placement and arm swing.
## Time is absolute simulation time in seconds. Reversing reverses the step phase.
static func walk(model: Node3D, speed: float, time: float) -> void:
	var rig: Skeleton3D = model.get_meta(&"rig")
	var bone: Dictionary = model.get_meta(&"joints")
	var height: float = model.get_meta(&"height_scale")
	var dt := clampf(time - float(model.get_meta(&"walk_time", time)), 0, 0.15)
	model.set_meta(&"walk_time", time)
	var pace := absf(speed) / height
	var weight := clampf(pace / 1.25, 0.0, 1.0)
	var sprint := clampf((pace - 1.75) / 3.0, 0, 1)
	var rate := 0.91 + pace * 0.128
	var phase := fposmod(float(model.get_meta(&"phase")) + dt * rate * signf(speed), 1.0)
	model.set_meta(&"phase", phase)
	var a := phase * TAU
	var breath := sin(time * 2.6) * (1 - weight)
	var stance := lerpf(0.53, 0.31, sprint)
	var stride := minf(0.42, pace * stance / (2.0 * rate))
	var bob := cos(2 * a - TAU * sprint * stance)
	var hips_y := lerpf(0.94, lerpf(0.906 - 0.03 * bob, 0.85 - 0.07 * bob, sprint), weight)
	var cosine := cos(a)
	var sine := sin(a)
	rig.set_bone_pose_position(bone.hips, Vector3(0, hips_y, 0))
	_rotate(rig, bone.hips, 0, -0.066 * weight * cosine)
	_rotate(
		rig,
		bone.chest,
		-0.02 - 0.22 * sprint + 0.011 * breath,
		0.224 * weight * cosine,
		0.043 * weight * sine
	)
	_rotate(
		rig,
		bone.head,
		0.05 + 0.15 * sprint,
		-0.117 * weight * cosine + 0.13 * breath,
		-0.034 * weight * sine
	)
	for limb: Dictionary in bone.limbs:
		var right: bool = limb.right
		var step := fposmod(phase + (0.5 if right else 0.0), 1.0)
		var swing := clampf((step - stance) / (1.0 - stance), 0.0, 1.0)
		var arc := sin(PI * swing)
		var reach := stride * (1 - 2 * step / stance)
		if step >= stance:
			reach = -stride * cos(PI * swing) - arc * (1 - swing) * (0.1 + 0.53 * sprint) * weight
		reach -= 0.114 * sprint
		var toe_off := 0.55 * minf(1, step / stance) * (1 - swing) * sprint
		var pitch := weight * (0.16 * cos(TAU * step) - arc * (0.31 + 0.1 * sprint) - toe_off)
		var lift := 0.103 + arc * (0.064 + sprint * 0.32 * (1 - swing)) * weight
		lift += (0.091 if pitch > 0.0 else -0.219) * sin(pitch)
		var down := hips_y - lift
		var knee := acos(
			clampf((down * down + reach * reach - 0.425 ** 2 - 0.412 ** 2) / (2 * 0.425 * 0.412), -1, 1)
		)
		var thigh := atan2(reach, down) + atan2(0.412 * sin(knee), 0.425 + 0.412 * cos(knee))
		_rotate(rig, limb.thigh, thigh)
		_rotate(rig, limb.shin, -knee)
		_rotate(rig, limb.foot, pitch - thigh + knee)
		var arm := weight * cos(TAU * (step - 0.09 * sprint))
		_rotate(
			rig,
			limb.arm,
			-0.1 - 0.32 * sprint - (0.39 + 0.28 * sprint) * arm,
			0,
			(1 if right else -1) * (0.115 + 0.02 * breath + 0.025 * weight)
		)
		_rotate(rig, limb.forearm, 0.156 + 0.116 * weight + sprint * 0.93 - 0.123 * arm)
