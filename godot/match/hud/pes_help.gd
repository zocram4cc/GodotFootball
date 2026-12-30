extends "res://match/hud/pes_menu_page.gd"
## PES's page Help (Match/MatchCommandList, 0x1404CC2D0): the command list and the game tips, from its film selectHelp.bin, its texts and the tables of
## its program. docs/re/pes-re-match-replay.md, "Help". The page is the same in Coach Mode as in any other: nothing in it asks for the mode.
## Keys beside the common ones: Page Up and Down, or the pad's shoulders, turn to the command before or after.

signal left

enum Level { TOP, CATEGORIES, COMMANDS, DETAIL, SET_PIECES }

const FILM := "help"
const BACK := "help_back"  # the same film once more, for the plate under the page: its clip "plate" has the name of each row's
const THUMB := "thumb"
const HELP_FILE := "system/selectHelp"
const SCROLL_BAR := "cmnScrollV"
const ITEMS := "pageGroup_itemSelect"
const EXPLANATION := "pageGroup_explanation"

const TEXT_HELP := 0x6C0030
const TEXT_COMMAND_LIST := 0xC0053
const TEXT_WHEN_PLAYING := 0x10600D1  # " When playing towards →", behind the title of the categories whose buttons turn with the play
const TOP_ROWS := 0x1425ADEB0       # 2 texts: Command List, Game Tips
const CATEGORY_TITLES := 0x1425ADEB8  # 7 texts, the last the tips'
const SET_PIECE_TITLES := 0x1425ADFE8  # 7 texts
const COMMAND_NAMES := 0x1425ADEE0     # a text for each command
const COMMAND_ENTRIES := 0x143448C80   # a pointer for each: entries of text, "takes an argument" and the bit of PES's "new", ended by -1
# Of the skill commands there is a second set, for who has the setting at +0x53 of PES's user record unset (0x1404CC740). It is unset in our match's.
const SIMPLE_ENTRIES := 0x143448FE8
const SIMPLE_FROM := 0x0B
const SIMPLE_COUNT := 5
const ENTRY_WORDS := 3
const COMMANDS := 65
const TIPS := 0x1434C2590  # the loading page's: what kind a tip is, its headline, its text
const TIP_COUNT := 0xFD
const TIP_WORDS := 3
const TIP_IN_HELP := 1  # 0x140E53D40 takes these
const CATEGORIES := 6
const SKILLS_UNTURNED := 2  # the first categories that always say which way one plays
const DEFENCE := 2
const SET_PIECES := 4
const TIP_CATEGORY := 6
# The commands of each category (0x1404CC840), and of each set piece: from, how many. The set pieces' category lists the set pieces.
const RANGES := {0: [0x00, 11], 1: [0x0B, 6], 2: [0x11, 5], 3: [0x16, 7], 5: [0x3F, 2]}
const SET_PIECE_RANGES := [[0x1D, 11], [0x28, 3], [0x2B, 6], [0x31, 3], [0x34, 5], [0x39, 5], [0x3E, 1]]

# The pad's pictures. A text names a button by the byte 0x11, a letter and another: PES's button as it stands ('j'), the button an action has ('l'), a
# stick or the pad's cross ('o'), or a way on the cross that turns with the camera ('t') (0x140E2AD90, 0x140E26530, 0x140E267B0, 0x140E26690).
const GLYPHS := 0x1434C0660         # 16 bytes each, the pointer to the characters at +8
const DIRECT := 0x1427AE3B8         # 'j': a glyph for each letter
const LOGICAL := 0x1427AE420        # 'l': for each letter the group of the action and its code
const BUTTON_CODES := 0x14297A818   # the codes of the ten buttons, by group, of PES's first button settings
const BUTTON_GLYPHS := 0x1427AE0F0  # a glyph for each of those buttons, four bytes each
const STICKS := 0x1427AE4B0         # 'o': a glyph for each letter
const TURNING := 0x1427AE490        # 't': for each letter a glyph, and one for the two upright cameras
const SWAPS := 0x1427AE370          # nine pairs: for every pad but one kind PES takes the other of the pair
const UPRIGHT_CAMERAS: Array[int] = [9, 10]
const NO_GLYPH := 0x20
const NOTHING_NEW := " "  # where PES puts its "new" mark into a text; none of the command list's bits is set in our match's record

const ROWS_SHOWN := 13
const LINE_HEIGHT := 45.0
const THUMB_LENGTH := 100.0  # the film's own; INF: PES sizes it by the list
const AWAY := Vector2(0, 100000)  # a clip that is not to be seen

var _level := Level.TOP
var _category := 0
var _set_piece := 0
var _cursor := 0
var _first := 0
var _index := 0  # of the command or tip told of, the tips after the commands
var _scrolled := 0  # the first line in sight of the text told
var _lines := PackedStringArray()  # of that text
var _lines_shown := 0
var _camera := 0
var _tips: Array[PackedInt32Array] = []  # headline, text

func setup(library: PesLibrary) -> Error:
	var err := _open_films(library)
	layer = UPPER_LAYER
	if err == OK:
		err = _menu.add_film(BACK, FOLDER % HELP_FILE, "selectHelp")
	if err == OK:
		err = _menu.add_film(FILM, FOLDER % HELP_FILE, "selectHelp")
	if err != OK:
		return err
	_add_plate(BACK, "plate", "cmnPlateBasePopup")
	for i in ROWS_SHOWN:
		_add_plate(FILM, "plate", "cmnPlateChoiceArea", "c_itemSelect_%d" % i)
	for page: String in [ITEMS, EXPLANATION]:
		var track := "track_" + page
		_menu.add_film_in(FILM, "scroll", page, track, FOLDER % PARTS, SCROLL_BAR, true)
		_menu.move_clip(track, "scroll_pinch", AWAY)
	_menu.add_film(THUMB, FOLDER % PARTS, SCROLL_BAR)
	_menu.move_clip(THUMB, "scroll_bar", AWAY)
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	_menu.space_lines(FILM, "explanation_text", LINE_HEIGHT)
	_menu.play(BACK, "switch_explanation")

	var words: PackedInt32Array = _lists.words(TIPS, TIP_COUNT * TIP_WORDS)
	for i in TIP_COUNT:
		if words[i * TIP_WORDS] == TIP_IN_HELP:
			_tips.append(words.slice(i * TIP_WORDS + 1, (i + 1) * TIP_WORDS))
	return OK if not _tips.is_empty() else ERR_DOES_NOT_EXIST

## camera: PES's number of the camera the match is seen by.
func open(camera: int) -> void:
	_camera = camera
	_show(Level.TOP, 0)
	_menu.play("footer", "frameInProceed")
	visible = true

func close() -> void:
	visible = false
	left.emit()

# --- what stands on the page

## The words of the rows of a list.
func rows() -> PackedStringArray:
	var out := PackedStringArray()
	for text: int in _row_texts():
		out.append(_lists.text(text))
	return out

func _row_texts() -> Array:
	match _level:
		Level.TOP: return Array(_lists.words(TOP_ROWS, 2))
		Level.CATEGORIES: return Array(_lists.words(CATEGORY_TITLES, CATEGORIES))
		Level.SET_PIECES: return _names(SET_PIECE_RANGES[_set_piece])
	match _category:
		SET_PIECES: return Array(_lists.words(SET_PIECE_TITLES, SET_PIECE_RANGES.size()))
		TIP_CATEGORY: return _tips.map(func(tip: PackedInt32Array) -> int: return tip[0])
	return _names(RANGES[_category])

func _names(of: Array) -> Array:
	return Array(_lists.words(COMMAND_NAMES + 4 * of[0], of[1]))

func headline() -> String:
	match _level:
		Level.TOP: return _lists.text(TEXT_HELP)
		Level.CATEGORIES: return _lists.text(TEXT_COMMAND_LIST)
		Level.SET_PIECES: return _set_piece_title(_set_piece)
		Level.DETAIL:
			if _index < COMMANDS and _category == SET_PIECES:
				return _set_piece_title(_set_piece)
	return _category_title()

func _set_piece_title(set_piece: int) -> String:
	return _lists.text(_lists.words(SET_PIECE_TITLES + 4 * set_piece, 1)[0])

# 0x1404CD7B0.
func _category_title() -> String:
	var title := _lists.text(_lists.words(CATEGORY_TITLES + 4 * _category, 1)[0])
	if _category < SKILLS_UNTURNED or (_category == DEFENCE and _camera not in UPRIGHT_CAMERAS):
		title += ":" + _resolved(_lists.text(TEXT_WHEN_PLAYING))
	return title

## The name of the command or tip told of, and what is told of it.
func subtitle() -> String:
	return _lists.text(_tips[_index - COMMANDS][0] if _index >= COMMANDS else _lists.words(COMMAND_NAMES + 4 * _index, 1)[0])

func explanation() -> String:
	if _index >= COMMANDS:
		return _resolved(_lists.text(_tips[_index - COMMANDS][1]))
	var simple := _index >= SIMPLE_FROM and _index < SIMPLE_FROM + SIMPLE_COUNT
	var table := SIMPLE_ENTRIES + 8 * (_index - SIMPLE_FROM) if simple else COMMAND_ENTRIES + 8 * _index
	var at := _pointer(table)
	var told := PackedStringArray()
	while true:
		var entry: PackedInt32Array = _lists.words(at, ENTRY_WORDS)
		if entry.is_empty() or entry[0] == -1:
			break
		var text := _lists.text(entry[0])
		told.append(_resolved(text.replace("%s", NOTHING_NEW) if entry[1] & 0xFF else text))
		at += 4 * ENTRY_WORDS
	return "\n\n".join(told)

# A pointer of the program, whose image begins at 0x140000000.
func _pointer(at: int) -> int:
	return 0x100000000 | (_lists.words(at, 1)[0] & 0xFFFFFFFF)

func _bytes(at: int, count: int) -> PackedByteArray:
	return _lists.words(at, (count + 3) / 4).to_byte_array().slice(0, count)

func _glyph(number: int) -> String:
	if number == NO_GLYPH:
		return ""
	var characters := _bytes(_pointer(GLYPHS + 16 * number + 8), 8)
	return characters.slice(0, characters.find(0)).get_string_from_utf8()

# 0x140E26690's and 0x140E267B0's pairs, as they read them for our match's pad.
func _swapped(number: int) -> int:
	var pairs: PackedInt32Array = _lists.words(SWAPS, 18)
	for i in 9:
		if pairs[2 * i + 1] == number:
			return pairs[2 * i]
		if pairs[2 * i] == number:
			return pairs[2 * i + 1]
	return number

func _button(kind: String, letter: int) -> String:
	match kind:
		"j": return _glyph(_lists.words(DIRECT + 4 * letter, 1)[0])
		"o": return _glyph(_swapped(_lists.words(STICKS + 4 * letter, 1)[0]))
		"t": return _glyph(_swapped(_lists.words(TURNING + 8 * letter + (4 if _camera in UPRIGHT_CAMERAS else 0), 1)[0]))
	var action: PackedInt32Array = _lists.words(LOGICAL + 8 * letter, 2)  # group, code
	var button := _bytes(BUTTON_CODES + 10 * signi(action[0]), 10).find(action[1])
	return _glyph(_bytes(BUTTON_GLYPHS + 4 * button, 1)[0]) if button >= 0 else ""

# PES's tags for buttons turned into their pictures. Its tag 'i' and a digit sets something about the text that we have not read; it goes.
func _resolved(text: String) -> String:
	var parts := text.split("\u0011")
	var out := parts[0]
	for i in range(1, parts.size()):
		var part := parts[i]
		var kind := part.substr(0, 1)
		if kind == "i":
			out += part.substr(2)
		elif kind in ["j", "l", "o", "t"] and part.length() > 1:
			out += _button(kind, part.unicode_at(1) - "a".unicode_at(0)) + part.substr(2)
		else:
			out += "\u0011" + part  # the font's own: a colour or a width
	return out

# --- drawing

func _show(level: Level, cursor: int) -> void:
	_level = level
	_cursor = cursor
	_first = 0
	_fill()

func _fill() -> void:
	var detail := _level == Level.DETAIL
	_menu.play(FILM, "switch_explanation" if detail else "switch_itemSelect")
	_menu.set_text(FILM, "text", headline(), CENTRE, 1.0, MATCH_BOLD, "headline", _colours[WHITE])
	var names := PackedStringArray() if detail else rows()
	_cursor = clampi(_cursor, 0, maxi(0, names.size() - 1))
	_first = clampi(_first, maxi(0, _cursor - ROWS_SHOWN + 1), _cursor)
	for i in ROWS_SHOWN:
		var row := "c_itemSelect_%d" % i
		var n := _first + i
		var on := n == _cursor
		var shown := n < names.size()
		var plate := "%s/%s/plate" % [FILM, row]
		_menu.show_film(plate, shown)
		_menu.play(plate, "color_%d" % (i % 2))
		_menu.play(plate, "cursorOver" if on else "cursorOut")
		_menu.set_text(FILM, "itemSelect_text", _resolved(names[n]) if shown else "", LEFT, 1.0, PES, row, _colours[CHOSEN if on else DARK])
	if detail:
		_fill_detail()
		_fill_footer([[PAD_RETURN, TEXT_RETURN, _return]])
	else:
		_place_thumb(ITEMS, float(_first) / maxf(1.0, names.size() - ROWS_SHOWN), names.size() > ROWS_SHOWN)
		_fill_footer([[PAD_CONFIRM, TEXT_CONFIRM, _confirm], [PAD_RETURN, TEXT_RETURN, _return]])

func _fill_detail() -> void:
	_menu.set_text(FILM, "subtitle", subtitle(), LEFT, 1.0, PES, EXPLANATION, _colours[DARK])
	_menu.set_text(FILM, "text_L1", PAD_LEFT, CENTRE, 1.0, PES, EXPLANATION, _colours[WHITE])
	_menu.set_text(FILM, "text_R1", PAD_RIGHT, CENTRE, 1.0, PES, EXPLANATION, _colours[WHITE])
	_lines = _wrapped(explanation(), _menu.box_of(FILM, "explanation_text", "explanation_maskBox").size.x)
	_lines_shown = int(_menu.box_of(FILM, "mask_start", "explanation_maskBox").size.y / LINE_HEIGHT)
	_scroll_to(_scrolled)

# The film's mask lies under its text, so only the lines in sight are written.
func _scroll_to(line: int) -> void:
	var most := maxi(0, _lines.size() - _lines_shown)
	_scrolled = clampi(line, 0, most)
	_menu.set_text(FILM, "explanation_text", "\n".join(_lines.slice(_scrolled, _scrolled + _lines_shown)), LEFT, 1.0, PES, "explanation_maskBox",
			_colours[DARK])
	_place_thumb(EXPLANATION, float(_scrolled) / maxf(1.0, most), most > 0)

# PES's lines where they are its own, broken at a space where one is wider than the box.
func _wrapped(text: String, width: float) -> PackedStringArray:
	var out := PackedStringArray()
	for paragraph in text.split("\n"):
		var line := ""
		for word in paragraph.split(" "):
			var longer := line + " " + word if line else word
			if line and _menu.text_width(longer, PES, 1.0) > width:
				out.append(line)
				line = word
			else:
				line = longer
		out.append(line)
	return out

func _place_thumb(page: String, part: float, shown: bool) -> void:
	var box := _menu.box_of(FILM, "scroll", page)
	_menu.show_film("track_" + page, shown)
	_menu.show_film(THUMB, shown)
	_menu.move_clip(THUMB, "scroll_pinch", box.position + Vector2(0, part * (box.size.y - THUMB_LENGTH)))

# --- keys and mouse

func _keys_of_pad() -> Dictionary:
	return KEYS_OF_PAD.merged({JOY_BUTTON_LEFT_SHOULDER: KEY_PAGEUP, JOY_BUTTON_RIGHT_SHOULDER: KEY_PAGEDOWN})

func _move(_across: int, down: int) -> void:
	if not down:
		return
	if _level == Level.DETAIL:
		_scroll_to(_scrolled + down)
		return
	_cursor = posmod(_cursor + down, rows().size())
	sounded.emit(SOUND_MOVE)
	_fill()

func _turn_wheel(by: int) -> void:
	_move(0, by)

func _press_other(key: Key) -> bool:
	if key not in [KEY_PAGEUP, KEY_PAGEDOWN] or _level != Level.DETAIL:
		return false
	sounded.emit(SOUND_PAGE)
	_tell(posmod(_index + (1 if key == KEY_PAGEDOWN else -1), COMMANDS + _tips.size()))
	return true

# The command or tip of that number, with the lists it is in behind it (0x1404CE390).
func _tell(index: int) -> void:
	_index = index
	_scrolled = 0
	if index >= COMMANDS:
		_category = TIP_CATEGORY
	else:
		for category: int in RANGES:
			if index >= RANGES[category][0] and index < RANGES[category][0] + RANGES[category][1]:
				_category = category
		for set_piece in SET_PIECE_RANGES.size():
			if index >= SET_PIECE_RANGES[set_piece][0] and index < SET_PIECE_RANGES[set_piece][0] + SET_PIECE_RANGES[set_piece][1]:
				_category = SET_PIECES
				_set_piece = set_piece
	_level = Level.DETAIL
	_fill()

func _confirm() -> void:
	if _level == Level.DETAIL:
		return
	sounded.emit(SOUND_CONFIRM)
	match _level:
		Level.TOP:
			if _cursor == 1:
				_category = TIP_CATEGORY
				_show(Level.COMMANDS, 0)
			else:
				_show(Level.CATEGORIES, 0)
		Level.CATEGORIES:
			_category = _cursor
			_show(Level.COMMANDS, 0)
		Level.SET_PIECES:
			_tell(SET_PIECE_RANGES[_set_piece][0] + _cursor)
		Level.COMMANDS:
			if _category == SET_PIECES:
				_set_piece = _cursor
				_show(Level.SET_PIECES, 0)
			elif _category == TIP_CATEGORY:
				_tell(COMMANDS + _cursor)
			else:
				_tell(RANGES[_category][0] + _cursor)

# 0x1404CCE60.
func _return() -> void:
	sounded.emit(SOUND_RETURN)
	match _level:
		Level.TOP:
			close()
		Level.CATEGORIES:
			_show(Level.TOP, 0)
		Level.COMMANDS:
			if _category == TIP_CATEGORY:
				_show(Level.TOP, 1)
			else:
				_show(Level.CATEGORIES, _category)
		Level.SET_PIECES:
			_show(Level.COMMANDS, _set_piece)
		Level.DETAIL:
			if _index >= COMMANDS:
				_show(Level.COMMANDS, _index - COMMANDS)
			elif _category == SET_PIECES:
				_show(Level.SET_PIECES, _index - SET_PIECE_RANGES[_set_piece][0])
			else:
				_show(Level.COMMANDS, _index - RANGES[_category][0])

func _row_under(at: Vector2) -> int:
	if _level != Level.DETAIL:
		for i in mini(ROWS_SHOWN, rows().size() - _first):
			if _menu.box_of(FILM, "rect", "c_itemSelect_%d" % i).has_point(at):
				return _first + i
	return -1

func _point(at: Vector2) -> void:
	var row := _row_under(at)
	if row >= 0 and row != _cursor:
		_cursor = row
		sounded.emit(SOUND_MOVE)
		_fill()

func _click_at(at: Vector2) -> void:
	if _level == Level.DETAIL:
		if _menu.box_of(FILM, "text_L1", EXPLANATION).has_point(at):
			_press_other(KEY_PAGEUP)
		elif _menu.box_of(FILM, "text_R1", EXPLANATION).has_point(at):
			_press_other(KEY_PAGEDOWN)
	elif _row_under(at) >= 0:
		_cursor = _row_under(at)
		_confirm()
