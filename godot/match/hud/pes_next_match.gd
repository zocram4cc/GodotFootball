extends CanvasLayer
## The next match: F2 opens a plain list of the install's teams, Enter has PES end its match and load the two chosen ones
## (PesMatch.order "match HOME AWAY", docs/ports/pes-port-AnyTeams.md). While it is open it takes the keys the coaches use.

signal chosen(home: int, away: int)

const LAYER := 95  # above the coaches' lists
const FONT_SIZE := 18
const MARGIN := 16.0
const ROWS := 15  # shown at once, the chosen one in the middle
const PAGE := 10
const HELP := "Left, Right: side   Up, Down, Page Up, Page Down: team   Enter: play   F2: close"

var _teams: Array[Dictionary] = []  # number, name
var _at: Array[int] = [0, 0]
var _side := 0
var _label := Label.new()
var _list := false  # else the label tells which match comes

## lines: what `pes_match STATE IMAGE --teams` prints.
func setup(lines: String) -> void:
	layer = LAYER
	for line in lines.split("\n", false):
		_teams.append({"number": int(line.get_slice("\t", 0)), "name": line.get_slice("\t", 1)})
	var font := SystemFont.new()
	font.font_names = ["monospace"]
	_label.add_theme_font_override("font", font)
	_label.add_theme_font_size_override("font_size", FONT_SIZE)
	var back := StyleBoxFlat.new()
	back.bg_color = Color(0, 0, 0, 0.8)
	back.set_content_margin_all(MARGIN)
	_label.add_theme_stylebox_override("normal", back)
	add_child(_label)
	visible = false

## A match of these two is on: the list stands on them.
func stand_on(home: int, away: int) -> void:
	visible = visible and _list
	for i in _teams.size():
		if _teams[i]["number"] == home:
			_at[0] = i
		if _teams[i]["number"] == away:
			_at[1] = i

func open() -> void:
	_list = true
	visible = true
	_show(text(), Control.PRESET_CENTER)

func _input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key == null or not key.pressed or _teams.is_empty():
		return
	if key.physical_keycode == KEY_F2:
		if not key.echo:
			_list = not _list
			visible = _list
	elif not _list or not press(key.physical_keycode):
		return
	if _list:
		_show(text(), Control.PRESET_CENTER)
	else:
		_show(coming(), Control.PRESET_BOTTOM_LEFT)
	get_viewport().set_input_as_handled()

func press(key: Key) -> bool:
	match key:
		KEY_LEFT: _side = 0
		KEY_RIGHT: _side = 1
		KEY_UP: _move(-1)
		KEY_DOWN: _move(1)
		KEY_PAGEUP: _move(-PAGE)
		KEY_PAGEDOWN: _move(PAGE)
		KEY_ENTER, KEY_KP_ENTER:
			_list = false  # the label stays until the match is on
			chosen.emit(_teams[_at[0]]["number"], _teams[_at[1]]["number"])
		_: return false
	return true

func _move(by: int) -> void:
	_at[_side] = posmod(_at[_side] + by, _teams.size())

func coming() -> String:
	return "NEXT MATCH: %s - %s" % [_teams[_at[0]]["name"], _teams[_at[1]]["name"]]

# The list stands in the middle, the notice in the corner.
func _show(words: String, where: Control.LayoutPreset) -> void:
	_label.text = words
	_label.set_anchors_and_offsets_preset(where, Control.PRESET_MODE_MINSIZE)

func text() -> String:
	var out := PackedStringArray(["NEXT MATCH", "", "  %-34s  %-34s" % ["HOME" + (" <" if _side == 0 else ""), "AWAY" + (" <" if _side == 1 else "")]])
	for row in ROWS:
		var offset := row - ROWS / 2
		out.append("  ".join([0, 1].map(func(side: int) -> String:
			var team := _teams[posmod(_at[side] + offset, _teams.size())]
			return "%s %-3d %-30s" % [">" if offset == 0 else " ", team["number"], team["name"].left(30)])))
	out.append_array(["", HELP])
	return "\n".join(out)
