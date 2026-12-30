extends CanvasLayer
## What PES's menu pages here have in common: its films (PesMenu) on a stage of 1920 x 1080, its fonts, colours, texts and sounds, rows of choices, the
## pad's buttons at the foot, keys and mouse. docs/re/pes-re-prematch-menu.md 2.
## Keys: arrows, Enter, Escape or Backspace, and what a controller has for them. The mouse points and clicks, the right button returns.

signal sounded(cue: String)  # one of PES's menu sounds

const LAYER := 95  # above the match's curtain
const UPPER_LAYER := 96  # above the page it was opened from
const STAGE := Vector2(1920, 1080)
const FILM_HZ := 60.0
const PES := 0        # PES's numbers of its fonts
const MATCH_BOLD := 21
const ICONS := -1     # PesHud's for the coloured pictures among the letters
const FONTS := {PES: "common/menu/font/pes_fnt.bin", MATCH_BOLD: "common/menu/font/matchBold_fnt.bin", ICONS: "common/menu/font/ext_fnt.bin"}
const FOLDER := "common/menu/%s.bin"
const TEXTURES: PackedStringArray = ["system/cmnTexture", "system/cmnTexturePes", "system/cmnPlate", "system/systemBgAnime_0_tex"]
const PLATES := "system/cmnPlate"
const MATCH_BACKGROUND := "system/systemBg_tex/systemBgMlFavoritePlayers"  # by PES's pictures of the match menu and of the page while a match loads
const PARTS := "system/cmnPartsPrimitive"
const COMPOSITE := "system/cmnPartsComposite"
const LEFT := 0
const CENTRE := 1
const RIGHT := 2

# PES's colour table (0x1434C08D0, r g b a) and which of it the menus take; INF: read off its pictures, which these match.
const COLOURS := 0x1434C08D0
const COLOUR_COUNT := 0x50
const DARK := 0x00
const WHITE := 0x01
const CHOSEN := 0x4A

const TEXT_CONFIRM := 0x6C0023
const TEXT_RETURN := 0x6C0029
const PAD_CONFIRM := "\uE001"
const PAD_RETURN := "\uE000"
const KEYS_OF_PAD := {JOY_BUTTON_DPAD_UP: KEY_UP, JOY_BUTTON_DPAD_DOWN: KEY_DOWN, JOY_BUTTON_DPAD_LEFT: KEY_LEFT, JOY_BUTTON_DPAD_RIGHT: KEY_RIGHT,
		JOY_BUTTON_A: KEY_ENTER, JOY_BUTTON_B: KEY_ESCAPE}  # PES's buttons, by what they do here
const PAD_LEFT := "\uE006"  # of the pad's shoulders
const PAD_RIGHT := "\uE004"

# By name in SE_System.acb. Which belongs to what: from the callers of 0x140E51290 (it asks for one by its row in the names from 0x1427B6660): the pad's
# buttons and shoulders 0x140E3C810, a choice left and right 0x140E3EAA0, the game plan's other formation 0x14090F960.
const SOUND_MOVE := "SE_SYS_CURSOR"
const SOUND_VALUE := "SE_SYS_VALUE_CHANGE"
const SOUND_PAGE := "SE_SYS_PAGE_CHANGE"
const SOUND_TRIGGERS := "SE_SYS_L2R2"
const SOUND_FORMATION := "SE_SYS_CHANGE_FORMATION"
const SOUND_CONFIRM := "SE_SYS_DECIDE"
const SOUND_ERROR := "SE_SYS_ERROR"
const SOUND_RETURN := "SE_SYS_CANCEL"

const HELP_WIDTH := 1350.0  # the help box without its margins
const HELP_TEXT_MOVED := Vector2(-12, 0)  # where PES 2021's picture of the match settings has the help text
const SELECTOR_WIDENED := Vector2(257, 0)  # cmnSelector is 400 wide, its place in a row 657

const BLOCKS := Vector2i(512, 12)
const BLOCK_GAP := 3
const BLOCK_ROWS := Vector2i(3, 6)  # from, how many
const BLOCK_EMPTY := Color8(82, 82, 82)

var _lists := PesMatchLists.new()
var _menu := PesMenu.new()
var _canvas := Node2D.new()
var _colours: Array[Color] = []
var _frames := 0.0
var _gauges := {}  # textures by [at, most]
var _footer: Array[Array] = []  # from, to (stage), what a click there does
var _aside := false  # another page stands in its place

func _open_films(library: PesLibrary) -> Error:
	layer = LAYER
	visible = false
	var err := _lists.open(library)
	if err != OK:
		return err
	for word: int in _lists.words(COLOURS, COLOUR_COUNT):
		_colours.append(Color8(word & 0xFF, word >> 8 & 0xFF, word >> 16 & 0xFF, word >> 24 & 0xFF))
	_menu.open(library)
	for number: int in FONTS:
		if err == OK:
			err = _menu.add_font(number, FONTS[number])
	for textures in TEXTURES:
		if err == OK:
			err = _menu.add_textures(FOLDER % textures)
	_canvas.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	add_child(_canvas)
	return err

## Out of the way of another page, and back when that is left.
func step_aside() -> void:
	_aside = true
	visible = false

func come_back() -> void:
	visible = visible or _aside
	_aside = false

func is_up() -> bool:
	return visible or _aside

func _process(delta: float) -> void:
	if not visible:
		return
	_frames = minf(_frames + delta * FILM_HZ, FILM_HZ)
	while _frames >= 1.0:
		_frames -= 1.0
		_menu.advance(1)
		_tick()
	_menu.draw_menu(_canvas.get_canvas_item(), _stage())

# --- what a page does

func _tick() -> void:  # each of PES's 60 pictures a second
	pass

func _move(_across: int, _down: int) -> void:
	pass

func _confirm() -> void:
	pass

func _return() -> void:
	pass

func _press_other(_key: Key) -> bool:
	return false

func _point(_at: Vector2) -> void:
	pass

func _click_at(_at: Vector2) -> void:
	pass

func _turn_wheel(_by: int) -> void:
	pass

func _lift(_key: Key) -> void:  # a key or a button that answers is let go
	pass

func _lift_at(_at: Vector2) -> void:  # the left mouse button is let go
	pass

# --- the stage and the foot

func _stage() -> Transform2D:
	var window := _canvas.get_viewport_rect().size
	var scale := minf(window.x / STAGE.x, window.y / STAGE.y)
	return Transform2D(0.0, Vector2(scale, scale), 0.0, (window - STAGE * scale) / 2.0)

# One line of the pad's buttons and what they do; PES places each by its width.
func _fill_footer(entries: Array) -> void:
	_footer.clear()
	var line := ""
	var from := _menu.box_of("footer", "text", "button_0").position.x
	for entry: Array in entries:
		var start := from + _menu.text_width(line, PES, 1.0)
		line += "%s %s" % [entry[0], entry[1] if entry[1] is String else _lists.text(entry[1])]
		_footer.append([start, from + _menu.text_width(line, PES, 1.0), entry[2]])
		line += "  "
	_menu.set_text("footer", "text", line, LEFT, 1.0, PES, "button_0", _colours[WHITE])

# --- rows

func _add_headline(film: String, text: String, align := CENTRE) -> void:
	_menu.add_film_in(film, "headline", "", film + "/headline", FOLDER % PARTS, "cmnHeadline", true)
	_menu.set_text(film + "/headline", "title", text, align, 1.0, MATCH_BOLD, "", _colours[WHITE])

func _add_plate(film: String, clip: String, plate: String, in_clip := "") -> String:
	var name := "/".join([film, in_clip, clip])
	_menu.add_film_in(film, clip, in_clip, name, FOLDER % PLATES, plate, true)
	return name

func _add_arrows(film: String, in_clip: String) -> void:
	for i in 2:
		var arrow := "%s/%s/arrow_%d" % [film, in_clip, i]
		_menu.add_film_in(film, "arrow_%d" % i, in_clip, arrow, FOLDER % PARTS, "cmnArrowH", false)
		_menu.play(arrow, "flip_left" if i == 0 else "flip_right")
		_menu.play(arrow, "cursorOver")

# The rows of a page: a plate each, by turns of two shades, a picture, and a selector.
# above: rows of another film over these, for the stripes to go on.
func _add_rows(film: String, icons: Array[String], selectors := true, above := 0) -> void:
	for i in icons.size():
		var row := "choice_%d" % i
		_menu.play(_add_plate(film, "plate", "cmnPlateChoiceArea", row), "color_%d" % ((i + above) % 2))
		_menu.play(film, icons[i], row)
		if selectors:
			var selector := "%s/%s/selector" % [film, row]
			_menu.add_film_in(film, "selector", row, selector, FOLDER % PARTS, "cmnSelector", false)
			_menu.move_clip(selector, "arrow_1", SELECTOR_WIDENED)
			_add_arrows(selector, "")
		else:
			_add_arrows(film, row)

func _fill_rows(film: String, rows: Array[Dictionary], at: int) -> void:
	for i in rows.size():
		var row := "choice_%d" % i
		var on := i == at
		var label := "cursorOver" if on else "cursorOut"
		_menu.play(film, label, row)
		_menu.play("%s/%s/plate" % [film, row], label)
		_menu.play("%s/%s/selector" % [film, row], label)
		_menu.set_text(film, "text", rows[i]["label"], LEFT, 1.0, PES, row, _colours[CHOSEN if on else DARK])
		if not rows[i]["options"].is_empty():
			_menu.set_text(film, "selector", rows[i]["options"][rows[i]["at"]].get("text", ""), CENTRE, 1.0, PES, row, _colours[CHOSEN if on else DARK])

func _set_count(film: String, clip: String, at: int, of: int) -> void:
	_menu.set_text(film, "number_current", str(at + 1), RIGHT, 1.0, MATCH_BOLD, clip, _colours[WHITE])
	_menu.set_text(film, "slash", "/", CENTRE, 1.0, MATCH_BOLD, clip, _colours[WHITE])
	_menu.set_text(film, "number_all", str(of), LEFT, 1.0, MATCH_BOLD, clip, _colours[WHITE])

# The blocks of a bar of PES's (cmnSlider), some of them lit.
func gauge(at: int, most: int) -> Texture2D:
	if not _gauges.has([at, most]):
		var image := Image.create(BLOCKS.x, BLOCKS.y, false, Image.FORMAT_RGBA8)
		for block in most:
			var from := roundi(block * BLOCKS.x / float(most))
			var place := Rect2i(from, BLOCK_ROWS.x, roundi((block + 1) * BLOCKS.x / float(most)) - from - BLOCK_GAP, BLOCK_ROWS.y)
			var colour := _colours[CHOSEN] if block < at else BLOCK_EMPTY
			image.fill_rect(place.grow_individual(0, 1, 0, 1), Color(colour, 0.5))
			image.fill_rect(place, colour)
		_gauges[[at, most]] = ImageTexture.create_from_image(image)
	return _gauges[[at, most]]

# Lines no longer than the help box; always more than one, which PesMenu then draws from the box's top.
func broken(text: String, width := HELP_WIDTH) -> String:
	var lines := PackedStringArray()
	for paragraph in text.split("\n"):
		var line := ""
		for word in paragraph.split(" "):
			var longer := word if line.is_empty() else line + " " + word
			if _menu.text_width(longer, PES, 1.0) > width:
				lines.append(line)
				longer = word
			line = longer
		lines.append(line)
	return "\n".join(lines) + "\n"

# --- keys and mouse

func _input(event: InputEvent) -> void:
	if not visible or _aside:
		return
	if event is InputEventKey:
		var key: Key = event.physical_keycode if event.physical_keycode else event.keycode
		if event.pressed:
			_press(key, event.echo)
		else:
			_lift(key)
		if key < KEY_F1 or key > KEY_F12:  # nothing under the page answers to its keys
			get_viewport().set_input_as_handled()
	elif event is InputEventJoypadButton and _keys_of_pad().has(event.button_index):
		if event.pressed:
			_press_by_pad(event.device, _keys_of_pad()[event.button_index])
		else:
			_lift_by_pad(event.device, _keys_of_pad()[event.button_index])
		get_viewport().set_input_as_handled()
	elif event is InputEventMouseMotion:
		_point(_stage().affine_inverse() * event.position)
	elif event is InputEventMouseButton:
		if event.pressed:
			_click(event.button_index, _stage().affine_inverse() * event.position)
		elif event.button_index == MOUSE_BUTTON_LEFT:
			_lift_at(_stage().affine_inverse() * event.position)
		get_viewport().set_input_as_handled()

func _keys_of_pad() -> Dictionary:
	return KEYS_OF_PAD

func _press_by_pad(_pad: int, key: Key) -> void:
	_press(key, false)

func _lift_by_pad(_pad: int, key: Key) -> void:
	_lift(key)

func _press(key: Key, held: bool) -> bool:
	match key:
		KEY_UP: _move(0, -1)
		KEY_DOWN: _move(0, 1)
		KEY_LEFT: _move(-1, 0)
		KEY_RIGHT: _move(1, 0)
		KEY_ENTER, KEY_KP_ENTER:
			if not held:
				_confirm()
		KEY_ESCAPE, KEY_BACKSPACE:
			if not held:
				_return()
		_:
			return _press_other(key)
	return true

func _click(button: MouseButton, at: Vector2) -> void:
	match button:
		MOUSE_BUTTON_RIGHT: _return()
		MOUSE_BUTTON_WHEEL_UP: _turn_wheel(-1)
		MOUSE_BUTTON_WHEEL_DOWN: _turn_wheel(1)
		MOUSE_BUTTON_LEFT:
			if not _menu.box_of("footer", "text", "button_0").has_point(at):
				_click_at(at)
				return
			for entry in _footer:
				if at.x >= entry[0] and at.x < entry[1]:
					entry[2].call()
					return
