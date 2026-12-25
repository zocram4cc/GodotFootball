extends "res://match/hud/pes_plan_page.gd"
## Saving and loading a team's three preset tactics (gmPlanSaveData, three in sight). They are kept in user://, not in PES's own save.

const FILM := "saves"
const IN_SIGHT := 3
const FILE := "user://game_plans.cfg"
const SECTION := "plans"
const MOST := 10
const TEXTS_PRESETS: Array[int] = [0x23001C4, 0x420034, 0x110014]
const TEXT_NEW := 0x3500A8

var _saving := false
var _title := 0
var _plans: Array = []  # {"team", "presets"}
var _at := 0
var _first := 0

static func open(title: int, saving: bool) -> RefCounted:
	var page := new()
	page._title = title
	page._saving = saving
	page._plans = _read()
	return page

static func any() -> bool:
	return not _read().is_empty()

static func _read() -> Array:
	var file := ConfigFile.new()
	return file.get_value(SECTION, "all", []) if file.load(FILE) == OK else []

static func add(menu: PesMenu, film: String) -> void:
	for i in IN_SIGHT:
		var entry := "saveData_%d" % i
		menu.add_film_in(film, "plate", entry, "%s/%d/plate" % [film, i], PlanSide.PLATES, "cmnPlateChoiceArea", true)
		menu.play("%s/%d/plate" % [film, i], "color_%d" % (i % 2))

func below() -> String:
	return FILM

func _count() -> int:
	return mini(_plans.size() + int(_saving), MOST)

func fill() -> void:
	plan.show_side(plan.lists.text(_title), PlanSide.Beside.NOTHING)
	plan.half().hide_pitch()
	plan.menu.show_film(plan.half().film() + "/plate", false)  # each entry has its own
	_first = clampi(_first, maxi(0, _at - IN_SIGHT + 1), _at)
	var film: String = plan.below(FILM)
	for i in IN_SIGHT:
		var entry := "saveData_%d" % i
		var there := _first + i < _count()
		var ink: Color = plan.colours[Page.CHOSEN if _first + i == _at else Page.DARK]
		var saved: Dictionary = _plans[_first + i] if _first + i < _plans.size() else {}
		plan.menu.show_film("%s/%d/plate" % [film, i], there)
		plan.menu.play("%s/%d/plate" % [film, i], "cursorOver" if _first + i == _at else "cursorOut")
		plan.menu.play(film, "scene_dataExisting" if saved else "scene_dataNew", entry)
		plan.menu.set_colour(film, entry, Color.WHITE if there else Color.TRANSPARENT)
		plan.menu.set_text(film, "textDataNew", plan.lists.text(TEXT_NEW) if there and not saved else "", Page.LEFT, 1.0, Page.PES, entry, ink)
		plan.menu.set_text(film, "text_0", saved.get("team", ""), Page.LEFT, PlanSide.TITLE_SCALE, Page.MATCH_BOLD, entry, ink)
		for preset in TEXTS_PRESETS.size():
			var shape := PlanSide.name_of(saved["presets"][preset]["phases"][0]["position"]) if saved else ""
			plan.menu.set_text(film, "text_%d" % (preset + 1), plan.lists.text(TEXTS_PRESETS[preset]) if saved else "", Page.LEFT, 1.0, Page.PES, entry, ink)
			plan.menu.set_text(film, "text_%d" % (preset + 1 + TEXTS_PRESETS.size()), shape, Page.LEFT, 1.0, Page.PES, entry, ink)

func move(_across: int, down: int) -> void:
	if down:
		_go_to(posmod(_at + down, _count()))

func _go_to(at: int) -> void:
	if at != _at:
		_at = at
		plan.sound(Page.SOUND_MOVE)
		fill()

func confirm() -> void:
	plan.sound(Page.SOUND_CONFIRM)
	if _saving:
		var saved := {"team": plan.name_of_team(), "presets": plan.orders.sides[plan.side]["presets"].duplicate(true)}
		if _at < _plans.size():
			_plans[_at] = saved
		else:
			_plans.append(saved)
		var file := ConfigFile.new()
		file.set_value(SECTION, "all", _plans)
		file.save(FILE)
	else:
		plan.orders.take_presets(plan.side, _plans[_at]["presets"])
	plan.leave_page(false)

func point(at: Vector2) -> void:
	for i in mini(IN_SIGHT, _count() - _first):
		if plan.menu.box_of(plan.below(FILM), "rect", "saveData_%d" % i).has_point(at):
			_go_to(_first + i)
