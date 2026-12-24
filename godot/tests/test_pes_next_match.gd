extends SceneTree
## The list for the next match (match/hud/pes_next_match.gd): which two teams each key leads to, and that it takes keys only while open. Exit 0/1.

const TEAMS := "701\t/3/\n702\t/a/\n703\t/aco/\n704\t/adv/\n"

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var next := preload("res://match/hud/pes_next_match.gd").new()
	root.add_child(next)
	await process_frame  # until then it is not in the tree
	next.setup(TEAMS)
	next.stand_on(702, 704)
	var got: Array = []
	next.chosen.connect(func(home: int, away: int) -> void: got.append([home, away]))
	var tap := func(code: Key) -> void:
		var key := InputEventKey.new()
		key.physical_keycode = code
		key.pressed = true
		next._input(key)
	tap.call(KEY_ENTER)
	check(got, [], "Enter while closed")
	tap.call(KEY_F2)
	check(next.visible, true, "F2 opens it")
	tap.call(KEY_ENTER)
	check(got, [[702, 704]], "it begins with the teams that play")
	check([next.visible, next._label.text.get_slice("\n", 0)], [true, "NEXT MATCH: /a/ - /adv/"], "Enter tells which match comes")
	next.stand_on(702, 704)
	check(next.visible, false, "nothing left when it is on")
	tap.call(KEY_F2)
	tap.call(KEY_UP)
	tap.call(KEY_UP)  # past the first: the last
	tap.call(KEY_RIGHT)
	tap.call(KEY_DOWN)  # past the last: the first
	tap.call(KEY_ENTER)
	check(got.back(), [704, 701], "up and down on either side, around the ends")
	tap.call(KEY_F2)
	tap.call(KEY_F2)
	check(next.visible, false, "F2 closes it")
	quit(1 if failures else 0)
