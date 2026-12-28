extends SceneTree
## Which controller may stand where (match/hud/pes_sides.gd).

const Sides := preload("res://match/hud/pes_sides.gd")
var _failed := false

func check(found: Variant, wanted: Variant, what: String) -> void:
	if found != wanted:
		_failed = true
		printerr("%s: %s, not %s" % [what, found, wanted])

func _init() -> void:
	var connected: Array[int] = []
	var sides := Sides.new()
	sides.pads = func() -> Array[int]: return connected
	check(sides.boxes(), 1, "the keyboard has a box without a controller")
	check(sides.team_of(0), -1, "a controller that is not there coaches nobody")
	connected.assign([3, 5, 9])
	check([3, 5, 9, 4].map(sides.team_of), [0, 1, -1, -1], "first home, second away, the third none")
	check(sides.move(2, -1), false, "a side with Coach Mode takes one controller")
	check(sides.move(0, -1), false, "there is nothing beyond home")
	check(sides.move(0, 1), true, "home to the middle")
	check(sides.move(2, -1), true, "the side left is free")
	check([3, 5, 9].map(sides.team_of), [-1, 1, 0], "after the change")
	check(sides.move(3, 1), false, "a box without a controller stands still")
	connected.assign([9])
	check(sides.team_of(9), -1, "the first box keeps its place, whoever holds it")
	check(sides.move(0, -1), true, "a controller that is gone keeps no side")
	connected.assign([9, 3, 5])
	check([9, 3, 5].map(sides.team_of), [0, 1, -1], "back again, the later one makes room")
	print("sides checked")
	quit(1 if _failed else 0)
