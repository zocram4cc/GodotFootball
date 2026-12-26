extends RefCounted
## The game plan's lists beside the tactics: player settings (captain, takers, who joins the attack), support settings (what the computer does by itself)
## and data management.

const Page := preload("res://match/hud/pes_menu_page.gd")
const PlanSide := preload("res://match/hud/pes_plan_side.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")
const Rows := preload("res://match/hud/pes_plan_rows.gd")
const Saves := preload("res://match/hud/pes_plan_saves.gd")
const Men := preload("res://match/hud/pes_plan_men.gd")

const WITH_THE_BALL := 1  # the formation PES shows for the player settings

# PES's texts, by number.
const TEXT_PLAYERS := 0x100031
const TEXT_CAPTAIN := 0x3E0018
const TEXTS_TAKERS: Array[int] = [0x14000A, 0x14000B, 0x14001E, 0x14000C, 0x14000D, 0x14000E]
const TEXT_JOINERS := 0x3C003D
const TEXT_SUPPORT := 0x320019
const TEXT_LINEUP := 0x10002F
const TEXT_GO_SIMPLE := 0x42004D
const TEXT_SIMPLE := 0x3DE008E
# The choices of PES's Simple Settings, by its numbers 1 to 11 (0x142619DC8).
const TEXTS_SIMPLE: Array[int] = [0x100039, 0x3DE0239, 0x3D0054, 0x3D0055, 0x3D0056, 0x3D004E, 0x3D004F, 0x3D0057, 0x3D0058, 0x3D0059, 0x3D005A]
const TEXTS_LINEUP: Array[int] = [0x6C000D, 0x420027, 0x420025, 0x420026]  # Unedited, By Ability, No Preference, By Form (0x142619DB8)
const TEXTS_AUTOMATIC := {"switch": 0x3800EC, "level": 0x42004C, "trap": 0x13004A, "preset": 0x420046}
const CHANGES_ROW := 2  # among them
const TEXT_AUTOMATIC_CHANGES := 0x3C0070
const TEXT_DATA := 0x3C002F
const TEXT_SAVE := 0x6D0005
const TEXT_LOAD := 0x6D0004
const TEXT_DEFAULT := 0x6C0038
const TEXT_OFF := 0x6C000B
const TEXT_ON := 0x6C000A
const TEXTS_CHANGES: Array[int] = [0x6C000B, 0x3D0080, 0x3D0081, 0x3D0082]  # how often the computer makes them; INF: which words PES takes

var _plan: Object  # pes_game_plan.gd, which holds this

func _init(plan: Object) -> void:
	_plan = plan

func players() -> Rows:
	var page := Rows.new()
	page.beside = PlanSide.Beside.NOTHING
	page.phase = WITH_THE_BALL
	page.middle = true
	page.title = func() -> String: return _text(TEXT_PLAYERS)
	page.rows = func() -> Array:
		var side: Dictionary = _orders().sides[_plan.side]
		var rows := [{"label": _text(TEXT_CAPTAIN), "now": [side["captain"]], "taken": func(place: int) -> void: _orders().captain(_plan.side, place)}]
		for kind in TEXTS_TAKERS.size():
			rows.append({"label": _text(TEXTS_TAKERS[kind]), "now": [side["takers"][kind]], "duty": kind, "taken": func(place: int) -> void: _orders().taker(_plan.side, kind, place)})
		return rows + [{"label": _text(TEXT_JOINERS), "now": side["joiners"], "duty": TEXTS_TAKERS.size(), "taken": _take_joiner, "many": true}]
	# Those chosen now are framed.
	page.on_row = func(row: Dictionary) -> void:
		for place: int in row["now"]:
			_plan.half().framed[place] = "selected"
		_plan.half().duty = row.get("duty", -1)
	page.taken.connect(func(row: Dictionary) -> void:
		_plan.open_page(Men.pick(row["label"], WITH_THE_BALL, false, func(place: int) -> void:
			row["taken"].call(place)
			row.merge(page.at_row_now(), true)
			if not row.has("many"):
				_plan.leave_page(false), page.on_row.bind(row)), false))
	return page

# One who joins already stays back; a new one takes the first free place, or that of the last.
func _take_joiner(place: int) -> void:
	var joiners: PackedByteArray = _orders().sides[_plan.side]["joiners"]
	var which := joiners.find(place)
	if which >= 0:
		_orders().joiner(_plan.side, which, Orders.NOBODY)
		return
	which = joiners.find(Orders.NOBODY)
	_orders().joiner(_plan.side, which if which >= 0 else joiners.size() - 1, place)

func support() -> Rows:
	var page := Rows.new()
	page.beside = PlanSide.Beside.BENCH
	page.title = func() -> String: return _text(TEXT_SUPPORT)
	# "Unedited" goes back to the lineup the page was opened with, or to the one a Simple Setting made since.
	var from: Array[int] = [_orders().given_before() if _orders().before_match else 0]
	page.rows = func() -> Array:
		var side: Dictionary = _orders().sides[_plan.side]
		var rows := TEXTS_AUTOMATIC.keys().map(func(what: String) -> Dictionary:
			return {"label": _text(TEXTS_AUTOMATIC[what]), "options": [_text(TEXT_OFF), _text(TEXT_ON)], "at": int(side["auto_" + what]), "what": what})
		rows.insert(CHANGES_ROW, {"label": _text(TEXT_AUTOMATIC_CHANGES), "options": TEXTS_CHANGES.map(_text), "at": side["auto_changes"]})
		if _orders().before_match:  # PES has Auto Lineup Select before a match only; ours has Simple Settings then only, too
			rows.push_front({"label": _text(TEXT_LINEUP), "options": TEXTS_LINEUP.map(_text), "at": side["lineup"], "lineup": true})
			rows.push_front({"label": _text(TEXT_GO_SIMPLE), "simple": true})
		return rows
	page.changed.connect(func(row: Dictionary) -> void:
		if row.has("lineup"):
			_orders().lineup(_plan.side, row["at"], from[0])
		elif row.has("what"):
			_orders().automatic(_plan.side, row["what"], row["at"] == 1)
		else:
			_orders().automatic_changes(_plan.side, row["at"]))
	page.taken.connect(func(row: Dictionary) -> void:
		if row.has("simple"):
			_plan.open_page(_simple(from), false))
	return page

# PES's Simple Settings (matchPlan::EasyTacticsSelect, 0x1408F9E70): a list of styles; the one taken is applied to the plan as it was opened.
func _simple(after: Array[int]) -> Rows:
	var page := Rows.new()
	page.beside = PlanSide.Beside.BENCH
	page.title = func() -> String: return _text(TEXT_SIMPLE)
	var from := _orders().given_before()
	page.rows = func() -> Array:
		var rows: Array = []
		for i in TEXTS_SIMPLE.size():
			rows.append({"label": _text(TEXTS_SIMPLE[i]), "choice": i + 1})
		return rows
	page.taken.connect(func(row: Dictionary) -> void:
		_orders().simple(_plan.side, row["choice"], from)
		after[0] = _orders().given_before()
		_plan.leave_page(false))
	return page

func data() -> Rows:
	var page := Rows.new()
	page.beside = PlanSide.Beside.BENCH
	page.title = func() -> String: return _text(TEXT_DATA)
	page.rows = func() -> Array: return [{"label": _text(TEXT_SAVE)}, {"label": _text(TEXT_LOAD)}, {"label": _text(TEXT_DEFAULT)}]
	page.taken.connect(func(row: Dictionary) -> void:
		if row["label"] == _text(TEXT_DEFAULT):
			_orders().bring_back(_plan.side)
			_plan.leave_page(false)
		elif row["label"] == _text(TEXT_SAVE):
			_plan.open_page(Saves.open(TEXT_SAVE, true), false)
		elif Saves.any():
			_plan.open_page(Saves.open(TEXT_LOAD, false), false))
	return page

func _text(number: int) -> String:
	return _plan.lists.text(number)

func _orders() -> Orders:
	return _plan.orders
