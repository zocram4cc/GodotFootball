extends "res://match/hud/pes_menu_page.gd"
## PES's list of settings (system/settingList.bin): a headline, a box with a word of help on the row the keys are on, up to fifteen rows in sight.
## What stands in it and what a change does is its owner's: pes_system_settings.gd.

signal changed(row: Dictionary)  # to another choice, or its bar moved
signal taken(row: Dictionary)    # confirmed: a row that leads on
signal left

const FILM := "settingList"
const IN_SIGHT := 15
const HELP := FILM + "/help"
const HELP_LINES: Array[float] = [0.0, 45.5, 90.5, 135.5, 180.5, 225.5]  # the box's height for so many (its labels numHelpBoxLines_N)
# A page whose rows all lead on has a narrower film of the same make.
const NARROW := "editSettingList"
const NARROW_IN_SIGHT := 15
# PES draws a gauge out of blocks into cmnSlider, widened as a selector is; measured on its audio settings: 15 of 31 by 6 with 3 between them, and half a row
# above and below. ponytail: square ends; PES rounds the first and last.
const BLOCKS := Vector2i(512, 12)
const BLOCK_GAP := 3
const BLOCK_ROWS := Vector2i(3, 6)  # from, how many
const BLOCK_EMPTY := Color8(82, 82, 82)
const PLATE_STRETCH := (250.0 + SELECTOR_WIDENED.x) / 250.0  # of the bar's middle piece
const BLOCKS_STRETCH := 2.0
const PLATE: Array[String] = ["plate_0", "plate_1"]
const PAGE := 5

## Rows: "label"; then "options" and "at" (a choice of words), "most" and "at" (a bar from 0), or neither (a row that is taken; "value" stands at its right).
## "help": what stands in the box. Whatever else a row holds is left alone.
var rows: Array[Dictionary] = []
var _at := 0
var _first := 0
var _narrow := false
var _gauges := {}  # textures by [at, most]

func setup(library: PesLibrary) -> Error:
	var err := _open_films(library)
	if err == OK:
		err = _menu.add_film(FILM, FOLDER % "system/settingList", FILM)
	if err != OK:
		return err
	_menu.add_film_in(FILM, "headline", "", FILM + "/headline", FOLDER % PARTS, "cmnHeadline", false)
	err = _menu.add_film(NARROW, FOLDER % "mode/editSettingList", NARROW)
	if err != OK:
		return err
	_menu.add_film_in(NARROW, "headline", "", NARROW + "/headline", FOLDER % PARTS, "cmnHeadline", true)
	_menu.play(NARROW, "campaignIcon_off")
	for i in NARROW_IN_SIGHT:
		_menu.play(_add_plate(NARROW, "plate", "cmnPlateChoiceArea", "c_menu_%d" % i), "color_%d" % (i % 2))
	_menu.add_film_in(FILM, "helpBox", "", HELP, FOLDER % PARTS, "cmnHelpBox", true)
	_menu.move_clip(HELP, "text", HELP_TEXT_MOVED)
	_menu.play(FILM, "okBtn_off", "p_ok")
	for i in IN_SIGHT:
		var row := "c_menu_%d" % i
		for turn in 2:
			_menu.add_film_in(FILM, "plate_%d" % turn, row, _part(i, PLATE[turn]), FOLDER % PLATES, "cmnPlateChoiceArea", true)
			_menu.play(_part(i, PLATE[turn]), "color_%d" % (i % 2))
		_menu.add_film_in(FILM, "selector", row, _part(i, "selector"), FOLDER % PARTS, "cmnSelector", false)
		_menu.move_clip(_part(i, "selector"), "arrow_1", SELECTOR_WIDENED)
		_add_arrows(_part(i, "selector"), "")
		_menu.add_film_in(FILM, "slider", row, _part(i, "slider"), FOLDER % PARTS, "cmnSlider", false)
		for clip in ["plateBlack_2", "abilityNumber", "arrow_1"]:
			_menu.move_clip(_part(i, "slider"), clip, SELECTOR_WIDENED)
		_menu.move_clip(_part(i, "slider"), "plateBlack_1", Vector2.ZERO, "", PLATE_STRETCH)
		_menu.move_clip(_part(i, "slider"), "rect_sliderBlocks", Vector2.ZERO, "", BLOCKS_STRETCH)
		_menu.set_colour(_part(i, "slider"), "pinch", Color.TRANSPARENT)  # of a slider without blocks
		_add_arrows(_part(i, "slider"), "")
		_menu.add_film_in(FILM, "jumpArrow", row, _part(i, "jump"), FOLDER % PARTS, "cmnJump", false)
		_menu.play(_part(i, "jump"), "flip_right")
		_menu.play(_part(i, "jump"), "state_active")
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	return OK

func open(title: String, new_rows: Array[Dictionary], at := 0) -> void:
	rows = new_rows
	_at = clampi(at, 0, maxi(0, rows.size() - 1))
	_first = 0
	_narrow = not rows.any(func(row: Dictionary) -> bool: return row.has("options") or row.has("most") or row.has("value"))
	_menu.show_film(FILM, not _narrow)
	_menu.show_film(NARROW, _narrow)
	_menu.set_text((NARROW if _narrow else FILM) + "/headline", "title", title, LEFT, 1.0, MATCH_BOLD, "", _colours[WHITE])
	var lines := 0
	for row in rows:
		if row.has("help"):
			lines = maxi(lines, _broken(row["help"]).count("\n") + 2)  # with its margins, as PES's pages have it
	lines = mini(lines, HELP_LINES.size() - 1)
	_menu.show_film(HELP, lines > 0)
	if lines > 0:
		_menu.play(FILM, "numHelpBoxLines_%d" % lines, "helpBox")
	_menu.move_clip(FILM, "p_menu", Vector2(0, HELP_LINES[lines]))
	_menu.play("footer", "frameInProceed")
	var leads_on := rows.any(func(row: Dictionary) -> bool: return not row.has("options") and not row.has("most"))
	_fill_footer(([[PAD_CONFIRM, TEXT_CONFIRM, _confirm]] if leads_on else []) + [[PAD_RETURN, TEXT_RETURN, _return]])
	refill()
	visible = true

func close() -> void:
	visible = false

func _part(row: int, kind: String) -> String:
	return "%s/%d/%s" % [FILM, row, kind]

func refill() -> void:
	var shown := mini(rows.size(), IN_SIGHT)
	_first = clampi(_first, maxi(0, _at - IN_SIGHT + 1), mini(_at, rows.size() - shown))
	if _narrow:
		_menu.clear_fields(NARROW)
		for i in NARROW_IN_SIGHT:
			var clip := "c_menu_%d" % i
			var plate := "/".join([NARROW, clip, "plate"])
			_menu.show_film(plate, i < shown)
			if i < shown:
				var on := _first + i == _at
				_menu.play(NARROW, "c_jump", clip)
				_menu.play(plate, "cursorOver" if on else "cursorOut")
				_menu.set_text(NARROW, "setName", rows[_first + i]["label"], LEFT, 1.0, PES, clip, _colours[CHOSEN if on else DARK])
		return
	_menu.clear_fields(FILM)
	_menu.set_text(HELP, "text", _broken(rows[_at].get("help", "")) if rows else "", LEFT, 1.0, PES, "", _colours[WHITE])
	for i in IN_SIGHT:
		for turn in PLATE:
			_menu.show_film(_part(i, turn), i < shown)
		if i < shown:
			_fill_row(i, rows[_first + i], _first + i == _at)
		else:
			for kind in ["selector", "slider", "jump"]:
				_menu.show_film(_part(i, kind), false)

func _fill_row(i: int, row: Dictionary, on: bool) -> void:
	var clip := "c_menu_%d" % i
	var ink := _colours[CHOSEN if on else DARK]
	var label := "cursorOver" if on else "cursorOut"
	var choice := row.has("options")
	var bar := row.has("most")
	_menu.play(FILM, "c_selector" if choice else "c_slider" if bar else "c_jump", clip)
	for turn in PLATE:
		_menu.play(_part(i, turn), label)
	_menu.show_film(_part(i, "jump"), not choice and not bar)
	_menu.play(_part(i, "jump"), label)
	_menu.show_film(_part(i, "selector"), choice)
	_menu.show_film(_part(i, "slider"), bar)
	_menu.set_text(FILM, "setName", row["label"], LEFT, 1.0, PES, clip, ink)
	_menu.set_text(FILM, "selector", row["options"][row["at"]] if choice else "", CENTRE, 1.0, PES, clip, ink)
	_menu.set_text(FILM, "jump", row.get("value", ""), CENTRE, 1.0, PES, clip, ink)
	_menu.set_text(FILM, "jumpArrow", "", CENTRE, 1.0, PES, clip, ink)  # it lies in a clip called jump too
	if choice:
		_menu.play(_part(i, "selector"), label)
	if bar:
		_menu.play(_part(i, "slider"), label, "arrow_0")
		_menu.play(_part(i, "slider"), label, "arrow_1")
		_menu.play(_part(i, "slider") + "//arrow_0", label)
		_menu.play(_part(i, "slider") + "//arrow_1", label)
		_menu.set_texture(_part(i, "slider"), "rect_sliderBlocks", _gauge(row["at"], row["most"]))
		_menu.set_text(_part(i, "slider"), "abilityNumber", str(row["at"]), CENTRE, 1.0, PES, "", ink)

func _gauge(at: int, most: int) -> Texture2D:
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

# --- keys and mouse

func _move(across: int, down: int) -> void:
	if rows.is_empty():
		return
	if down:
		_go_to(posmod(_at + down, rows.size()) if absi(down) == 1 else clampi(_at + down, 0, rows.size() - 1))
	elif across:
		_change(across)

func _go_to(at: int) -> void:
	if at != _at:
		_at = at
		sounded.emit(SOUND_MOVE)
		refill()

func _change(by: int) -> void:
	var row := rows[_at]
	var before: int = row.get("at", 0)
	if row.has("options"):
		row["at"] = posmod(before + by, row["options"].size())
	elif row.has("most"):
		row["at"] = clampi(before + by, row.get("least", 0), row["most"])
	if row.get("at", 0) != before:
		sounded.emit(SOUND_MOVE)
		refill()
		changed.emit(row)

func _confirm() -> void:
	if not rows.is_empty() and not rows[_at].has("options") and not rows[_at].has("most"):
		sounded.emit(SOUND_CONFIRM)
		taken.emit(rows[_at])

func _return() -> void:
	sounded.emit(SOUND_RETURN)
	left.emit()

func _press_other(key: Key) -> bool:
	if key in [KEY_PAGEUP, KEY_PAGEDOWN]:
		_move(0, PAGE if key == KEY_PAGEDOWN else -PAGE)
		return true
	return false

func _row_under(at: Vector2) -> int:
	for i in mini(rows.size(), IN_SIGHT):
		if _menu.box_of(NARROW if _narrow else FILM, "rect", "c_menu_%d" % i).has_point(at):
			return _first + i
	return -1

func _point(at: Vector2) -> void:
	if _row_under(at) >= 0:
		_go_to(_row_under(at))

func _click_at(at: Vector2) -> void:
	if _row_under(at) < 0:
		return
	_go_to(_row_under(at))
	var row := rows[_at]
	if row.has("options"):
		var box := _menu.box_of(FILM, "selector", "c_menu_%d" % (_at - _first))
		if box.has_point(at):
			_change(-1 if at.x < box.get_center().x else 1)
	elif row.has("most"):
		var bar := _menu.box_of(_part(_at - _first, "slider"), "rect_sliderBlocks")
		if at.x >= bar.position.x - bar.size.x / row["most"] and at.x < bar.end.x:
			_change(ceili((at.x - bar.position.x) / bar.size.x * row["most"]) - int(row["at"]))
	else:
		_confirm()

func _turn_wheel(by: int) -> void:
	_move(0, by)
