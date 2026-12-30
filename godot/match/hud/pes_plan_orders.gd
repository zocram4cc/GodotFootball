extends RefCounted
## What the game plan changes: the plans of both sides as PES has them (PesMatch.coach()), changed here at once and in PES by a coach's order, which it
## takes when the match goes on. The orders' words: docs/ports/pes-port-CoachMode.md, 9a.

const ON_PITCH := 11
const NOBODY := 255
const PHASES: Array[String] = ["kick-off", "attack", "defence"]
const STYLES: Array[String] = ["attack", "build-up", "area", "positioning", "defence", "containment", "pressure"]
const SLIDERS := {"support": 0, "line": 2, "compactness": 3}  # their bytes in the plan (apps/pes_match_coach.cpp, kSliderWords)
const AT_SHORT_KICKS: Array[int] = [1, 2]  # kinds of taker
const SLIDER_MOST := 10

var sides: Array = []
var before_match := false
var _match: Object

func _init(of: Object) -> void:
	_match = of
	sides = of.coach().duplicate(true)

## A formation's rows as those of the men: PES keeps them by place, and which of them is a man's says "place_of".
static func by_man(side: Dictionary, formation: Dictionary) -> Dictionary:
	var places: PackedByteArray = side["place_of"]
	var out := {}
	for key: String in formation:
		var rows := PackedByteArray()
		for man in ON_PITCH:
			rows.append(formation[key][places[man]])
		out[key] = rows
	return out

## How the men stand in a phase; without a fluid formation always as at the kick-off.
func shape(side: int, phase: int) -> Dictionary:
	var now := preset(side)
	return by_man(sides[side], now["phases"][phase if now["fluid"] else 0])

func preset(side: int) -> Dictionary:
	return sides[side]["presets"][sides[side]["plan"]]

func man(side: int, place: int) -> Dictionary:
	return sides[side]["men"][place]

## The plan as the team brought it; what that is stands here only when PES has answered.
func bring_back(side: int) -> void:
	_order(side, "default")

func use_preset(side: int, plan: int) -> void:
	sides[side]["plan"] = plan
	_order(side, "plan %d" % (plan + 1))

## Two men change places; one of them from the bench: a substitution, if PES has one left. False: not allowed.
## Before a match a man of the bench just takes the place; in it that is a substitution.
func swap(side: int, one: int, other: int) -> bool:
	var on := mini(one, other)
	var bench := maxi(one, other)
	if on == bench or on >= ON_PITCH:
		return false
	if bench >= ON_PITCH and not before_match:
		if not man(side, bench)["may_play"] or sides[side]["changes_left"] == 0:
			return false
		sides[side]["changes_left"] -= 1
		man(side, on)["may_play"] = false
		man(side, on)["went_off"] = true
		man(side, bench)["came_on"] = true
	if bench < ON_PITCH:
		var places: PackedByteArray = sides[side]["place_of"]
		var place := places[on]
		places[on] = places[bench]
		places[bench] = place
		sides[side]["place_of"] = places
	else:
		var men: Array = sides[side]["men"]
		var held: Dictionary = men[on]
		men[on] = men[bench]
		men[bench] = held
	_order(side, "%s #%d #%d" % ["change" if bench >= ON_PITCH and not before_match else "swap", on, bench])
	return true

## One of PES's formations, by its number in PES's list from 1, or its "Default" (0); shape: its positions and places.
func formation(side: int, phase: int, which: int, shape: Dictionary) -> void:
	preset(side)["phases"][phase] = shape.duplicate(true)
	_order(side, "%s formation %d %s" % [_in(side), which, PHASES[phase]])

## phase -1: all three.
func place(side: int, at: int, phase: int, position: int, depth: int, width: int) -> void:
	stand(side, at, phase, position, depth, width)
	_order(side, "%s place #%d %d %d %d%s" % [_in(side), at, position, depth, width, "" if phase < 0 else " " + PHASES[phase]])

## As place(), here alone: a man while he is being moved.
func stand(side: int, at: int, phase: int, position: int, depth: int, width: int) -> void:
	var row: int = sides[side]["place_of"][at]
	for of in range(PHASES.size()) if phase < 0 else [phase]:
		var formation: Dictionary = preset(side)["phases"][of]
		for value: Array in [["position", position], ["depth", depth], ["width", width]]:
			var bytes: PackedByteArray = formation[value[0]]
			bytes[row] = value[1]
			formation[value[0]] = bytes

## The setting freehand: any man in any position anywhere. PES else keeps the man in place 0 in goal and moves only the others.
func freehand(side: int) -> bool:
	return sides[side].get("freehand", false)

## The places a whole formation is put to, man by man.
func movable(side: int) -> Array:
	return range(0 if freehand(side) else 1, ON_PITCH)

func style(side: int, which: int, value: int) -> void:
	_set_byte(preset(side), "styles", which, value)
	_order(side, "%s style %s %d" % [_in(side), STYLES[which], value])

func slider(side: int, name: String, value: int) -> void:
	_set_byte(preset(side), "sliders", SLIDERS[name], value)
	_order(side, "%s slider %s %d" % [_in(side), name, value])

func instruction(side: int, which: int, number: int, about: int) -> void:
	_set_byte(preset(side), "instructions", which, number)
	_set_byte(preset(side), "instruction_men", which, about)
	_order(side, "%s instruction %d %d%s" % [_in(side), which + 1, number, "" if about == NOBODY else " #%d" % about])

## Another plan's three presets in place of ours.
func take_presets(side: int, presets: Array) -> void:
	var used: int = sides[side]["plan"]
	for plan in presets.size():
		sides[side]["plan"] = plan  # the orders name the preset they are for
		var new: Dictionary = presets[plan]
		fluid(side, new["fluid"])
		for phase in PHASES.size() if new["fluid"] else 1:
			var shape: Dictionary = new["phases"][phase]
			for at: int in movable(side):
				var row: int = sides[side]["place_of"][at]
				place(side, at, phase, shape["position"][row], shape["depth"][row], shape["width"][row])
		for which in STYLES.size():
			style(side, which, new["styles"][which])
		for name: String in SLIDERS:
			slider(side, name, new["sliders"][SLIDERS[name]])
		for which in new["instructions"].size():
			instruction(side, which, new["instructions"][which], new["instruction_men"][which])
	sides[side]["plan"] = used

func fluid(side: int, on: bool) -> void:
	preset(side)["fluid"] = on
	_order(side, "%s fluid %s" % [_in(side), "on" if on else "off"])

func mark(side: int, own: int, theirs: int) -> void:
	_set_byte(preset(side), "marks", own, theirs)
	_order(side, "%s mark #%d %s" % [_in(side), own, "none" if theirs == NOBODY else "#%d" % theirs])

func copy_preset(side: int, from: int, to: int) -> void:
	sides[side]["presets"][to] = sides[side]["presets"][from].duplicate(true)
	_order(side, "copy %d %d" % [from + 1, to + 1])

func captain(side: int, at: int) -> void:
	sides[side]["captain"] = at
	_order(side, "captain #%d" % at)

## The short free kick and the second man at it are two men: PES gives the other task to the best of the rest (0x1408E3040).
func taker(side: int, kind: int, at: int) -> void:
	_set_byte(sides[side], "takers", kind, at)
	var other := AT_SHORT_KICKS[1 - AT_SHORT_KICKS.find(kind)] if kind in AT_SHORT_KICKS else -1
	if other >= 0 and sides[side]["takers"][other] == at:
		var rest := range(ON_PITCH).filter(func(place: int) -> bool: return place != at)
		rest.sort_custom(func(one: int, two: int) -> bool: return man(side, one)["duty"][other] > man(side, two)["duty"][other])
		_set_byte(sides[side], "takers", other, rest[0])
	_order(side, "taker %d #%d" % [kind, at])

func joiner(side: int, which: int, at: int) -> void:
	_set_byte(sides[side], "joiners", which, at)
	_order(side, "join %d %s" % [which + 1, "none" if at == NOBODY else "#%d" % at])

## what: "level", "preset" or "trap".
## How many orders stand before the match; what lineup() goes back to.
func given_before() -> int:
	return _match.orders.size()

## PES's Simple Settings, before a match only: PES makes the style's preset tactics and picks the men.
func simple(side: int, choice: int, from: int) -> void:
	var made: Array = _match.simple(side, choice, from)
	if made.is_empty():
		push_error("the match program gives no plans")
		return
	sides[side] = made[side]

## PES's Auto Lineup Select, before a match only: PES picks the men, their captain and takers.
func lineup(side: int, option: int, from: int) -> void:
	var made: Array = _match.lineup(side, option, from)
	if made.is_empty():
		push_error("the match program gives no plans")
		return
	for key: String in ["men", "captain", "takers", "joiners", "lineup"]:
		sides[side][key] = made[side][key]

func automatic(side: int, what: String, on: bool) -> void:
	sides[side]["auto_" + what] = on
	_order(side, "auto %s %s" % [what, "on" if on else "off"])

func automatic_changes(side: int, how: int) -> void:
	sides[side]["auto_changes"] = how
	_order(side, "auto changes %d" % how)

func _in(side: int) -> String:
	return "in %d" % (sides[side]["plan"] + 1)

func _order(side: int, words: String) -> void:
	_match.order("%d %s" % [side + 1, words])

static func _set_byte(of: Dictionary, name: String, at: int, value: int) -> void:
	var bytes: PackedByteArray = of[name]
	bytes[at] = value
	of[name] = bytes
