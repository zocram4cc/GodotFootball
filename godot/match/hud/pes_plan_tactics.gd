extends RefCounted
## The preset tactics' pages: the list of what they hold, both lists of instructions with PES's moving pitch and its words, the advanced instructions,
## fluid formation, copying.

const Page := preload("res://match/hud/pes_menu_page.gd")
const PlanSide := preload("res://match/hud/pes_plan_side.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")
const Rows := preload("res://match/hud/pes_plan_rows.gd")
const Men := preload("res://match/hud/pes_plan_men.gd")

const Marks := preload("res://match/hud/pes_plan_marks.gd")

const MOVING := "common/menu/general/gamePlanAnime.bin"
const EMPTY_PITCH := "concept00gameField"
const ADVANCED_FILM := "gmPlanAnimeTactics_%s"

# PES's texts, by number.
const TEXTS_PRESETS: Array[int] = [0x230019B, 0x230019C, 0x230019D]
const TEXTS_PRESET_NAMES: Array[int] = [0x23001C4, 0x420034, 0x110014]
const TEXT_ATTACK := 0x3D0083
const TEXT_DEFENCE := 0x3D0084
const TEXT_ADVANCED := 0x13004B
const TEXT_CHANGE := 0x13003E
const TEXT_DEFAULT := 0x6C0038
const TEXT_FLUID := 0x420047
const TEXT_COPY := 0x130041
const TEXTS_SWITCH: Array[int] = [0x6C000B, 0x6C000A]  # off, on
const TEXTS_ADVANCED: Array[int] = [0x13004E, 0x13004F]  # "Attack%d", "Defence%d"
const ADVANCED_ICONS: Array[String] = ["offence1", "offence2", "defence1", "defence2"]
# What the choices of the seven styles mean: two texts each, the attack's four and the defence's three.
const HELP_ATTACK := 0xD20070
const HELP_DEFENCE := 0xD20079
# The bars: name, what it means, the first of its three moving pitches (of a low, a middle and a high value: 0x140919355).
const BARS := {
	"support": [0x3D0079, 0xD70032, "sliders01passSupportDistance"], "line": [0x3D0035, 0xD70036, "sliders07defensiveLine"],
	"compactness": [0x3D0036, 0xD70037, "sliders10compactness"],
}
const LOW := 3
const MIDDLE := 7
const ATTACK_STYLES := 4
# The advanced instructions, by PES's number: a row of eight words each, from its film's pointer on: name at 2, what it means at 3 and 4 (none: -1).
const ADVANCED_TABLE := 0x14262D110
const ADVANCED_WORDS := 8
const ADVANCED: Array[String] = ["", "attOpenPosition", "attFalseNine", "attFalseSB", "attBothSBUp", "attFlowSide", "attTikiTaka", "attEarlyCross",
		"attDefensive", "attFalseWG", "attSaveSlide", "defCautionCross", "defCautionThroughPass", "defGegenPress", "defMarkHard", "defReadyCounter", "defWingBack"]
# PES's order in its two lists; INF: of the defence's only the first three were seen.
const ATTACK_ORDER: Array[int] = [10, 9, 8, 7, 6, 5, 4, 3, 2, 1]
const DEFENCE_ORDER: Array[int] = [16, 14, 12, 15, 13, 11]
const ABOUT_A_MAN: Array[int] = [8, 10, 14, 15]  # docs/re/pes-re-tactics.md 6.2
const ABOUT_AN_OPPONENT := 14  # "Tight Marking"
# INF: by PES's pictures.
const HELP_WIDTH := 330.0
const HELP_RAISED := Vector2(0, -14)
const TITLE_SCALE := 0.55
const LINE_HEIGHT := 42.0
# The films' own colours of the two teams' dots, in whose place PES puts the teams' (read off its pictures).
const DOTS := {"playerModel": Color(0.2, 0.6, 0.8), "enemyModel": Color(0.4, 0.4, 0.4)}
# PES's list of the formations (0x142619960) and, of each, eleven positions (words) and eleven pairs of depth and width (bytes): 0x141523430.
const FORMATIONS: Array[String] = ["4-2-3-1", "4-1-4-1", "4-3-2-1", "4-2-2-2", "4-3-1-2", "4-2-1-3", "4-1-2-3", "3-2-4-1", "3-2-3-2", "3-3-2-2", "3-2-2-3",
		"5-2-2-1", "5-2-1-2", "5-3-2"]
const FORMATION_POSITIONS := 0x1429803F0
const FORMATION_PLACES := 0x143508980
const PLACE_BYTES := 22

var _plan: Object  # pes_game_plan.gd, which holds this

func _init(plan: Object) -> void:
	_plan = plan

static func add(menu: PesMenu, half: String) -> void:
	menu.add_film_in(half, "locatorUpperPlateMemberList", "", half + "/words", PlanSide.PLAN, "gmPlanSubAnimeHelp", false)
	menu.add_film_in(half + "/words", "plate", "", half + "/words/line", PlanSide.PLATES, "cmnPlateUnderLine", true)
	for name: String in _moving():
		menu.add_film_in(half, "locatorUpperPlateGameFieldLeftAnime", "", "%s/%s" % [half, name], MOVING, name, false)

static func hide(menu: PesMenu, half: String) -> void:
	menu.show_film(half + "/words", false)
	for name: String in _moving():
		menu.show_film("%s/%s" % [half, name], false)

static func _moving() -> Array:
	var names := [EMPTY_PITCH] + range(14).map(concept)
	for bar: Array in BARS.values():
		names += range(3).map(of_bar.bind(bar[2]))
	return names + ADVANCED.slice(1).map(func(name: String) -> String: return ADVANCED_FILM % name)

# PES numbers its films of the styles' choices through, from 1.
static func concept(choice: int) -> String:
	const NAMES: Array[String] = ["transitionCounter", "transitionPosession", "buildLong", "buildShort", "attackingAreaSide", "attackingAreaCenter", "positioningFix",
			"positioningFloat", "defenceTypeForecheck", "defenceTypeRetreat", "dfAreaCenter", "dfAreaSide", "dfAgressive", "dfSafety"]
	return "concept%02d%s" % [choice + 1, NAMES[choice]]

static func of_bar(third: int, first: String) -> String:
	return "sliders%02d%s" % [int(first.substr(7, 2)) + third, first.substr(9)]

# --- the pages

func presets() -> Rows:
	var page := Rows.new()
	page.title = func() -> String: return _text(TEXTS_PRESETS[_side()["plan"]])
	page.rows = func() -> Array: return [
		{"label": _text(TEXT_CHANGE), "page": _phases},
		{"label": _text(TEXT_ATTACK), "page": _styles.bind(true)}, {"label": _text(TEXT_DEFENCE), "page": _styles.bind(false)},
		{"label": _text(TEXT_ADVANCED), "page": _advanced}, {"label": _text(Marks.TEXT_MARKS), "page": Marks.marks},
		{"label": _text(TEXT_FLUID), "options": TEXTS_SWITCH.map(_text), "at": int(_preset()["fluid"])}, {"label": _text(TEXT_COPY), "page": _copies}]
	page.changed.connect(func(row: Dictionary) -> void: _orders().fluid(_plan.side, row["at"] == 1))
	page.taken.connect(func(row: Dictionary) -> void: _plan.open_page(row["page"].call(), false))
	return page

# With a fluid formation there are three to change, else the kick-off's alone.
func _phases() -> Rows:
	if not _preset()["fluid"]:
		return _formations(0)
	var page := Rows.new()
	page.title = func() -> String: return _text(TEXT_CHANGE)
	page.rows = func() -> Array: return range(Orders.PHASES.size()).map(
		func(phase: int) -> Dictionary: return {"label": _text(PlanSide.TEXTS_PHASES[phase]), "phase": phase})
	page.on_row = func(row: Dictionary) -> void: page.phase = row["phase"]
	page.taken.connect(func(row: Dictionary) -> void: _plan.open_page(_formations(row["phase"]), false))
	return page

# The pitch shows the one the cursor is on.
func _formations(phase: int) -> Rows:
	var page := Rows.new()
	page.beside = PlanSide.Beside.NOTHING
	page.middle = true
	page.phase = phase
	page.title = func() -> String: return _text(TEXT_CHANGE)
	page.rows = func() -> Array: return _default(phase) + _other_phases(phase) + range(FORMATIONS.size()).map(
		func(which: int) -> Dictionary: return {"label": _long_name(FORMATIONS[which]), "formation": formation(which), "which": which + 1})
	page.on_row = func(row: Dictionary) -> void: page.formation = row["formation"]
	page.taken.connect(func(row: Dictionary) -> void:
		if row.has("which"):
			_orders().formation(_plan.side, phase, row["which"], row["formation"])
		else:
			for place: int in _orders().movable(_plan.side):
				var row_of: int = _side()["place_of"][place]
				_orders().place(_plan.side, place, phase, row["formation"]["position"][row_of], row["formation"]["depth"][row_of], row["formation"]["width"][row_of])
		_plan.leave_page(false))
	return page

func _default(phase: int) -> Array:
	var shape: Dictionary = _side()["standard"][phase]
	return [{"label": "%s %s" % [_long_name(PlanSide.name_of(shape["position"])), _text(TEXT_DEFAULT)], "formation": shape, "which": 0}]

# Of a fluid formation the other two stand before PES's own.
func _other_phases(phase: int) -> Array:
	return range(Orders.PHASES.size()).filter(func(i: int) -> bool: return i != phase and _preset()["fluid"]).map(func(i: int) -> Dictionary:
		var shape: Dictionary = _preset()["phases"][i]
		return {"label": "%s %s" % [_long_name(PlanSide.name_of(shape["position"])), _text(PlanSide.TEXTS_PHASES[i])], "formation": shape.duplicate(true)})

# "4-5-1 ( 4-2-3-1 )": before it the midfield's rows in one.
static func _long_name(rows: String) -> String:
	var counts := rows.split("-")
	var midfield := 0
	for i in range(1, counts.size() - 1):
		midfield += int(counts[i])
	return "%s-%d-%s ( %s )" % [counts[0], midfield, counts[-1], rows]

func formation(which: int) -> Dictionary:
	var places: PackedByteArray = _plan.lists.words(FORMATION_PLACES + PLACE_BYTES * which, ceili(PLACE_BYTES / 4.0)).to_byte_array()
	var shape := {"position": PackedByteArray(Array(_plan.lists.words(FORMATION_POSITIONS + 4 * Orders.ON_PITCH * which, Orders.ON_PITCH))),
			"depth": PackedByteArray(), "width": PackedByteArray()}
	for place in Orders.ON_PITCH:
		shape["depth"].append(places[2 * place])
		shape["width"].append(places[2 * place + 1])
	return shape

func _styles(attack: bool) -> Rows:
	var page := StylesPage.new()
	page.tactics = self
	page.beside = PlanSide.Beside.NOTHING
	page.title = func() -> String: return _text(TEXT_ATTACK if attack else TEXT_DEFENCE)
	page.rows = _style_rows.bind(attack)
	page.changed.connect(_change_style)
	return page

func _style_rows(attack: bool) -> Array:
	var rows := []
	for i in range(ATTACK_STYLES) if attack else range(ATTACK_STYLES, PlanSide.STYLES.size()):
		var texts: Array = PlanSide.STYLES.values()[i]
		rows.append({"label": _text(texts[0]), "options": [_text(texts[1]), _text(texts[2])], "at": _preset()["styles"][i], "style": i})
	for bar: String in ["support"] if attack else ["line", "compactness"]:
		rows.append({"label": _text(BARS[bar][0]), "most": Orders.SLIDER_MOST, "at": _preset()["sliders"][Orders.SLIDERS[bar]], "bar": bar})
	return rows

func _change_style(row: Dictionary) -> void:
	if row.has("bar"):
		_orders().slider(_plan.side, row["bar"], row["at"])
	else:
		_orders().style(_plan.side, row["style"], row["at"])

func _advanced() -> Rows:
	var page := Rows.new()
	page.title = func() -> String: return _text(TEXT_ADVANCED)
	page.rows = func() -> Array: return range(ADVANCED_ICONS.size()).map(func(which: int) -> Dictionary:
		return {"label": _text(TEXTS_ADVANCED[which / 2]) % (which % 2 + 1), "which": which, "icon": ADVANCED_ICONS[which], "value": _text(advanced_row(_preset()["instructions"][which])[2])})
	page.taken.connect(func(row: Dictionary) -> void: _plan.open_page(_advanced_choices(row["which"]), false))
	return page

# The first two are of the attack, the others of the defence; what another of the four has already is left out.
func _advanced_choices(which: int) -> Rows:
	var attack := which < 2
	var page := AdvancedPage.new()
	page.tactics = self
	page.beside = PlanSide.Beside.NOTHING
	page.title = func() -> String: return _text(TEXT_ADVANCED)
	var numbers := [0] + (ATTACK_ORDER if attack else DEFENCE_ORDER)
	page.rows = func() -> Array: return numbers.filter(func(number: int) -> bool:
		return (number == 0 or number == _preset()["instructions"][which] or not _preset()["instructions"].has(number))
	).map(func(number: int) -> Dictionary: return {"label": _text(advanced_row(number)[2]), "number": number})
	page.taken.connect(_take_advanced.bind(which))
	return page

func _take_advanced(row: Dictionary, which: int) -> void:
	var number: int = row["number"]
	if number in ABOUT_A_MAN:
		_plan.open_page(Men.pick(_text(advanced_row(number)[2]), 0, number == ABOUT_AN_OPPONENT, func(place: int) -> void:
			_orders().instruction(_plan.side, which, number, place)
			_plan.leave_page(false)
			_plan.leave_page(false)), false)
		return
	_orders().instruction(_plan.side, which, number, Orders.NOBODY)
	_plan.leave_page(false)

func _copies() -> Rows:
	var page := Rows.new()
	page.title = func() -> String: return _text(TEXT_COPY)
	page.rows = func() -> Array: return range(TEXTS_PRESET_NAMES.size()).filter(func(i: int) -> bool: return i != _side()["plan"]).map(
		func(i: int) -> Dictionary: return {"label": _text(TEXTS_PRESET_NAMES[i]), "preset": i})
	page.taken.connect(func(row: Dictionary) -> void:
		_orders().copy_preset(_plan.side, _side()["plan"], row["preset"])
		_plan.leave_page(false))
	return page

# A list with a moving pitch and its words above it, by the row the cursor is on.
class StylesPage extends Rows:
	var tactics: RefCounted

	func fill() -> void:
		super()
		var row := at_row()
		if row.has("bar"):
			var bar: Array = BARS[row["bar"]]
			var third := 0 if row["at"] <= LOW else 1 if row["at"] <= MIDDLE else 2
			tactics.show_moving(tactics.of_bar(third, bar[2]), row["label"], [bar[1]])
		else:
			var style: int = row["style"]
			var help: int = HELP_ATTACK + 2 * style if style < ATTACK_STYLES else HELP_DEFENCE + 2 * (style - ATTACK_STYLES)
			tactics.show_moving(tactics.concept(2 * style + row["at"]), "%s : %s" % [row["label"], row["options"][row["at"]]], [help + row["at"]])

class AdvancedPage extends Rows:
	var tactics: RefCounted

	func fill() -> void:
		super()
		var number: int = at_row()["number"]
		var words: PackedInt32Array = tactics.advanced_row(number)
		tactics.show_moving(ADVANCED_FILM % ADVANCED[number] if number else EMPTY_PITCH, at_row()["label"] if number else "", [words[3], words[4]].filter(
			func(text: int) -> bool: return text > 0))

func show_moving(film: String, title: String, texts: Array) -> void:
	var half: String = _plan.half().film()
	hide(_plan.menu, half)
	_plan.half().hide_pitch()
	var moving := "%s/%s" % [half, film]
	_plan.menu.show_film("%s/%s" % [half, EMPTY_PITCH], true)
	_plan.menu.show_film(moving, true)
	for i in DOTS.size():
		_plan.menu.set_colour(moving, DOTS.keys()[i], _plan.kit_colour(_plan.side if i == 0 else 1 - _plan.side) / DOTS.values()[i])
	var words := half + "/words"
	_plan.menu.show_film(words, true)
	_plan.menu.play(words, "animeHelp_on" if title else "animeHelp_off")
	var body: String = _plan.broken("\n\n".join(texts.map(_text)), HELP_WIDTH)
	for clip: String in ["animeHelp", "emptyText"]:
		_plan.menu.space_lines(words, clip, LINE_HEIGHT)
	_plan.menu.move_clip(words, "animeHelp", HELP_RAISED)
	_plan.menu.move_clip(words, "emptyText", HELP_RAISED)
	_plan.menu.set_text(words, "tacticsName", title, Page.LEFT, TITLE_SCALE, Page.MATCH_BOLD, "", _plan.colours[Page.DARK])
	_plan.menu.set_text(words, "animeHelp", body if title else "", Page.LEFT, 1.0, Page.PES, "", _plan.colours[Page.DARK])
	_plan.menu.set_text(words, "emptyText", "" if title else body, Page.LEFT, 1.0, Page.PES, "", _plan.colours[Page.DARK])

func advanced_row(number: int) -> PackedInt32Array:
	return _plan.lists.words(ADVANCED_TABLE + number * ADVANCED_WORDS * 4, ADVANCED_WORDS)

func _text(number: int) -> String:
	return _plan.lists.text(number)

func _orders() -> Orders:
	return _plan.orders

func _side() -> Dictionary:
	return _plan.orders.sides[_plan.side]

func _preset() -> Dictionary:
	return _plan.orders.preset(_plan.side)
