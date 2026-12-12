extends CanvasLayer
## Bengali street conversations. Two questions unlock each original story.
signal closed
signal delivery_requested(person: String, place: Dictionary, pay: int)

const BN := preload("res://ui/bn.ttf")
const LATIN := preload("res://ui/barlow.ttf")
const HEAD := preload("res://ui/head.ttf")
const INK := Color("#19152d")
const ROSE := Color("#ff397e")
const MINT := Color("#59ffcb")
const GOLD := Color("#ffe451")
const SHOPS := [
	"bank",
	"cinema",
	"salon",
	"market",
	"transit",
	"museum",
	"visitor",
	"tea",
	"store",
	"books",
	"gallery",
	"hotel",
	"garage"
]

var speaker_name := ""
var _offer: Dictionary = {}
var _reviewing := false
var _brief: Label
var _audio
var _font: FontVariation
var _bank: Dictionary
var _rng := RandomNumberGenerator.new()
var _context := ""
var _voice := 0
var _pitch := 1.0
var _story: Array
var _page := 0
var _done := false
var _words: Label
var _replies: Array[Label] = []
var _panel: PanelContainer
var _meter: Control
var _meter_moving := false
var _clock := 0.0


func start(audio, context: String, serial := -1, offer: Dictionary = {}) -> void:
	layer = 45
	process_mode = Node.PROCESS_MODE_ALWAYS
	_font = FontVariation.new()
	_font.base_font = LATIN
	_font.fallbacks = [BN]
	_audio = audio
	_bank = audio.conversations
	_context = context
	var place = offer.get("place")
	if place is Dictionary and not str(place.get("name", "")).is_empty() and int(offer.get("pay", 0)) > 0:
		_offer = offer
	if serial < 0:
		_rng.randomize()
		_voice = _rng.randi_range(0, 1)
	else:
		_rng.seed = serial
		# The source's eleven street outfits alternate between two voice sets.
		_voice = 1 - posmod(serial - 1, 11) % 2
	var names: Array = _bank.names[_voice]
	speaker_name = names[_rng.randi_range(0, names.size() - 1)]
	_pitch = _rng.randf_range(0.97, 1.036)
	_build(speaker_name)
	_next_story()
	_panel.resized.connect(_layout)
	_panel.minimum_size_changed.connect(_panel.reset_size)
	get_viewport().size_changed.connect(_layout)
	_layout()


func _next_story() -> void:
	var groups: Dictionary = _bank.groups
	var pool: Array
	if _context in SHOPS:
		pool = groups[_context]
	elif groups.has(_context) and (_story.is_empty() or _rng.randf() < 0.35):
		pool = groups[_context]
	else:
		# General street encounters use the city, district and personal anecdotes.
		pool = range(53)
	var pick := _rng.randi_range(0, pool.size() - 1)
	var next: Array = _bank.stories[int(pool[pick])]
	if next == _story:
		if pool.size() > 1:
			next = _bank.stories[int(pool[(pick + 1) % pool.size()])]
		else:
			next = _bank.stories[_rng.randi_range(10, 21)]
	_story = next
	_page = 0
	_show_line()


func _can_deliver() -> bool:
	return not _offer.is_empty() and _page >= 2


func _show_line() -> void:
	_reviewing = false
	_brief.hide()
	_words.text = _story[_page]
	_replies[0].text = _story[_page + 1] if _page < 4 else "আরেকটা কথা জিজ্ঞেস করি?"
	_replies[1].text = "আরেকটা কথা জিজ্ঞেস করি?" if _page < 4 else "আরেকবার বলবেন?"
	if _can_deliver():
		_replies[1].text = "কিছু পৌঁছে দিতে হবে?   ·   Parcel delivery"
	_replies[2].text = "আচ্ছা, আসি।"
	_replay()


func _show_offer() -> void:
	_reviewing = true
	# Keep the spoken caption separate so saved chats can replay it verbatim.
	_words.text = (
		"একটা পার্সেল পাঠাতে চাই। একটু পৌঁছে দেবেন?"
		if _voice == 1
		else "ওদিকে গেলে একটা জিনিস পৌঁছে দিতে পারবেন? ভাড়া দিয়ে দেব।"
	)
	_brief.text = "%s\n%s    ·    +৳%d" % [_story[5], _offer.place.name, _offer.pay]
	_brief.show()
	_replies[0].text = "আমি পৌঁছে দেব   ·   Accept delivery"
	_replies[1].text = "আরেকটা কথা জিজ্ঞেস করি?   ·   Back"
	_replies[2].text = "আচ্ছা, আসি।"
	_replay()


func _replay() -> void:
	_audio.speak(_words.text, _voice, _pitch)


func answer(index: int) -> void:
	if _done:
		return
	if index in [0, 3] or (_reviewing and index == 1):
		_done = true
		_audio.stop_speech()
		hide()
		if _reviewing and index == 1:
			delivery_requested.emit(speaker_name, _offer.place, int(_offer.pay))
		closed.emit()
		queue_free()
		return
	match index:
		1:
			if _page == 4:
				_next_story()
			else:
				_page += 2
				_show_line()
		2:
			if _reviewing:
				_show_line()
			elif _can_deliver():
				_show_offer()
			elif _page < 4:
				_next_story()
			else:
				_replay()


func _box(color: Color, radius: int) -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = color
	box.set_corner_radius_all(radius)
	return box


func _label(parent: Control, font: Font, text: String, pixels: int, color: Color) -> Label:
	var label := Label.new()
	label.add_theme_font_override("font", _font if font == BN else font)
	label.add_theme_font_size_override("font_size", pixels)
	label.add_theme_color_override("font_color", color)
	label.text = text
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(label)
	return label


func _button(parent: Control, text: String, callback: Callable) -> Button:
	var b := Button.new()
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.text = text
	b.add_theme_font_override("font", LATIN)
	b.add_theme_font_size_override("font_size", 14)
	b.add_theme_stylebox_override("normal", _box(Color("#ffffff10"), 6))
	b.add_theme_stylebox_override("hover", _box(Color("#ffffff28"), 6))
	b.add_theme_stylebox_override("pressed", _box(Color("#ff397e66"), 6))
	b.pressed.connect(callback)
	parent.add_child(b)
	return b


func _choice(parent: Control, index: int) -> void:
	var row := _button(parent, "", answer.bind(index))
	row.size = Vector2(508, 48)
	var tint := MINT if index == 3 else GOLD
	var chip := Panel.new()
	chip.add_theme_stylebox_override("panel", _box(tint, 4))
	chip.mouse_filter = Control.MOUSE_FILTER_IGNORE
	row.add_child(chip)
	chip.set_anchors_preset(Control.PRESET_CENTER_LEFT)
	chip.offset_left = 14
	chip.offset_right = 40
	chip.offset_top = -13
	chip.offset_bottom = 13
	var key := _label(chip, HEAD, str(index), 19, INK)
	key.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	key.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	key.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var text := _label(row, BN, "", 17, MINT if index == 3 else Color.WHITE)
	text.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	text.offset_left = 55
	text.offset_right = -14
	text.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	text.minimum_size_changed.connect(
		func(): row.custom_minimum_size.y = maxf(48, text.get_minimum_size().y + 12)
	)
	row.custom_minimum_size.y = 48
	_replies.append(text)


func _build(speaker: String) -> void:
	var shade := TextureRect.new()
	add_child(shade)
	shade.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	shade.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	var gradient := GradientTexture2D.new()
	gradient.gradient = Gradient.new()
	gradient.gradient.colors = PackedColorArray(
		[Color(0.10, 0.06, 0.18, 0.04), Color(0.10, 0.06, 0.18, 0.74)]
	)
	gradient.fill_from = Vector2(0.18, 0.35)
	gradient.fill_to = Vector2(0.98, 0.62)
	shade.texture = gradient
	_panel = PanelContainer.new()
	_panel.custom_minimum_size.x = 560
	add_child(_panel)
	var surface := _box(Color("#241b39fa"), 9)
	surface.border_color = ROSE
	surface.border_width_top = 5
	surface.shadow_color = Color(0.04, 0.015, 0.08, 0.39)
	surface.shadow_size = 20
	surface.set_content_margin_all(26)
	_panel.add_theme_stylebox_override("panel", surface)
	var stack := VBoxContainer.new()
	stack.add_theme_constant_override("separation", 9)
	_panel.add_child(stack)

	var head := HBoxContainer.new()
	head.add_theme_constant_override("separation", 10)
	stack.add_child(head)
	var names := VBoxContainer.new()
	names.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(names)
	var place := "DHAKA" if _context in ["", "street"] else _context.to_upper()
	_label(names, HEAD, place, 18, MINT)
	_label(names, BN, speaker, 32, Color.WHITE)
	var replay := _button(head, "       Replay", _replay)
	replay.tooltip_text = "আবার শুনুন"
	replay.custom_minimum_size = Vector2(92, 36)
	replay.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	_meter = Control.new()
	replay.add_child(_meter)
	_meter.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_meter.draw.connect(_draw_meter)
	var close := _button(head, "Esc", answer.bind(0))
	close.custom_minimum_size = Vector2(44, 36)
	close.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	_words = _label(stack, BN, "", 20, Color.WHITE)
	_words.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_words.add_theme_constant_override("line_spacing", 4)
	_words.size.x = 508
	_words.custom_minimum_size.y = 64
	_brief = _label(stack, BN, "", 18, GOLD)
	_brief.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_brief.size.x = 508
	_brief.hide()
	stack.add_child(HSeparator.new())
	for i in range(1, 4):
		_choice(stack, i)


func _layout() -> void:
	var s := get_viewport().get_visible_rect().size
	_panel.position = Vector2(s.x * 0.95 - _panel.size.x, (s.y - _panel.size.y) * 0.55).round()


func _process(dt: float) -> void:
	_clock += dt
	var speaking: bool = _audio.speaking()
	if _meter and (speaking or _meter_moving):
		_meter.queue_redraw()
	_meter_moving = speaking


func _draw_meter() -> void:
	for j in 5:
		var h := 2.0 + (1.0 - absf(j - 2.0) * 0.35) * 5.0
		if _audio.speaking():
			h *= 1.0 + 0.45 * sin(19.0 * _clock + j * 1.7)
		_meter.draw_line(Vector2(11 + 4 * j, 18 - h), Vector2(11 + 4 * j, 18 + h), MINT, 2.0)
