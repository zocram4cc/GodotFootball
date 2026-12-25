extends "res://match/hud/pes_plan_page.gd"
## A list under the pitch, four rows in sight (gmPlanMainChoiceSelectorSlider). A row: "label" and either "options" with "at", or "most" with "at" (a bar),
## or neither: it leads on ("value": what is chosen there; "icon": the picture of an advanced instruction). The others are the caller's.

signal changed(row: Dictionary)
signal taken(row: Dictionary)

const FILM := "rows"
const IN_SIGHT := 4
const PLATE_TURNS := 2
const ICON_ROOM := Vector2(36, 0)  # INF: by PES's picture

var title: Callable
var rows: Callable  # Array of the rows, asked again after each change
var beside := PlanSide.Beside.STYLES
var phase := 0
var _now: Array = []
var _at := 0
var _first := 0

func below() -> String:
	return FILM

static func add(menu: PesMenu, film: String) -> void:
	for i in IN_SIGHT:
		var row := "choice_%d" % i
		var plate := "%s/%d/plate" % [film, i]
		menu.add_film_in(film, "plate", row, plate, Page.FOLDER % Page.PLATES, "cmnPlateChoiceArea", true)
		menu.play(plate, "color_%d" % (i % PLATE_TURNS))
		for kind: String in ["selector", "slider"]:
			var name := "%s/%d/%s" % [film, i, kind]
			menu.add_film_in(film, kind, row, name, Page.FOLDER % Page.PARTS, "cmnSelector" if kind == "selector" else "cmnSlider", false)
			for arrow in 2:
				var tip := "%s/arrow_%d" % [name, arrow]
				menu.add_film_in(name, "arrow_%d" % arrow, "", tip, Page.FOLDER % Page.PARTS, "cmnArrowH", false)
				menu.play(tip, "flip_right" if arrow else "flip_left")
				menu.play(tip, "cursorOver")
		menu.set_colour("%s/%d/slider" % [film, i], "pinch", Color.TRANSPARENT)

func at_row() -> Dictionary:
	return _now[_at]

func fill() -> void:
	var film: String = plan.below(FILM)
	_now = rows.call()
	_first = clampi(_first, maxi(0, _at - IN_SIGHT + 1), mini(_at, maxi(0, _now.size() - IN_SIGHT)))
	plan.show_side(title.call(), beside, phase)
	for i in IN_SIGHT:
		var there := _first + i < _now.size()
		plan.menu.show_film("%s/%d/plate" % [film, i], there)
		_fill_row(film, i, _now[_first + i] if there else {"label": ""}, there and _first + i == _at)

func _fill_row(film: String, i: int, row: Dictionary, on: bool) -> void:
	var clip := "choice_%d" % i
	var ink: Color = plan.colours[Page.CHOSEN if on else Page.DARK]
	var label := "cursorOver" if on else "cursorOut"
	var choice := row.has("options")
	var bar := row.has("most")
	var led_by := row.has("icon")
	var slider := "%s/%d/slider" % [film, i]
	plan.menu.play(film, "selector" if choice else "slider" if bar else "tactics" if led_by else "normal", clip)
	if led_by:
		plan.menu.play(film, "tacticsIcon_" + row["icon"], clip)
	plan.menu.set_text(film, "textExtra", "", Page.LEFT, 1.0, Page.PES, clip, ink)
	plan.menu.set_text(film, "selectorJump", row.get("value", ""), Page.CENTRE, 1.0, Page.PES, clip, ink)
	plan.menu.move_clip(film, "text", ICON_ROOM if led_by else Vector2.ZERO, clip)
	plan.menu.play("%s/%d/plate" % [film, i], label)
	for kind: String in ["selector", "slider"]:
		plan.menu.show_film("%s/%d/%s" % [film, i, kind], choice if kind == "selector" else bar)
		for arrow in 2:
			plan.menu.show_film("%s/%d/%s/arrow_%d" % [film, i, kind, arrow], on)
	plan.menu.set_text(film, "text", row["label"], Page.LEFT, 1.0, Page.PES, clip, ink)
	plan.menu.set_text("%s/%d/selector" % [film, i], "text", row["options"][row["at"]] if choice else "", Page.CENTRE, 1.0, Page.PES, "", ink)
	if bar:
		plan.menu.set_texture(slider, "rect_sliderBlocks", plan.gauge(row["at"], row["most"]))

func move(across: int, down: int) -> void:
	if down:
		_go_to(posmod(_at + down, _now.size()))
	elif across:
		_change(across)

func _go_to(at: int) -> void:
	if at != _at:
		_at = at
		plan.sound(Page.SOUND_MOVE)
		fill()

func _change(by: int) -> void:
	var row := at_row()
	var before: int = row.get("at", 0)
	if row.has("options"):
		row["at"] = posmod(before + by, row["options"].size())
	elif row.has("most"):
		row["at"] = clampi(before + by, 1, row["most"])
	if row.get("at", 0) != before:
		plan.sound(Page.SOUND_MOVE)
		changed.emit(row)
		fill()

func confirm() -> void:
	if not at_row().has("options") and not at_row().has("most"):
		plan.sound(Page.SOUND_CONFIRM)
		taken.emit(at_row())

func point(at: Vector2) -> void:
	var row := _under(at)
	if row >= 0:
		_go_to(row)

func click(at: Vector2) -> void:
	if _under(at) < 0:
		return
	_go_to(_under(at))
	if at_row().has("options") or at_row().has("most"):
		var box: Rect2 = plan.menu.box_of(plan.below(FILM), "selector" if at_row().has("options") else "slider", "choice_%d" % (_at - _first))
		if box.has_point(at):
			_change(-1 if at.x < box.get_center().x else 1)
	else:
		confirm()

func _under(at: Vector2) -> int:
	for i in mini(IN_SIGHT, _now.size()):
		if plan.menu.box_of(plan.below(FILM), "rect", "choice_%d" % i).has_point(at):
			return _first + i
	return -1
