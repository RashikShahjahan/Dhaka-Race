extends CanvasLayer
## Native Dhaka Drive storefront. Money and health live in the game controller.
signal action(command: String, value: Variant)

const BN := preload("res://ui/bn.ttf")
const LATIN := preload("res://ui/barlow.ttf")
const HEAD := preload("res://ui/head.ttf")
const TITLE := preload("res://ui/drive.ttf")
const INK := Color("#19152d")
const TILE := Color("#39304f")
const ROSE := Color("#ff397e")
const MINT := Color("#59ffcb")
const GOLD := Color("#ffe451")
const LIGHT := Color("#d0c7e2")

# Name, Bengali name, in-game cost, quantity and product category from the source.
const GOODS := {
	"milk-tea": ["Milk tea", "দুধ চা", 20, "1 cup", "drink"],
	"mineral-water": ["Mineral water", "মিনারেল পানি", 20, "500 ml", "drink"],
	"borhani": ["Borhani", "বোরহানি", 80, "1 serving", "drink"],
	"lassi": ["Malai lassi", "মালাই লাচ্ছি", 100, "1 serving", "drink"],
	"egg": ["Egg omelette", "ডিমের অমলেট", 40, "1 serving", "snack"],
	"paratha": ["Plain paratha", "পরোটা", 50, "2 pieces", "snack"],
	"singara": ["Chicken shingara", "চিকেন শিঙাড়া", 70, "Base portion", "snack"],
	"firni": ["Firni", "ফিরনি", 70, "1 serving", "snack"],
	"naru": ["Coconut naru", "নারকেলের নাড়ু", 120, "10 pieces", "snack"],
	"bakarkhani": ["Sweet bakarkhani", "মিষ্টি বাকরখানি", 150, "5 pieces", "snack"],
	"egg-rice": ["Egg fried rice", "ডিম দিয়ে ভাত ভাজি", 115, "1 serving", "meal"],
	"morog-polao": ["Morog polao", "মোরগ পোলাও", 200, "1 order", "meal"],
	"chuijhal": ["Beef chui jhal with polao", "চুইঝাল গরুর মাংস ও পোলাও", 270, "1 serving", "meal"],
	"kacchi": ["Basmati kacchi biryani", "বাসমতি কাচ্চি বিরিয়ানি", 330, "1 serving", "meal"],
	"tehari": ["Mutton tehari with borhani", "খাসির তেহারি ও বোরহানি", 330, "1 serving", "meal"],
	"rezala-polao":
	["Polao, beef rezala and borhani", "পোলাও, গরুর রেজালা ও বোরহানি", 330, "1 serving", "meal"],
	"budget-room": ["Budget room", "সাশ্রয়ী কক্ষ", 1581, "1 night, fees included", "sleep"],
	"deluxe-room": ["AC deluxe double", "শীতাতপনিয়ন্ত্রিত ডিলাক্স ডাবল", 6000, "1 room, 1 night", "sleep"],
	"suite": ["AC deluxe double suite", "শীতাতপনিয়ন্ত্রিত ডিলাক্স স্যুট", 7000, "1 suite, 1 night", "sleep"],
	"water": ["Mum Water", "মাম পানি", 12, "500 ml", "drink"],
	"dalmoth": ["Bombay Sweets Dalmoth", "বোম্বে সুইটস ডালমোঠ", 100, "300 g", "food"],
	"mug": ["Ceramic Coffee Mug", "সিরামিকের কফি মগ", 450, "350 ml mug", "gifts"],
	"tee": ["Yellow Regular Fit Solid T-Shirt", "ইয়েলো একরঙা টি-শার্ট", 995, "1 shirt", "apparel"],
	"notebook": ["Fresh English Exercise Books", "ফ্রেশ ইংরেজি খাতা", 420, "12 × 84 pages", "books"],
	"pen": ["Matador Orbit Blue Pens", "ম্যাটাডোর অরবিট নীল কলম", 60, "12 pens", "books"],
	"himu": ["Himu by Humayun Ahmed", "হিমু, হুমায়ূন আহমেদ", 211, "1 hardcover", "books"],
	"cable": ["XO NB282 USB to Type-C Cable", "এক্সও ইউএসবি টু টাইপ সি কেবল", 240, "1 m", "electronics"],
	"charger":
	["XO L37 Charger with Type-C Cable", "এক্সও চার্জার ও টাইপ সি কেবল", 280, "1 set", "electronics"],
	"mango": ["PRAN Frooto Mango", "প্রাণ ফ্রুটো আমের পানীয়", 22, "250 ml", "drink"],
	"clemon": ["Clemon", "ক্লেমন", 18, "250 ml", "drink"],
	"cake": ["Kazi Farms Sliced Fruit Cake", "কাজী ফার্মস ফ্রুট কেক", 29, "65 g", "food"],
	"chanachur": ["Funtastic Classic Chanachur", "ফানটাস্টিক ক্লাসিক চানাচুর", 46, "150 g", "food"],
	"chocolate": ["Cadbury 5 Star Chocolate Bar", "ক্যাডবেরি ফাইভ স্টার চকলেট", 30, "24 g", "food"],
	"familycake": ["All Time Family Chocolate Cake", "অল টাইম ফ্যামিলি চকলেট কেক", 121, "220 g", "food"],
	"chips": ["Mister Potato Original Crisps", "মিস্টার পটেটো অরিজিনাল চিপস", 425, "100 g", "food"],
	"toast": ["Akij Daily Sweet Toast", "আকিজ ডেইলি মিষ্টি টোস্ট", 49, "180 g", "food"],
	"biscuits": ["Akij Daily Butter Cookies", "আকিজ ডেইলি বাটার কুকিজ", 99, "300 g", "food"],
	"chira": ["GQ Spicy Chira Badam", "জিকিউ ঝাল চিড়া বাদাম", 49, "5 × 30 g", "food"],
	"roses": ["Red Rose Stand Bouquet", "লাল গোলাপের তোড়া", 2250, "40 roses", "flowers"],
	"lilies": ["Pink Lily and Rose Bouquet", "গোলাপি লিলি ও গোলাপের তোড়া", 2200, "1 bouquet", "flowers"],
	"moyurakkhi": ["Moyurakkhi by Humayun Ahmed", "ময়ূরাক্ষী, হুমায়ূন আহমেদ", 180, "1 hardcover", "books"],
	"rice": ["Savory Aromatic Chinigura Rice", "সেভরি সুগন্ধি চিনিগুঁড়া চাল", 175, "1 kg", "other"],
	"pickle": ["Tuktak Chalta Pickle", "টুকটাক চালতার আচার", 260, "200 g", "food"],
	"batteries":
	[
		"Maxell AA Alkaline Batteries",
		"ম্যাক্সেল ডাবল এ অ্যালকালাইন ব্যাটারি",
		220,
		"2 batteries",
		"electronics"
	],
	"crackers": ["Funtastic Potato Crackers", "ফানটাস্টিক পটেটো ক্র্যাকার্স", 9, "13 g", "food"],
	"shirt": ["Yellow Regular Fit Casual Shirt", "ইয়েলো ক্যাজুয়াল শার্ট", 1795, "1 shirt", "apparel"],
	"handwriting": ["English Handwriting Workbook", "ইংরেজি হাতের লেখার খাতা", 59, "1 workbook", "books"],
	"milk": ["Aarong Dairy UHT Milk", "আড়ং ডেইরি ইউএইচটি দুধ", 29, "200 ml", "drink"],
	"sandals": ["Bata Ethan 2.0 Sandals", "বাটা ইথান স্যান্ডেল", 1499, "1 pair", "apparel"],
	"lipbalm": ["Nivea Original Care Lip Balm", "নিভিয়া অরিজিনাল কেয়ার লিপ বাম", 280, "4.8 g", "other"],
	"puzzlecube": ["QYTOYS 3×3 Speed Cube", "কিউওয়াই টয়স পাজল কিউব", 222, "1 cube, 5.6 cm", "gifts"],
	"tapemeasure": ["INGCO HSMT08316 Measuring Tape", "ইংকো মাপার ফিতা", 200, "3 m", "other"],
	"wristwatch": ["Curren 8359 Quartz Watch", "কারেন কোয়ার্টজ হাতঘড়ি", 1579, "1 watch", "other"],
	"saree":
	["Yellow Printed Cotton Saree", "ইয়েলো ছাপা সুতির শাড়ি", 4795, "1 saree + blouse piece", "apparel"],
	"apples": ["Green Apples", "সবুজ আপেল", 490, "1 kg", "food"],
	"backpack": ["Red Canvas Backpack", "লাল ক্যানভাসের ব্যাকপ্যাক", 1675, "1 bag", "other"],
	"tennisballs": ["Cricket Tennis Balls", "ক্রিকেট খেলার টেনিস বল", 159, "3 balls", "other"],
	"greypaint": ["Light Grey Spray Paint", "হালকা ধূসর স্প্রে পেইন্ট", 250, "400 ml", "other"],
	"earrings": ["Green Crystal Earrings", "সবুজ ক্রিস্টালের কানের দুল", 229, "1 set", "gifts"],
	"broiler": ["Broiler Chicken, Skin On", "চামড়াসহ ব্রয়লার মুরগি", 210, "1 kg", "other"],
	"bananas": ["Shobri Bananas", "সবরি কলা", 130, "12 bananas", "food"],
	"repair": ["Vehicle repair", "গাড়ি মেরামত", 300, "Full service", "repair"],
}
const SPECIALTIES := {
	"FULER MELA": ["roses", "lilies"],
	"PHULBAGAN": ["lilies", "roses"],
	"JAMUNA TELECOM": ["charger", "cable", "batteries"],
	"TAJ ELECTRONICS": ["cable", "charger", "batteries"],
	"SURER BHUBON": ["batteries", "cable", "charger"],
	"TAJA FRUIT": ["bananas", "apples", "mango"],
	"SONAR BANGLA JEWELLERS": ["earrings", "wristwatch"],
	"RUPOSHI BANGLA": ["saree", "shirt", "tee"],
	"PADMA TEXTILES": ["shirt", "tee", "saree"],
	"MAYA KUTIR": ["mug", "puzzlecube", "earrings"],
	"MADHUMITA SWEETS": ["firni", "naru", "bakarkhani", "lassi", "milk-tea"],
	"MISHTI GHOR": ["naru", "firni", "lassi", "milk-tea"],
	"BONOLOTA BAKERY": ["bakarkhani", "paratha", "singara", "egg", "milk-tea"],
	"CHA GHOR": ["milk-tea", "paratha", "singara", "egg", "firni", "borhani", "lassi", "mineral-water"],
	"SHITAL TEA HOUSE": ["milk-tea", "singara", "paratha", "egg", "borhani", "lassi", "bakarkhani"],
}
const COUNTERS := {
	"hotel": ["budget-room", "deluxe-room", "suite"],
	"books": ["himu", "moyurakkhi", "notebook", "pen", "handwriting"],
	"salon": ["lipbalm", "water"],
	"garage": ["repair"],
	"gallery": ["mug", "notebook", "pen", "water"],
	"museum": ["notebook", "pen", "mug", "water"],
	"visitor": ["water", "notebook", "pen"],
	"transit": ["water", "mango", "cake", "crackers", "chanachur"],
	"bank": ["pen", "notebook", "water"],
	"cinema": ["clemon", "chips", "mango", "chocolate", "crackers", "water"],
}
const RECOVERY := {
	"drink": [1, "sip"],
	"snack": [3, "bite"],
	"meal": [8, "bite"],
	"food": [2, "bite"],
	"sleep": [24, "entry"],
	"repair": [100, "chime"]
}

var _font: FontVariation
var _panel: PanelContainer
var _wallet: Label
var _status: Label
var _notice: Label
var _scroll: ScrollContainer
var _cards: Array[Button] = []
var _buy: Button
var _list: Array
var _selected := 0
var _balance := 0
var _health := 100.0
var _message := ""


func _stock(kind: String, title: String) -> Array:
	if SPECIALTIES.has(title):
		return SPECIALTIES[title].duplicate()
	if COUNTERS.has(kind):
		return COUNTERS[kind].duplicate()
	var items: Array = []
	if kind == "tea":
		if title == "SHAHI BIRYANI":
			items = ["kacchi", "tehari", "morog-polao"]
		elif title in ["MATIR HARI", "RAJDHANI RESTAURANT"]:
			items = ["morog-polao", "egg-rice", "chuijhal"]
		for key in GOODS:
			if key == "budget-room":
				break
			if key not in items:
				items.append(key)
	elif kind == "market":
		items = GOODS.keys().slice(GOODS.keys().find("water"), GOODS.keys().find("repair"))
	else:
		items = [
			"water",
			"dalmoth",
			"cake",
			"mango",
			"chanachur",
			"clemon",
			"chocolate",
			"familycake",
			"chips",
			"toast",
			"biscuits",
			"chira",
			"crackers",
			"milk",
			"rice",
			"pickle",
			"mug",
			"bananas"
		]
	return items


func item() -> Dictionary:
	var key: String = _list[_selected]
	var data: Array = GOODS[key]
	var group: String = data[4]
	var recovery: Array = RECOVERY.get(group, [0, "cup"])
	return {
		"id": key,
		"name": data[0],
		"bn": data[1],
		"cost": data[2],
		"unit": data[3],
		"group": group,
		"heal": recovery[0],
		"sound": recovery[1]
	}


func _money(n: int) -> String:
	var s := str(n)
	for i in range(s.length() - 3, 0, -3):
		s = s.insert(i, ",")
	return "৳" + s


func _box(color: Color, radius := 6) -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = color
	box.set_corner_radius_all(radius)
	return box


func _text(parent: Control, text: String, size: int, ink: Color, font: Font = null) -> Label:
	var label := Label.new()
	parent.add_child(label)
	label.add_theme_font_override("font", font if font else _font)
	label.add_theme_font_size_override("font_size", size)
	label.add_theme_color_override("font_color", ink)
	label.text = text
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	return label


func _row(parent: Control, height: int) -> HBoxContainer:
	var row := HBoxContainer.new()
	parent.add_child(row)
	row.custom_minimum_size.y = height
	row.add_theme_constant_override("separation", 8)
	return row


func _button(parent: Control, label: String, command: String, color: Color) -> Button:
	var button := Button.new()
	parent.add_child(button)
	button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	button.text = label
	button.focus_mode = Control.FOCUS_NONE
	button.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	button.add_theme_font_override("font", _font)
	button.add_theme_font_size_override("font_size", 16)
	button.add_theme_stylebox_override("normal", _box(color))
	button.add_theme_stylebox_override("hover", _box(color.lightened(0.16)))
	button.add_theme_stylebox_override("pressed", _box(color.darkened(0.14)))
	button.add_theme_stylebox_override("disabled", _box(TILE.darkened(0.22)))
	button.add_theme_color_override("font_color", Color.WHITE)
	button.pressed.connect(func(): action.emit(command, item() if command == "buy" else null))
	return button


func _add_card(stack: VBoxContainer, index: int) -> void:
	var data: Array = GOODS[_list[index]]
	var b := Button.new()
	stack.add_child(b)
	_cards.append(b)
	b.custom_minimum_size.y = 60
	b.focus_mode = Control.FOCUS_NONE
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.add_theme_stylebox_override("normal", _box(Color("#ffffff0f")))
	b.add_theme_stylebox_override("hover", _box(TILE.lightened(0.10)))
	b.add_theme_stylebox_override("pressed", _box(TILE))
	b.pressed.connect(_select.bind(index))
	b.tooltip_text = data[0] + "  ·  " + data[3]
	var row := _row(b, 0)
	row.mouse_filter = Control.MOUSE_FILTER_IGNORE
	row.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	row.offset_left = 15
	row.offset_right = -12
	var names := VBoxContainer.new()
	row.add_child(names)
	names.mouse_filter = Control.MOUSE_FILTER_IGNORE
	names.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	names.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	names.add_theme_constant_override("separation", 1)
	var entry := _text(names, data[0], 16, Color.WHITE)
	entry.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	var bn := _text(names, data[1], 13, LIGHT)
	bn.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	_text(row, _money(data[2]), 18, GOLD)


func setup(gate: Dictionary) -> void:
	layer = 35
	process_mode = Node.PROCESS_MODE_ALWAYS
	_font = FontVariation.new()
	_font.base_font = LATIN
	_font.fallbacks = [BN]
	var title := str(gate.get("en", "Dhaka")).to_upper()
	var kind := str(gate.get("type", "store"))
	_list = _stock(kind, title)
	_panel = PanelContainer.new()
	add_child(_panel)
	_panel.custom_minimum_size.x = 409
	var panel_style := _box(Color("#211934f9"), 10)
	panel_style.set_content_margin_all(20)
	panel_style.border_width_top = 5
	panel_style.border_color = ROSE
	panel_style.shadow_color = Color(0.08, 0.03, 0.12, 0.48)
	panel_style.shadow_size = 16
	_panel.add_theme_stylebox_override("panel", panel_style)
	var stack := VBoxContainer.new()
	_panel.add_child(stack)
	stack.add_theme_constant_override("separation", 9)
	var heading := _text(stack, title, 30, Color.WHITE, TITLE)
	heading.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	var wallet := _row(stack, 26)
	_wallet = _text(wallet, "", 20, MINT)
	_wallet.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_status = _text(wallet, "", 15, LIGHT)
	var caption: String = (
		{
			"hotel": "ROOMS",
			"tea": "MENU",
			"garage": "SERVICE",
			"books": "BOOKS & STATIONERY",
			"cinema": "SNACK BAR",
			"museum": "GIFT SHOP",
			"gallery": "GIFT SHOP",
			"transit": "TRAVEL SNACKS",
			"store": "SHOP",
			"market": "MARKET"
		}
		. get(kind, "COUNTER")
	)
	var heading_row := _row(stack, 24)
	var section := _text(heading_row, caption, 18, GOLD, HEAD)
	section.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	if _list.size() > 1:
		_text(heading_row, "Arrow keys to browse", 13, LIGHT)
	_scroll = ScrollContainer.new()
	stack.add_child(_scroll)
	_scroll.custom_minimum_size.y = mini(4, _list.size()) * 66 - 6
	_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	var goods := VBoxContainer.new()
	_scroll.add_child(goods)
	goods.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	goods.add_theme_constant_override("separation", 6)
	for index in _list.size():
		_add_card(goods, index)
	_notice = _text(stack, "", 15, MINT)
	_notice.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	_notice.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_notice.custom_minimum_size.y = 25
	_buy = _button(stack, "", "buy", ROSE)
	_buy.custom_minimum_size.y = 45
	var actions := _row(stack, 39)
	_button(actions, "F    Talk", "talk", TILE)
	_button(actions, "G    Leave", "leave", TILE)
	_panel.resized.connect(_layout)
	get_viewport().size_changed.connect(_layout)
	_select(0)
	refresh(0, 100.0, "")
	_layout()


func _layout() -> void:
	var screen := get_viewport().get_visible_rect().size
	_panel.position = Vector2(screen.x * 0.96 - _panel.size.x, (screen.y - _panel.size.y) * 0.50).round()


func _select(index: int) -> void:
	_cards[_selected].add_theme_stylebox_override("normal", _box(Color("#ffffff0f")))
	_cards[_selected].add_theme_stylebox_override("hover", _box(TILE.lightened(0.10)))
	_selected = index
	var active := _box(Color("#473952"))
	active.border_width_left = 4
	active.border_color = GOLD
	_cards[index].add_theme_stylebox_override("normal", active)
	_cards[index].add_theme_stylebox_override("hover", active)
	_scroll.ensure_control_visible(_cards[index])
	_message = ""
	_update_item()


func refresh(money: int, health: float, toast: String) -> void:
	if money == _balance and is_equal_approx(health, _health) and toast == _message and _wallet.text != "":
		return
	_balance = money
	_health = health
	_message = toast
	_wallet.text = _money(money)
	_status.text = "Health   %d%%" % roundi(health)
	_update_item()


func _update_item() -> void:
	var selected := item()
	var price: int = selected.cost
	var details: String = selected.unit
	if selected.group == "sleep":
		details = "8 hours of rest"
	if selected.heal > 0 and selected.group != "repair":
		details += "   ·   +%d health" % selected.heal
	_buy.disabled = _balance < price or (selected.group == "repair" and _health >= 100.0)
	var verb := "Buy for bag"
	if selected.group == "repair":
		verb = "Repair" if _health < 100.0 else "Full health"
	elif selected.group == "sleep":
		verb = "Book room"
	_buy.text = "B    %s   ·   %s" % [verb, _money(price)]
	if price > _balance:
		details = "Need %s more" % _money(price - _balance)
	_notice.text = _message if _message else details


func _unhandled_key_input(event: InputEvent) -> void:
	if not visible or not event is InputEventKey or not event.is_pressed() or _list.size() < 2:
		return
	match event.keycode:
		KEY_UP, KEY_LEFT:
			_select(posmod(_selected - 1, _list.size()))
		KEY_DOWN, KEY_RIGHT:
			_select((_selected + 1) % _list.size())
		KEY_PAGEUP:
			_select(maxi(_selected - 4, 0))
		KEY_PAGEDOWN:
			_select(mini(_selected + 4, _list.size() - 1))
		_:
			return
	get_viewport().set_input_as_handled()
