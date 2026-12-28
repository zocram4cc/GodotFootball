extends CanvasLayer
## Coach mode for two at one keyboard: the AI plays, the keys give each side's orders (PesMatch.order). F1 shows the keys. The plain lists are ours;
## what an order does is PES's (docs/ports/pes-port-CoachMode.md). An order counts from the frame PES computes next, some tenths of a second
## ahead of the picture.

const LAYER := 90  # above PES's HUD, below the debug overlay
const FONT_SIZE := 15
const MARGIN := Vector2(12, 150)  # below the scoreboard
const WIDTH := 430.0

enum { UP, DOWN, BACK, NEXT, LINE_UP, LINE_DOWN, CHANGE, PLAN, LEAVE, FIRST_INSTRUCTION }
# What system.conf calls the actions, in the order above; the instructions follow.
const ACTIONS: Array[String] = ["up", "down", "back", "next", "line-up", "line-down", "change", "plan", "leave",
		"instruction-1", "instruction-2", "instruction-3", "instruction-4"]
# By place on the keyboard, whatever its layout prints there; system.conf's own count instead. Home, away.
const KEYS: Array[Dictionary] = [
	{KEY_W: UP, KEY_S: DOWN, KEY_A: BACK, KEY_D: NEXT, KEY_E: CHANGE, KEY_R: PLAN, KEY_Q: LEAVE, KEY_X: LINE_UP, KEY_Z: LINE_DOWN,
		KEY_1: FIRST_INSTRUCTION, KEY_2: FIRST_INSTRUCTION + 1, KEY_3: FIRST_INSTRUCTION + 2, KEY_4: FIRST_INSTRUCTION + 3},
	{KEY_UP: UP, KEY_DOWN: DOWN, KEY_LEFT: BACK, KEY_RIGHT: NEXT, KEY_ENTER: CHANGE, KEY_P: PLAN, KEY_BACKSPACE: LEAVE, KEY_PERIOD: LINE_UP, KEY_COMMA: LINE_DOWN,
		KEY_7: FIRST_INSTRUCTION, KEY_8: FIRST_INSTRUCTION + 1, KEY_9: FIRST_INSTRUCTION + 2, KEY_0: FIRST_INSTRUCTION + 3},
]
const HELP_ROWS: Array = [["attack level up, down", [UP, DOWN]], ["preset tactics back, next", [BACK, NEXT]],
	["defensive line up, down", [LINE_UP, LINE_DOWN]],
	["instructions 1 to 4 on, off", [FIRST_INSTRUCTION, FIRST_INSTRUCTION + 1, FIRST_INSTRUCTION + 2, FIRST_INSTRUCTION + 3]],
	["change a man", [CHANGE]], ["sliders, styles, instructions", [PLAN]], ["in a list: take, leave", [CHANGE, LEAVE]]]

const PRESETS := 3  # main, offensive, defensive in PES's own menu
const LEVEL_NAMES: Array[String] = ["-2 all-out defence", "-1", "0", "+1", "+2 all-out attack"]
const POSITIONS: Array[String] = ["GK", "CB", "LB", "RB", "DMF", "CMF", "LMF", "RMF", "AMF", "LWF", "RWF", "SS", "CF"]
const ON_PITCH := 11
# PES's instruction numbers (docs/re/pes-re-tactics.md 6.2; the shown names are inferred there). Those for one man are left out: a list cannot name him.
const INSTRUCTIONS := {0: "none", 1: "hug the touchline", 2: "false nine", 3: "false full-backs", 4: "attacking full-backs", 5: "wing rotation", 6: "tiki-taka",
	7: "centring targets", 8: "defensive", 9: "false wingers", 10: "anchoring", 11: "swarm the box", 12: "deep line", 13: "gegenpress", 14: "tight marking",
	15: "counter target", 16: "wing back"}
const FOR_ATTACK: Array[int] = [0, 1, 2, 3, 4, 5, 6, 7, 9]
const FOR_DEFENCE: Array[int] = [0, 11, 12, 13, 16]
const SLIDER_MOST := 10
# What the plan's list sets: the order's words, the place in PES's bytes, and for a style the names of 0 and 1.
const SLIDERS: Array = [["support", 0], ["line", 2], ["compactness", 3]]
const STYLES: Array = [["attack", "counter", "possession"], ["build-up", "long pass", "short pass"], ["area", "wide", "centre"],
	["positioning", "keep formation", "flexible"], ["defence", "frontline pressure", "all-out"], ["containment", "middle", "wide"],
	["pressure", "aggressive", "conservative"]]

enum List { NONE, OFF, ON, PLAN }

class Bench:
	var list := List.NONE
	var at := 0
	var off := -1  # the place of the man who goes
	var sliders: PackedByteArray  # as the list set them: the frames show it later
	var styles: PackedByteArray
	var instructions: PackedByteArray
	var label := Label.new()

var _match: Object  # PesMatch, or a test's stand-in
var _sides: Array[Bench] = [Bench.new(), Bench.new()]
var _help := Label.new()
var _help_on := false
var _keys: Array[Dictionary] = []  # by side: keycode -> action
var _help_key := KEY_F1

# `file`: system.conf, whose keys count over KEYS.
func setup(of: Object, file: Object = null) -> void:
	_match = of
	_keys = []
	for side in KEYS.size():
		var keys := {}
		for action in ACTIONS.size():
			var said: String = file.value("key-%d-%s" % [side + 1, ACTIONS[action]]) if file else ""
			keys[OS.find_keycode_from_string(said) if said else KEYS[side].find_key(action)] = action
		_keys.append(keys)
	if file and file.value("key-coach"):
		_help_key = OS.find_keycode_from_string(file.value("key-coach"))
	layer = LAYER
	for side in _sides.size():
		_print_with(_sides[side].label)
		_sides[side].label.custom_minimum_size.x = WIDTH
	_sides[0].label.position = MARGIN
	_sides[1].label.set_anchors_and_offsets_preset(Control.PRESET_TOP_RIGHT)
	_sides[1].label.offset_left = -WIDTH - MARGIN.x
	_sides[1].label.offset_top = MARGIN.y
	_print_with(_help)
	_help.set_anchors_and_offsets_preset(Control.PRESET_CENTER_BOTTOM, Control.PRESET_MODE_MINSIZE)
	_help.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_help.grow_vertical = Control.GROW_DIRECTION_BEGIN
	_help.offset_bottom = -MARGIN.x
	_help.text = _help_text(file)
	_help.visible = false

func _print_with(label: Label) -> void:
	var font := SystemFont.new()
	font.font_names = ["monospace"]
	label.add_theme_font_override("font", font)
	label.add_theme_font_size_override("font_size", FONT_SIZE)
	label.add_theme_color_override("font_outline_color", Color.BLACK)
	label.add_theme_constant_override("outline_size", 6)
	add_child(label)

func _unhandled_key_input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key == null or not key.pressed or _match == null:
		return
	if key.physical_keycode == _help_key and not key.echo:
		_help_on = not _help_on
	for side in _keys.size():
		if _keys[side].has(key.physical_keycode):
			press(side, _keys[side][key.physical_keycode])

func _help_text(file: Object) -> String:
	var names := func(side: int, actions: Array) -> String:
		return "  ".join(actions.map(func(action: int) -> String: return OS.get_keycode_string(_keys[side].find_key(action))))
	var lines := ["%-32s%-16s%s" % ["COACH MODE", "team 1", "team 2"]]
	for row: Array in HELP_ROWS:
		lines.append("%-32s%-16s%s" % [row[0], names.call(0, row[1]), names.call(1, row[1])])
	var other := func(name: String, otherwise: String) -> String: return file.value(name) if file and file.value(name) else otherwise
	lines.append("in a list: choose, set          the four keys above")
	lines.append("%s skips the walk-in" % other.call("key-skip", "Space"))
	lines.append("%s these keys   %s match menu   %s debug" % [OS.get_keycode_string(_help_key), other.call("key-menu", "F2"), other.call("key-debug", "F3")])
	return "\n".join(lines)

func press(side: int, what: int) -> void:
	var s := _sides[side]
	if what >= FIRST_INSTRUCTION:
		_order(side, "tactic %d" % (what - FIRST_INSTRUCTION + 1))
		return
	match what:
		LINE_UP, LINE_DOWN:
			_order(side, "line up" if what == LINE_UP else "line down")
			return
		LEAVE:
			s.list = List.NONE
			return
		PLAN:
			_open(s, List.PLAN if s.list != List.PLAN else List.NONE, side)
			return
		CHANGE:
			_pick(s, side)
			return
	if s.list == List.NONE:
		var plan: int = _match.coach()[side]["plan"]
		match what:
			UP: _order(side, "level up")
			DOWN: _order(side, "level down")
			BACK: _order(side, "plan %d" % (posmod(plan - 1, PRESETS) + 1))
			NEXT: _order(side, "plan %d" % (posmod(plan + 1, PRESETS) + 1))
	elif what == UP or what == DOWN:
		s.at = posmod(s.at + (1 if what == DOWN else -1), _choices(s, side).size())
	elif s.list == List.PLAN:
		_change(s, side, 1 if what == NEXT else -1)

func _order(side: int, words: String) -> void:
	_match.order("%d %s" % [side + 1, words])

func _open(s: Bench, list: List, side: int) -> void:
	s.list = list
	s.at = 0
	if list == List.PLAN:
		var now: Dictionary = _match.coach()[side]
		s.sliders = now["sliders"]
		s.styles = now["styles"]
		s.instructions = now["instructions"]

# "Change a man": first who goes, then who comes; then PES has it, for the next stoppage.
func _pick(s: Bench, side: int) -> void:
	match s.list:
		List.OFF:
			s.off = _choices(s, side)[s.at]
			_open(s, List.ON, side)
			if _choices(s, side).is_empty():
				s.list = List.NONE
		List.ON:
			_order(side, "change #%d #%d" % [s.off, _choices(s, side)[s.at]])
			s.list = List.NONE
		_:
			if _match.coach()[side]["changes_left"] > 0:
				_open(s, List.OFF, side)

# What the open list offers: places in the squad, or lines of the plan.
func _choices(s: Bench, side: int) -> Array:
	if s.list == List.PLAN:
		return range(SLIDERS.size() + STYLES.size() + s.instructions.size())
	var men: Array = _match.coach()[side]["men"]
	if s.list == List.OFF:
		return range(mini(ON_PITCH, men.size()))
	return range(ON_PITCH, men.size()).filter(func(place: int) -> bool: return men[place]["may_play"])

func _change(s: Bench, side: int, step: int) -> void:
	var line := s.at
	if line < SLIDERS.size():
		var at: int = SLIDERS[line][1]
		s.sliders[at] = clampi(s.sliders[at] + step, 1, SLIDER_MOST)
		_order(side, "slider %s %d" % [SLIDERS[line][0], s.sliders[at]])
		return
	line -= SLIDERS.size()
	if line < STYLES.size():
		s.styles[line] = 1 - s.styles[line]
		_order(side, "style %s %d" % [STYLES[line][0], s.styles[line]])
		return
	line -= STYLES.size()
	var offered := FOR_ATTACK if line < s.instructions.size() / 2 else FOR_DEFENCE
	s.instructions[line] = offered[posmod(offered.find(s.instructions[line]) + step, offered.size())]
	_order(side, "instruction %d %d" % [line + 1, s.instructions[line]])

func _process(_delta: float) -> void:
	if _match == null:
		return
	var coach: Array = _match.coach()
	var sides: Array = _match.hud()["sides"]
	_help.visible = _help_on and _sides.all(func(s: Bench) -> bool: return s.list == List.NONE)  # there is no room for both
	for side in _sides.size():
		var s := _sides[side]
		s.label.visible = s.list != List.NONE
		if s.label.visible:
			s.label.text = "\n".join(lines(s, side, coach[side], sides[side]))

func lines(s: Bench, side: int, now: Dictionary, hud: Dictionary) -> PackedStringArray:
	var men: Array = now["men"]
	var out := PackedStringArray([
		"%s   attack level %s" % [hud["team"], LEVEL_NAMES[clampi(hud["attack_level"], 0, LEVEL_NAMES.size() - 1)]],
		"preset tactics %d   changes left %d" % [now["plan"] + 1, now["changes_left"]],
	])
	for i in now["instructions"].size():
		if now["instructions"][i] != 0:
			out.append("  %d %s%s" % [i + 1, INSTRUCTIONS.get(now["instructions"][i], "?"), "" if now["instructions_on"][i] else " (off)"])
	for pair: Vector2i in now["waiting"]:
		out.append("  waits: %s for %s" % [_name(men[pair.y]), _name(men[pair.x])])
	if s.list == List.NONE:
		return out
	out.append("")
	out.append({List.OFF: "Who goes off?", List.ON: "Who comes on?", List.PLAN: "Set with back and next:"}[s.list])
	var choices := _choices(s, side)
	for i in choices.size():
		var text := _plan_line(s, choices[i]) if s.list == List.PLAN else "%-4s%s  %d%%" % [
				POSITIONS[men[choices[i]]["position"]] if s.list == List.OFF else "", _name(men[choices[i]]), men[choices[i]]["stamina"]]
		out.append(("> " if i == s.at else "  ") + text)
	return out

static func _name(man: Dictionary) -> String:
	return "%d %s" % [man["shirt"], man["name"]]

static func _plan_line(s: Bench, line: int) -> String:
	if line < SLIDERS.size():
		return "%s %d" % [SLIDERS[line][0], s.sliders[SLIDERS[line][1]]]
	line -= SLIDERS.size()
	if line < STYLES.size():
		return "%s: %s" % [STYLES[line][0], STYLES[line][1 + mini(s.styles[line], 1)]]
	line -= STYLES.size()
	return "instruction %d: %s" % [line + 1, INSTRUCTIONS.get(s.instructions[line], "?")]
