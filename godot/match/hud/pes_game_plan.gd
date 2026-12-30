extends "res://match/hud/pes_menu_page.gd"
## PES's game plan over a match that stands still (general/gamePlan.bin): both teams, each with a pile of pages in its half: the opening view's symbols,
## the lists of preset tactics, the team sheet and so on (pes_plan_*.gd). Films, texts and values: docs/re/pes-re-game-plan.md.
## Both halves can be worked on at any time: the mouse in the one it points at, the first pad at home and the second away, the keys and a single pad in one of
## them until Page Up or Down, or that pad's Back, changes to the other.
## Y shows one man's pages, C changes between position and rating, and condition and stamina; V turns through a fluid formation's three.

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
const TEXT_EDIT_POSITION := 0x110003
const TEXT_SELECT_POSITION := 0x3F0006
const PAD_DETAILS := "\uE003"
const PAD_HELD := "Hold " + PAD_CONFIRM  # PES: "Hold down A to edit his position" (0x107001C)
const PAD_ICONS := "LT RT"
const PAD_PHASE := "RS"
const KEYS_OTHER_SIDE := "PgUp"
const KEYS_HERE := {JOY_BUTTON_X: KEY_Y, JOY_BUTTON_RIGHT_STICK: KEY_V, JOY_BUTTON_LEFT_SHOULDER: KEY_LEFT, JOY_BUTTON_RIGHT_SHOULDER: KEY_RIGHT,
		JOY_BUTTON_BACK: KEY_PAGEUP}
const Sides := preload("res://match/hud/pes_sides.gd")
const TRIGGERS: Array[JoyAxis] = [JOY_AXIS_TRIGGER_LEFT, JOY_AXIS_TRIGGER_RIGHT]
const TRIGGER_PRESSED := 0.5
const BELOW_PLACE := Vector2(0, 812)

# As pages of the pile see them.
var menu: PesMenu:
	get: return _menu
var lists: PesMatchLists:
	get: return _lists
var colours: Array[Color]:
	get: return _colours
var orders: Orders
var side := 0  # the half that is worked on or drawn just now
var phase: int:  # of a fluid formation, in the views that show any
	get: return _phases[side]
	set(to): _phases[side] = to

var _match: Object  # PesMatch, or a test's stand-in
var _team: Callable
var _team_name: Callable
var _sides: Array[PlanSide] = []
var _piles: Array[Array] = [[], []]  # of PlanPage, by side
var _phases: Array[int] = [0, 0]
var sides := Sides.new()  # which controller coaches which team
var _pulled := {}  # the triggers held down, by [pad, trigger]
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
	for of in _piles.size():
		side = of
		if not _piles[of].is_empty():
			_page().commit()
	visible = false
	if _match is Offer:
		_match.keep(orders.sides)

func _start() -> void:
	for of in _piles.size():
		var first := Symbols.new([_tactics.presets, Men.sheet, _settings.players, _settings.support, _settings.data] as Array[Callable])
		first.plan = self
		_piles[of] = [first]
		_phases[of] = 0
	_fill()

func _page() -> PlanPage:
	return _piles[side].back()

# --- for the pages

func open_page(page: PlanPage, with_sound := true) -> void:
	if page == null:
		return
	if with_sound:
		sound(SOUND_CONFIRM)
	page.plan = self
	_piles[side].append(page)
	_fill()

func leave_page(with_sound := true) -> void:
	if with_sound:
		sound(SOUND_RETURN)
	_piles[side].pop_back()
	if _piles[side].is_empty():
		close()
		left.emit()
	else:
		_fill()

## Both halves and the foot drawn anew.
func refill() -> void:
	_fill()

func on_top(page: PlanPage) -> bool:
	return not _piles[side].is_empty() and _page() == page

func sound(cue: String) -> void:
	sounded.emit(cue)

## The film below the pitch of the half worked on.
func below(kind: String) -> String:
	return "%s/%s" % [FILMS[side], kind]

func half() -> PlanSide:
	return _sides[side]

## That half, under this title.
## of: whose men, for the other side's stand there too. formation: in place of the preset's.
func show_side(title: String, beside: PlanSide.Beside, phase := 0, middle := false, of := side, formation := {}) -> void:
	half().show_heading(_team.call(of), _team_name.call(of), title, _page().below() == Rows.FILM)
	half().show_plan(orders.sides[of], phase, beside, true, middle, formation)

func name_of_team() -> String:
	return _team_name.call(side)

## The first colour of a side's strip.
func kit_colour(of: int) -> Color:
	return _match.hud()["sides"][of]["first_colour"]

# --- a page's common part

func _fill() -> void:
	var worked_on := side
	for of in FILMS.size():
		side = of  # the pages ask for it
		for kind: String in BELOW:
			_menu.show_film(below(kind), false)
		Tactics.hide(_menu, FILMS[of])
		Men.hide(_menu, FILMS[of])
		Marks.hide(_menu, FILMS[of])
		Details.hide(_menu, FILMS[of])
		if _page().below():
			_menu.show_film(below(_page().below()), true)
		_page().fill()
	side = worked_on
	_fill_foot()

func _fill_foot() -> void:
	var page := _page()
	var entries := [[PAD_CONFIRM, TEXT_CONFIRM, _confirm], [PAD_RETURN, TEXT_RETURN, _return]]
	if page.can_edit():
		entries.append([PAD_HELD, TEXT_EDIT_POSITION, page.start_edit])
	if orders.preset(side)["fluid"] and page.any_phase:
		entries.append([PAD_PHASE, TEXT_PHASE, _press_other.bind(KEY_V)])
	entries.append([PAD_ICONS, TEXT_ICONS, _press_other.bind(KEY_C)])
	if page.editing():
		entries.append([PAD_DETAILS, TEXT_SELECT_POSITION, _press_other.bind(KEY_Y)])
	elif page.man_at_hand() >= 0:
		entries.append([PAD_DETAILS, TEXT_DETAILS, _press_other.bind(KEY_Y)])
	entries.append([KEYS_OTHER_SIDE, _team_name.call(1 - side), _press_other.bind(KEY_PAGEUP)])
	_fill_footer(entries)

func _work_on(of: int) -> void:
	if side != of:
		side = of
		_fill_foot()

func _move(across: int, down: int) -> void:
	_page().move(across, down)

func _confirm() -> void:
	_page().confirm()

func _return() -> void:
	if not _page().back():
		leave_page()

func _press(key: Key, held: bool) -> bool:
	if key in [KEY_ENTER, KEY_KP_ENTER] and not held and _page().press():
		return true
	return super(key, held)

func _lift(key: Key) -> void:
	if key in [KEY_ENTER, KEY_KP_ENTER]:
		_page().lift()

func _lift_at(_at: Vector2) -> void:
	_page().lift()

func _lift_by_pad(pad: int, key: Key) -> void:
	if sides.boxes() > 1:
		if sides.team_of(pad) < 0:
			return
		_work_on(sides.team_of(pad))
	_lift(key)

func _tick() -> void:
	var worked_on := side
	for of in _piles.size():
		side = of
		if not _piles[of].is_empty():
			_page().tick()
	side = worked_on

func _turn_wheel(by: int) -> void:
	_page().turn(by)

func _press_other(key: Key) -> bool:
	if key in [KEY_PAGEUP, KEY_PAGEDOWN]:
		_page().commit()
		_work_on(1 - side)
		sound(SOUND_MOVE)
		return true
	if key == KEY_Y and _page().editing():
		_page().turn(1)
		return true
	if key == KEY_Y and _page().man_at_hand() >= 0:
		sound(SOUND_CONFIRM)
		open_page(Details.of(_page().man_at_hand()), false)
		return true
	if key == KEY_C:
		half().shows_condition = not half().shows_condition
		sound(SOUND_TRIGGERS)
		_fill()
		return true
	if key == KEY_V and orders.preset(side)["fluid"] and _page().any_phase:
		_page().commit()
		phase = (phase + 1) % Orders.PHASES.size()
		sound(SOUND_FORMATION)
		_fill()
		return true
	return false

func _point(at: Vector2) -> void:
	if not _page().editing():  # a man being moved stays his side's
		_work_on(int(at.x >= STAGE.x / 2))
	_page().point(at)

func _click_at(at: Vector2) -> void:
	if not _page().editing():
		_work_on(int(at.x >= STAGE.x / 2))
	_page().click(at)

func _input(event: InputEvent) -> void:
	super(event)
	if not visible or _aside or event is not InputEventJoypadMotion or event.axis not in TRIGGERS:
		return
	var pulled: bool = event.axis_value > TRIGGER_PRESSED
	if pulled and not _pulled.get([event.device, event.axis], false):
		_press_by_pad(event.device, KEY_C)
	_pulled[[event.device, event.axis]] = pulled

func _keys_of_pad() -> Dictionary:
	return KEYS_OF_PAD.merged(KEYS_HERE)

func _press_by_pad(pad: int, key: Key) -> void:
	if sides.boxes() > 1:
		if key == KEY_PAGEUP:
			return  # each has its own side
		if sides.team_of(pad) < 0:
			return  # it stands in the middle
		_work_on(sides.team_of(pad))
	_press(key, false)
