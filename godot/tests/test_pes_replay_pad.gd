extends SceneTree
## The keyboard as PES's controller in a replay (match/pes_replay_pad.gd) against a stand-in for the match. Exit 0/1.

class Match:
	var orders: Array[String] = []
	func order(text: String) -> void:
		orders.append(text)

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var played := Match.new()
	var state := {"replay": true}  # a lambda keeps its own copy of a local
	var pad := preload("res://match/pes_replay_pad.gd").new()
	root.add_child(pad)
	await process_frame  # from here on it is in the tree
	pad.set_process(false)  # the test calls it
	pad.setup(played, func(name: String, key: Key) -> Key: return KEY_J if name == "key-replay-y" else key, func() -> bool: return state["replay"])
	var press := func(key: Key, down := true) -> void:
		var event := InputEventKey.new()
		event.physical_keycode = key
		event.pressed = down
		pad._input(event)
	var sent := func() -> Array:
		played.orders.clear()
		pad._process(0.0)
		return played.orders.duplicate()

	check(sent.call(), ["pad 0 0 0 0 0 0 0"], "at rest")
	press.call(KEY_A)
	check(sent.call(), ["pad 16384 0 0 0 0 0 0"], "A is the controller's X")
	check(sent.call(), [], "what stays the same is not sent again")
	press.call(KEY_C)
	press.call(KEY_UP)
	press.call(KEY_LEFT)
	check(sent.call(), ["pad 16384 0 255 -32767 32767 0 0"], "with the right trigger and the stick")
	press.call(KEY_RIGHT)
	press.call(KEY_A, false)
	check(sent.call(), ["pad 0 0 255 0 32767 0 0"], "left and right together are the middle")
	press.call(KEY_W)
	check(sent.call(), [], "a key that system.conf replaced")
	press.call(KEY_J)
	check(sent.call(), ["pad 32768 0 255 0 32767 0 0"], "the key it names")

	state["replay"] = false
	check(sent.call(), [], "nothing outside a replay")
	press.call(KEY_A)
	state["replay"] = true
	check(sent.call(), ["pad 0 0 0 0 0 0 0"], "a key held from before does not count")
	quit(1 if failures else 0)
