extends SceneTree
## The coaches' keys and lists (match/hud/pes_coach.gd) against a stand-in for the match: which order each key gives. Exit 0/1.

class Match:
	var orders: Array[String] = []
	var men: Array = []
	func _init() -> void:
		for i in 14:
			men.append({"shirt": 30 + i, "name": "man %d" % i, "position": mini(i, 12), "stamina": 90, "may_play": i != 11})
	func order(text: String) -> void:
		orders.append(text)
	func coach() -> Array:
		var side := {"men": men, "waiting": [Vector2i(3, 12)], "changes_left": 2, "plan": 0, "instructions": PackedByteArray([6, 0, 13, 0]),
			"instructions_on": PackedByteArray([1, 0, 0, 0]), "sliders": PackedByteArray([5, 2, 10, 5, 2]), "styles": PackedByteArray([0, 0, 0, 0, 0, 0, 0])}
		return [side, side.duplicate(true)]
	func hud() -> Dictionary:
		return {"sides": [{"team": "HOME", "attack_level": 4}, {"team": "AWAY", "attack_level": 2}]}

class Keys:
	func value(name: String) -> String:
		return "I" if name == "key-1-up" else ""

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var played := Match.new()
	var coach := preload("res://match/hud/pes_coach.gd").new()
	root.add_child(coach)
	coach.setup(played)
	var at := {"coach": coach}  # a lambda keeps its own copy of a local
	var keys := func(pressed: Array) -> Array:
		played.orders.clear()
		for key: Key in pressed:
			var event := InputEventKey.new()
			event.physical_keycode = key
			event.pressed = true
			at["coach"]._unhandled_key_input(event)
		return played.orders.duplicate()
	check(keys.call([KEY_W, KEY_S, KEY_UP, KEY_DOWN]), ["1 level up", "1 level down", "2 level up", "2 level down"], "attack level")
	check(keys.call([KEY_1, KEY_4, KEY_7, KEY_0]), ["1 tactic 1", "1 tactic 4", "2 tactic 1", "2 tactic 4"], "instructions")
	check(keys.call([KEY_X, KEY_COMMA]), ["1 line up", "2 line down"], "defensive line")
	check(keys.call([KEY_A, KEY_D, KEY_RIGHT]), ["1 plan 3", "1 plan 2", "2 plan 2"], "preset tactics")
	# Off: the third man; on: the first of the bench may not play, so the list begins with the second.
	check(keys.call([KEY_E, KEY_S, KEY_S, KEY_E, KEY_E]), ["1 change #2 #12"], "a change")
	check(keys.call([KEY_ENTER, KEY_BACKSPACE, KEY_UP]), ["2 level up"], "a list left")
	# The second line is the defensive line, already at its most; the fourth the first style.
	check(keys.call([KEY_R, KEY_D, KEY_S, KEY_D, KEY_S, KEY_S, KEY_D, KEY_R]), ["1 slider support 6", "1 slider line 10", "1 style attack 1"], "the plan's list")
	check(keys.call([KEY_P, KEY_UP, KEY_UP, KEY_RIGHT, KEY_P]), ["2 instruction 3 16"], "an instruction")
	keys.call([KEY_E])
	var text: PackedStringArray = coach.lines(coach._sides[0], 0, played.coach()[0], played.hud()["sides"][0])
	check(text.has("  waits: 42 man 12 for 33 man 3"), true, "the waiting change is listed")
	check(text.has("> GK  30 man 0  90%"), true, "the man marked is listed")
	# system.conf's keys count over the built-in ones, and the ones it replaces stop working.
	var own := preload("res://match/hud/pes_coach.gd").new()
	root.add_child(own)
	own.setup(played, Keys.new())
	at["coach"] = own
	check(keys.call([KEY_I, KEY_W, KEY_S]), ["1 level up", "1 level down"], "the file's key for level up, the built-in one for down")
	check(own._help.text.contains("I  S"), true, "the help names them")
	quit(1 if failures else 0)
