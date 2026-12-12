extends Node3D
## Dhaka shop. The room travels with its parent and has a dedicated camera.
const Actors = preload("res://scripts/actors.gd")
const BANGLA = preload("res://ui/bn.ttf")
const LATIN = preload("res://ui/head.ttf")
const JADE = "09635a"
const DEEP = "093a38"
const OAK = "92583c"
const DARK = "442830"
const IVORY = "ffe4ab"
const GOLD = "dfa662"
const COPPER = "b4683e"
const STEEL = "b9caca"

var _cam: Camera3D
var _keeper: Node3D
var _time := 0.0
var _batches := {}
var _rnd := RandomNumberGenerator.new()
var _font: Font

func _shape(kind:String, pos:Vector3, size:Vector3, ink:String, rotation:Vector3=Vector3.ZERO) -> void:
	if not _batches.has(kind):
		_batches[kind]=[]
	var transform3d := Transform3D(Basis.from_euler(rotation).scaled_local(size),pos)
	_batches[kind].append([transform3d,Color(ink)])

func _box(x:float,y:float,z:float,w:float,h:float,d:float,ink:String) -> void:
	_shape("box",Vector3(x,y,z),Vector3(w,h,d),ink)

func _cyl(x:float,y:float,z:float,r:float,h:float,ink:String,kind:String="round") -> void:
	_shape(kind,Vector3(x,y,z),Vector3(r*2.0,h,r*2.0),ink)

func _bake() -> void:
	for key:String in _batches:
		var data:Array=_batches[key]
		var batch:=MultiMesh.new()
		var mat:=StandardMaterial3D.new()
		mat.vertex_color_use_as_albedo=true
		mat.vertex_color_is_srgb=true
		mat.roughness=.65
		var mesh:PrimitiveMesh
		match key:
			"bulb","ball":
				var s:=SphereMesh.new()
				s.radial_segments=12
				s.rings=7
				mesh=s
			"box","strip","glass":
				mesh=BoxMesh.new()
			_:
				var cyl:=CylinderMesh.new()
				cyl.radial_segments=16
				cyl.height=1
				if key=="cone":
					cyl.top_radius=.18
				if key=="cup":
					cyl.bottom_radius=.38
				mesh=cyl
		if key=="metal" or key=="cone":
			mat.metallic=.58
			mat.roughness=.32
		if key=="bulb" or key=="strip":
			mat.emission_enabled=true
			mat.emission=Color("ffbb6d")
			mat.emission_energy_multiplier=2.45
		if key=="glass":
			mat.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color=Color(1,1,1,.072)
			mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
			mat.roughness=.13
		mesh.material=mat
		batch.transform_format=MultiMesh.TRANSFORM_3D
		batch.use_colors=true
		batch.mesh=mesh
		batch.instance_count=data.size()
		for i in data.size():
			batch.set_instance_transform(i,data[i][0])
			batch.set_instance_color(i,data[i][1])
		var node:=MultiMeshInstance3D.new()
		node.multimesh=batch
		node.name="Interior_"+key
		if key=="glass" or key=="bulb" or key=="strip":
			node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(node)
	_batches.clear()

func _text(words:String, p:Vector3, width:float, max_height:float, ink:String, bn:bool=true) -> void:
	var label:=Label3D.new()
	label.text=words
	label.font=_font if bn else LATIN
	label.font_size=96
	var actual:=label.font.get_string_size(words,HORIZONTAL_ALIGNMENT_LEFT,-1,96)
	label.pixel_size=minf(width/maxf(actual.x,1),max_height/96.0)
	label.outline_size=0
	label.modulate=Color(ink)
	label.position=p
	label.double_sided=false
	label.texture_filter=BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	add_child(label)

func _light(p:Vector3, hue:String, energy:float, radius:float, shadows:bool=false) -> void:
	var lamp:=OmniLight3D.new()
	lamp.light_color=Color(hue)
	lamp.position=p
	lamp.light_energy=energy*(.48 if RenderingServer.get_current_rendering_method()=="gl_compatibility" else .77)
	lamp.light_specular=.34
	lamp.omni_range=radius
	lamp.omni_attenuation=1.22
	lamp.shadow_enabled=shadows
	lamp.light_size=.15
	add_child(lamp)

func _room(title:String) -> void:
	_box(0,-.075,0,8,.13,8,DARK)
	for x in range(-10,10):
		for z in range(-7,10):
			_box(x*.4+.2,-.01,z*.4+.2,.394,.019,.394,"b79b78" if (x+z)%2 else "34483f")
	_box(0,1.84,-2.65,8,3.74,.2,"316b61")
	_box(0,1.84,4.14,8,3.74,.2,"b68859")
	_box(0,3.76,.7,8,.16,7.5,"9b7658")
	for side in [-1,1]:
		_box(3.93*side,1.84,.68,.12,3.74,7,JADE)
		_box(3.85*side,.49,.68,.13,.98,7,OAK)
		_box(3.81*side,1,.68,.13,.06,7,GOLD)
	for i in range(-5,6):
		_box(i*.72,3.62,.68,.09,.16,7,DARK)
		_box(i*.72,1.72,-2.51,.037,3.44,.058,"285547")
	for i in range(-3,4):
		_box(0,3.53,i,8,.13,.14,OAK)
	_box(0,.55,-2.32,7.7,1.08,.44,OAK)
	_box(0,1.12,-2.32,7.78,.07,.58,IVORY)
	# Painted central sign and a chalkboard under it.
	_box(0,2.83,-2.39,3.32,1.04,.19,DARK)
	_box(0,2.83,-2.28,3.21,.94,.04,GOLD)
	_box(0,2.83,-2.25,3.16,.89,.03,"6a1d28")
	_text(title,Vector3(0,2.94,-2.213),2.93,.39,"fff2bd")
	_text("ঢাকা   •   বাংলাদেশ",Vector3(0,2.585,-2.208),2.36,.141,"f5bd76")
	for side in [-1,1]:
		_box(.94*side,2.585,-2.212,.63,.011,.01,GOLD)
		_box(.94*side,1.75,-2.422,.98,1.11,.1,OAK)
		_box(.94*side,1.75,-2.353,.896,1.026,.04,"193534")
		var items:=["চা", "দুধ চা", "লাল চা", "আদা চা"] if side==-1 else ["নাশতা", "সিঙ্গারা", "সমুচা", "মিষ্টি"]
		for i in 4:
			_text(items[i],Vector3(.94*side,2.075-i*.213,-2.317),.775,.14 if i==0 else .118,GOLD if i==0 else IVORY)
		_box(.94*side,1.956,-2.322,.69,.009,.01,GOLD)
	# Wall clock
	_shape("round",Vector3(0,2.068,-2.34),Vector3(.428,.093,.428),GOLD,Vector3(PI/2,0,0))
	_shape("round",Vector3(0,2.068,-2.288),Vector3(.382,.022,.382),IVORY,Vector3(PI/2,0,0))
	_shape("box",Vector3(.034,2.108,-2.26),Vector3(.018,.137,.012),DARK,Vector3(0,0,-.7))
	_shape("box",Vector3(-.065,2.09,-2.26),Vector3(.148,.012,.011),DARK,Vector3(0,0,-.3))

func _shelves(side:int) -> void:
	var x:=side*2.68
	_box(x,2.12,-2.43,1.99,2.35,.195,"382126")
	for edge in [-1,1]:
		_box(x+.987*edge,2.12,-2.225,.075,2.35,.49,OAK)
	var colors:=["cd492d","efc465","156256","529995","d58125","ad243e","839a49"]
	for level in 6:
		var y:=1.035+level*.452
		_box(x,y,-2.205,1.98,.061,.556,OAK)
		_box(x,y,-1.924,1.98,.024,.015,GOLD)
		if level==5 or level==3:
			_shape("strip",Vector3(x,y-.044,-2),Vector3(1.82,.018,.024),IVORY)
		if level==5: continue
		for col in 10:
			var cx:=x+(col-4.5)*.187
			var shade:String=colors[posmod(level*2+side+floori(col/3.0),7)]
			var h:=_rnd.randf_range(.218,.335)
			if (level+side)%3==0:
				_box(cx,y+.034+h*.5,-2.108,.164,h,.175,shade)
				_box(cx,y+.046+h*.5,-2.012,.129,h*.39,.012,IVORY)
				_box(cx,y+.046+h*.5,-2.003,.097,.023,.007,shade)
			elif (level+side)%3==1:
				_cyl(cx,y+.153,-2.131,.075,.24,shade)
				_cyl(cx,y+.283,-2.131,.076,.023,GOLD,"metal")
				_cyl(cx,y+.147,-2.131,.077,.078,IVORY)
			else:
				_cyl(cx,y+.139,-2.118,.061,.205,"274234")
				_cyl(cx,y+.269,-2.118,.06,.057,"274234","cone")
				_cyl(cx,y+.322,-2.118,.026,.065,"274234")
				_cyl(cx,y+.358,-2.118,.03,.017,shade)
				_cyl(cx,y+.148,-2.118,.063,.099,shade)

func _counter() -> void:
	_box(0,.5,-.25,5.55,.98,.88,DEEP)
	for i in range(-22,23):
		_box(i*.123,.514,.207,.106,.86,.048,JADE if i%3 else "12675f")
	for y in [.11,.86]:
		_box(0,y,.246,5.57,.027,.025,GOLD)
	_box(0,.947,-.25,5.7,.102,1.06,OAK)
	_box(0,1.025,-.25,5.73,.065,1.075,"edd6bb")
	for i in range(-16,17):
		_box(i*.171,1.014,.289,.005,.067,.008,"ac8c78")
	_box(0,.57,.244,1.82,.465,.059,GOLD)
	_box(0,.57,.28,1.76,.417,.016,DEEP)
	_text("স্বাগতম",Vector3(0,.57,.301),1.44,.25,IVORY)
	# Glass pastry case and three varieties of local sweets.
	var x:=-1.73
	for j in 3:
		var y:=1.09+j*.255
		_box(x,y,-.269,1.67,.033,.699,"533435")
		_box(x,y,.082,1.67,.02,.015,GOLD)
		for k in 3:
			var px:=x+(k-1)*.542
			_box(px,y+.036,-.242,.493,.041,.478,IVORY)
			for i in 9:
				var color:String=["d48229","d7b97e","964021","e89625","f7c476","ad481e"][posmod(k+j*2,6)]
				_shape("ball",Vector3(px+(i%3-1)*.143,y+.119,-.261+(floori(i/3.0)-1)*.15),Vector3(.144,.109,.14),color)
	for sx in [-1,1]:
		for sz in [-1,1]:
			_box(x+sx*.818,1.478,-.269+sz*.329,.033,.78,.033,COPPER)
	_box(x,1.854,-.269,1.7,.065,.739,DARK)
	_shape("strip",Vector3(x,1.813,-.025),Vector3(1.55,.016,.051),IVORY)
	_shape("glass",Vector3(x,1.47,.086),Vector3(1.606,.74,.014),"aadfea")
	# Brass tea urn, enamel cups and jars.
	_cyl(1.674,1.143,-.254,.275,.171,DARK)
	_cyl(1.674,1.475,-.254,.25,.497,COPPER,"metal")
	for y in [1.238,1.29,1.648,1.71]:
		_cyl(1.674,y,-.254,.26,.021,GOLD,"metal")
	_cyl(1.674,1.78,-.254,.26,.116,GOLD,"cone")
	_cyl(1.674,1.865,-.254,.044,.065,DARK)
	_box(1.674,1.33,.054,.046,.043,.16,STEEL)
	_cyl(1.674,1.335,.121,.028,.112,STEEL,"metal")
	_box(1.674,1.399,.115,.105,.024,.033,DARK)
	for i in 3:
		var cx:=.46+i*.254
		_cyl(cx,1.216,-.351,.114,.314,"ae5f29" if i!=1 else "d59c55")
		_cyl(cx,1.389,-.351,.118,.044,STEEL,"metal")
		_cyl(cx,1.227,-.351,.116,.093,IVORY)
	for i in 5:
		var cx:=.399+i*.207
		_cyl(cx,1.068,.064,.086,.017,IVORY)
		_cyl(cx,1.128,.064,.059,.105,IVORY,"cup")
		_cyl(cx,1.141,.064,.057,.02,JADE)
		_cyl(cx,1.182,.064,.049,.006,"814126")
	for j in 2:
		for i in 6:
			_cyl(2.23+.255*j,1.114+i*.056,-.267,.103,.111,IVORY if j else JADE,"cup")

func _furniture() -> void:
	for side in [-1,1]:
		var x:float=side*2.23
		_cyl(x,.80,1.84,.647,.08,OAK)
		_cyl(x,.744,1.84,.586,.04,DARK)
		_cyl(x,.394,1.84,.083,.748,DEEP)
		_cyl(x,.047,1.84,.33,.093,DEEP)
		_cyl(x-side*.34,.856,1.74,.16,.028,IVORY)
		_cyl(x-side*.34,.955,1.74,.1,.2,JADE,"cup")
		_cyl(x-side*.34,1.056,1.74,.081,.008,"7b3d27")
		for j in [-1,1]:
			_cyl(x+j*.78,.473,1.69,.236,.081,OAK)
			for k in [-1,1]:
				_box(x+j*.78+k*.121,.235,1.69,.057,.442,.068,DARK)
		var lx:float=side*1.58
		_cyl(lx,3.181,.24,.012,.934,DARK)
		_cyl(lx,2.825,.24,.062,.18,GOLD,"metal")
		_cyl(lx,2.699,.24,.266,.231,COPPER,"cone")
		_cyl(lx,2.586,.24,.27,.031,GOLD,"metal")
		_shape("bulb",Vector3(lx,2.571,.24),Vector3(.213,.157,.213),IVORY)
		_light(Vector3(lx,2.44,.24),"ffb56e",2.1,3.89)

func setup(title:String) -> void:
	_rnd.seed=title.hash()
	_font=BANGLA.duplicate()
	_font.fallbacks=[LATIN]
	_room(title)
	_shelves(-1)
	_shelves(1)
	_counter()
	_furniture()
	_bake()
	_keeper=Actors.person(3)
	_keeper.position=Vector3(.018,0,-1.117)
	_keeper.rotation.y=PI
	add_child(_keeper)
	_light(Vector3(.15,2.25,.69),"ffdeaf",2.03,4.96,true)
	_light(Vector3(-1.71,1.565,.4),"ffcc76",.52,1.27)
	_light(Vector3(0,2.9,-1.24),"ffd798",.63,2.98)
	var env:=Environment.new()
	env.background_mode=Environment.BG_COLOR
	env.background_color=Color(DARK)
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("ffddbb")
	env.ambient_light_energy=.34
	env.tonemap_mode=Environment.TONE_MAPPER_ACES
	env.ssao_enabled=true
	env.ssao_radius=.64
	env.ssao_intensity=1.68
	env.glow_enabled=true
	env.glow_strength=.51
	_cam=Camera3D.new()
	_cam.fov=48
	_cam.far=25
	_cam.environment=env
	add_child(_cam)
	_cam.make_current()
	step(0)

func step(dt:float) -> void:
	_time+=dt
	_cam.position=Vector3(.159*sin(_time*.417),1.58+.016*cos(_time*.643),3.33+.065*sin(_time*.339)+.41*exp(-_time*.88))
	_cam.rotation=Vector3(.019+.007*sin(_time*.369),.019*sin(_time*.417),0)
	Actors.walk(_keeper,0.0,_time)
