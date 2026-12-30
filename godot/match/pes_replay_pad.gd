extends Node
## Hands PES the controllers and the keyboard while a replay runs, a goal's or the pause's, for its Replay Control (docs/re/pes-re-skip.md,
## docs/re/pes-re-match-replay.md). What a button does there is PES's, except Back, which hides the replay bar here. The keys are PES's own; what
## they mean to the coaches rests meanwhile.

signal display_toggled  # Back: PES's "Toggle Display" of the replay bar, a press each

const TRIGGER_MOST := 255
const STICK_MOST := 32767
# XInput's bits. Start is not among them: here it skips the replay (pes_match.gd).
const BUTTONS := {JOY_BUTTON_DPAD_UP: 0x1, JOY_BUTTON_DPAD_DOWN: 0x2, JOY_BUTTON_DPAD_LEFT: 0x4, JOY_BUTTON_DPAD_RIGHT: 0x8, JOY_BUTTON_BACK: 0x20,
	JOY_BUTTON_LEFT_STICK: 0x40, JOY_BUTTON_RIGHT_STICK: 0x80, JOY_BUTTON_LEFT_SHOULDER: 0x100, JOY_BUTTON_RIGHT_SHOULDER: 0x200,
	JOY_BUTTON_A: 0x1000, JOY_BUTTON_B: 0x2000, JOY_BUTTON_X: 0x4000, JOY_BUTTON_Y: 0x8000}
const STICKS: Array[JoyAxis] = [JOY_AXIS_LEFT_X, JOY_AXIS_LEFT_Y, JOY_AXIS_RIGHT_X, JOY_AXIS_RIGHT_Y]
const UPWARDS: Array[int] = [1, -1, 1, -1]  # XInput counts up as positive, Godot down
# PES 2021's keys, as its settings have them: system.conf's name, the key, the button.
const KEYS: Array = [["key-replay-a", KEY_X, JOY_BUTTON_A], ["key-replay-x", KEY_A, JOY_BUTTON_X], ["key-replay-b", KEY_D, JOY_BUTTON_B],
	["key-replay-y", KEY_W, JOY_BUTTON_Y], ["key-replay-lb", KEY_Q, JOY_BUTTON_LEFT_SHOULDER], ["key-replay-rb", KEY_E, JOY_BUTTON_RIGHT_SHOULDER],
	["key-replay-back", KEY_B, JOY_BUTTON_BACK]]
const TRIGGER_KEYS: Array = [["key-replay-lt", KEY_Z], ["key-replay-rt", KEY_C]]
const PAD_KEYS := {KEY_KP_8: JOY_BUTTON_DPAD_UP, KEY_KP_2: JOY_BUTTON_DPAD_DOWN, KEY_KP_4: JOY_BUTTON_DPAD_LEFT, KEY_KP_6: JOY_BUTTON_DPAD_RIGHT}
const STICK_KEYS := {KEY_LEFT: Vector2i(-1, 0), KEY_RIGHT: Vector2i(1, 0), KEY_UP: Vector2i(0, 1), KEY_DOWN: Vector2i(0, -1)}

var _match: Object  # PesMatch, or a test's stand-in
var _wanted: Callable  # whether the replay is the player's to steer
var _keys := {}  # key -> button
var _triggers: Array[Key] = []
var _held := {}  # keys that went down in this replay
var _sent := ""

func setup(of: Object, key_of: Callable, wanted: Callable) -> void:
	_match = of
	_wanted = wanted
	_keys = PAD_KEYS.duplicate()
	for key: Array in KEYS:
		_keys[key_of.call(key[0], key[1])] = key[2]
	_triggers.assign(TRIGGER_KEYS.map(func(key: Array) -> Key: return key_of.call(key[0], key[1])))

func _input(event: InputEvent) -> void:
	if not _wanted.call():
		return
	if event is InputEventKey:
		var key: Key = event.physical_keycode
		if not (_keys.has(key) or key in _triggers or STICK_KEYS.has(key)):
			return
		if event.pressed:
			if _keys.get(key) == JOY_BUTTON_BACK and not event.echo:
				display_toggled.emit()
			_held[key] = true
		else:
			_held.erase(key)
	elif event is not InputEventJoypadButton or not BUTTONS.has(event.button_index):
		return
	elif event.button_index == JOY_BUTTON_BACK and event.pressed:
		display_toggled.emit()
	get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	if not _wanted.call():
		_held.clear()
		_sent = ""
		return
	var now := order()
	if now != _sent:
		_sent = now
		_match.order(now)

# What all controllers and the keys hold now, as the match program takes it.
func order() -> String:
	var buttons := 0
	var triggers: Array[float] = [0.0, 0.0]
	var sticks: Array[float] = [0.0, 0.0, 0.0, 0.0]
	for pad in Input.get_connected_joypads():
		for button: JoyButton in BUTTONS:
			if Input.is_joy_button_pressed(pad, button):
				buttons |= BUTTONS[button]
		triggers[0] += maxf(Input.get_joy_axis(pad, JOY_AXIS_TRIGGER_LEFT), 0.0)
		triggers[1] += maxf(Input.get_joy_axis(pad, JOY_AXIS_TRIGGER_RIGHT), 0.0)
		for axis in STICKS.size():
			sticks[axis] += Input.get_joy_axis(pad, STICKS[axis]) * UPWARDS[axis]
	for key: Key in _held:
		if _keys.has(key):
			buttons |= BUTTONS[_keys[key]]
		if key in _triggers:
			triggers[_triggers.find(key)] = 1.0
		if STICK_KEYS.has(key):
			sticks[0] += STICK_KEYS[key].x
			sticks[1] += STICK_KEYS[key].y
	var words: Array = ["pad", buttons]
	words.append_array(triggers.map(func(value: float) -> int: return roundi(minf(value, 1.0) * TRIGGER_MOST)))
	words.append_array(sticks.map(func(value: float) -> int: return roundi(clampf(value, -1.0, 1.0) * STICK_MOST)))
	return " ".join(words.map(func(word: Variant) -> String: return str(word)))
