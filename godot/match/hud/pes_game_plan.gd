extends "res://match/hud/pes_menu_page.gd"
## PES's game plan over a match that stands still (general/gamePlan.bin): both teams, and in the half worked on a pile of pages: the opening view's symbols,
## the lists of preset tactics, the team sheet and so on (pes_plan_*.gd). Films, texts and values: docs/re/pes-re-game-plan.md.
## Y shows one man's pages, C changes between position and rating, and condition and stamina; V turns through a fluid formation's three; Page Up and Down change to the other team, for one person coaches both here.

signal left

const Offer := preload("res://match/hud/pes_plan_offer.gd")
const PlanSide := preload("res://match/hud/pes_plan_side.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")
const PlanPage := preload("res://match/hud/pes_plan_page.gd")
const Symbols := preload("res://match/hud/pes_plan_symbols.gd")
const Rows := preload("res://match/hud/pes_plan_rows.gd")
const Details := preload("res://match/hud/pes_plan_details.gd")
const Marks := preload("res://match/hud/pes_plan_marks.gd")
const Men := preload("res://match/hud/pes_plan_men.gd")
const Tactics := preload("res://match/hud/pes_plan_tactics.gd")
const Saves := preload("res://match/hud/pes_plan_saves.gd")
const Settings := preload("res://match/hud/pes_plan_settings.gd")

const LOCATORS: Array[String] = ["homeLocatorMain", "awayLocatorMain"]
const FILMS: Array[String] = ["home", "away"]
# What stands below the pitch, by its movie and the clip that holds it all; its place is "locatorBottomPlate" of gmPlanMain, which is not seen while the
# plate has its full size.
const BELOW := {
	Symbols.FILM: ["gmPlanMainChoiceIconMenu", "main"], Rows.FILM: ["gmPlanMainChoiceSelectorSlider", "window"], Men.INFO: ["gmPlanPlayerInfo", "main"],
	Saves.FILM: ["gmPlanSaveData", "main", Vector2(0, 182)],  # on the whole plate
}
const TEXT_PHASE := 0x3E0020  # "Variant Formation": the right stick pressed, here V
const TEXT_ICONS := 0x3E001F  # "Switch Player Icons": the triggers, here C
const TEXT_DETAILS := 0x3C0052
const PAD_DETAILS := "\uE003"
const PAD_ICONS := "LT RT"
const PAD_PHASE := "RS"
const BELOW_PLACE := Vector2(0, 812)

# As pages of the pile see them.
var menu: PesMenu:
	get: return _menu
var lists: PesMatchLists:
	get: return _lists
var colours: Array[Color]:
	get: return _colours
var orders: Orders
var side := 0
var phase := 0  # of a fluid formation, in the views that show any

var _match: Object  # PesMatch, or a test's stand-in
var _team: Callable
var _team_name: Callable
var _sides: Array[PlanSide] = []
var _pages: Array[PlanPage] = []
var _tactics := Tactics.new(self)
var _settings := Settings.new(self)

func setup(library: PesLibrary) -> Error:
	var err := _open_films(library)
	if err == OK:
		err = _menu.add_film("base", PlanSide.PLAN, "gmPlanBase")
	if err != OK:
		return err
	for i in FILMS.size():
		_sides.append(PlanSide.new(_menu, _lists, _colours, FILMS[i]))
		_sides[i].add("base", LOCATORS[i])
		for kind: String in BELOW:
			var film := "%s/%s" % [FILMS[i], kind]
			_menu.add_film_in("base", LOCATORS[i], "", film, PlanSide.PLAN, BELOW[kind][0], false)
			_menu.move_clip(film, BELOW[kind][1], BELOW[kind][2] if BELOW[kind].size() > 2 else BELOW_PLACE)
		Symbols.add(_menu, "%s/%s" % [FILMS[i], Symbols.FILM])
		Rows.add(_menu, "%s/%s" % [FILMS[i], Rows.FILM])
		Men.add(_menu, FILMS[i])
		Marks.add(_menu, FILMS[i])
		Details.add(_menu, FILMS[i])
		Saves.add(_menu, "%s/%s" % [FILMS[i], Saves.FILM])
		Tactics.add(_menu, FILMS[i])
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	return OK

## of: PesMatch, or pes_plan_offer.gd before a match. team: the number of a side's team; team_name: its name.
func look_at(of: Object, team: Callable, team_name: Callable) -> void:
	_match = of
	_team = team
	_team_name = team_name

func open(of_side: int) -> void:
	side = of_side
	orders = Orders.new(_match)
	orders.before_match = _match is Offer
	for half_of in _sides:
		half_of.before_match = orders.before_match
	_start()
	_menu.play("footer", "frameInProceed")
	visible = true

func close() -> void:
	visible = false
	if _match is Offer:
		_match.keep(orders.sides)

func _start() -> void:
	phase = 0
	_pages.clear()
	open_page(Symbols.new([_tactics.presets, Men.sheet, _settings.players, _settings.support, _settings.data] as Array[Callable]), false)

# --- for the pages

func open_page(page: PlanPage, with_sound := true) -> void:
	if page == null:
		return
	if with_sound:
		sound(SOUND_CONFIRM)
	page.plan = self
	_pages.append(page)
	_fill()

func leave_page(with_sound := true) -> void:
	if with_sound:
		sound(SOUND_RETURN)
	_pages.pop_back()
	if _pages.is_empty():
		close()
		left.emit()
	else:
		_fill()

func on_top(page: PlanPage) -> bool:
	return not _pages.is_empty() and _pages.back() == page

func sound(cue: String) -> void:
	sounded.emit(cue)

## The film below the pitch of the half worked on.
func below(kind: String) -> String:
	return "%s/%s" % [FILMS[side], kind]

func half() -> PlanSide:
	return _sides[side]

## The half worked on, under this title.
## of: whose men, for the other side's stand there too. formation: in place of the preset's.
func show_side(title: String, beside: PlanSide.Beside, phase := 0, middle := false, of := side, formation := {}) -> void:
	half().show_heading(_team.call(of), _team_name.call(of), title, _pages.back().below() == Rows.FILM)
	half().show_plan(orders.sides[of], phase, beside, true, middle, formation)

func name_of_team() -> String:
	return _team_name.call(side)

## The first colour of a side's strip.
func kit_colour(of: int) -> Color:
	return _match.hud()["sides"][of]["first_colour"]

# --- a page's common part

func _fill() -> void:
	for i in FILMS.size():
		for kind: String in BELOW:
			_menu.show_film("%s/%s" % [FILMS[i], kind], false)
		Tactics.hide(_menu, FILMS[i])
		Men.hide(_menu, FILMS[i])
		Marks.hide(_menu, FILMS[i])
		Details.hide(_menu, FILMS[i])
	var other := 1 - side
	_sides[other].show_heading(_team.call(other), _team_name.call(other), "", false)
	_sides[other].show_plan(orders.sides[other], 0, PlanSide.Beside.BENCH, false)
	var page := _pages.back() as PlanPage
	if page.below():
		_menu.show_film(below(page.below()), true)
	page.fill()
	var entries := [[PAD_CONFIRM, TEXT_CONFIRM, _confirm], [PAD_RETURN, TEXT_RETURN, _return]]
	if orders.preset(side)["fluid"] and page.any_phase:
		entries.append([PAD_PHASE, TEXT_PHASE, _press_other.bind(KEY_V)])
	entries.append([PAD_ICONS, TEXT_ICONS, _press_other.bind(KEY_C)])
	if page.man_at_hand() >= 0:
		entries.append([PAD_DETAILS, TEXT_DETAILS, _press_other.bind(KEY_Y)])
	_fill_footer(entries)

func _move(across: int, down: int) -> void:
	_pages.back().move(across, down)

func _confirm() -> void:
	_pages.back().confirm()

func _return() -> void:
	if not _pages.back().back():
		leave_page()

func _press_other(key: Key) -> bool:
	if key in [KEY_PAGEUP, KEY_PAGEDOWN]:
		side = 1 - side
		sound(SOUND_MOVE)
		_start()
		return true
	if key == KEY_Y and _pages.back().man_at_hand() >= 0:
		sound(SOUND_CONFIRM)
		open_page(Details.of(_pages.back().man_at_hand()), false)
		return true
	if key == KEY_C:
		for half_of in _sides:
			half_of.shows_condition = not half_of.shows_condition
		sound(SOUND_TRIGGERS)
		_fill()
		return true
	if key == KEY_V and orders.preset(side)["fluid"] and _pages.back().any_phase:
		phase = (phase + 1) % Orders.PHASES.size()
		sound(SOUND_FORMATION)
		_fill()
		return true
	return false

func _point(at: Vector2) -> void:
	_pages.back().point(at)

func _click_at(at: Vector2) -> void:
	_pages.back().click(at)
