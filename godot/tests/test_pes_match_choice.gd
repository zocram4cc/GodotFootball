extends SceneTree
## What the menu before a match offers and orders (match/hud/pes_match_choice.gd), on lists of its own instead of an install's. Exit 0/1.

const Choice := preload("res://match/hud/pes_match_choice.gd")
const PROGRAM := "team\t701\tOne\t0:ff0000:00ff00,3:0000ff:ffffff\t80\t90,80,70,9\nteam\t702\tTwo\t0:000000:000000\t65535\t50,50,50,2\nteam\t703\tThree\t\t7\t50,50,50,2\n" \
		+ "setting\tminutes\t10\nsetting\tlevel\t6\nsetting\tseason\t1\nsetting\tweather\t0\nsetting\tstadium\t29\nsetting\tball\t4\nsetting\thome-condition\t5\n" \
		+ "men\t701\t1\t70101 1 190 - Keeper\t70102 23 175 0aff Two words\n" + "stadium\t29\t1\t0\nstadium\t80\t1\t1\nstadium\t7\t0\t0\n"

## Stands in for PesMatchLists: texts are their numbers, tables small ones.
class Lists:
	func balls() -> Array: return [{"number": 1, "name": "B1"}, {"number": 4, "name": "B4"}]
	func stadiums() -> Array: return [{"number": 29, "name": "S29"}, {"number": 80, "name": "S80"}, {"number": 7, "name": "S7"}]
	func leagues() -> Array: return [{"competition": 9, "flag": 236, "name": "L", "teams": PackedInt32Array([701, 702])}, {"competition": 8, "flag": 0, "name": "M", "teams": PackedInt32Array([703, 999])}]
	func text(number: int) -> String: return "t%x" % number
	func words(address: int, count: int) -> PackedInt32Array:
		var out := PackedInt32Array()
		match address:
			Choice.MINUTES: out = PackedInt32Array([5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 20, 25, 30])
			Choice.SUBSTITUTIONS: out = PackedInt32Array([0, 1, 2, 3, 3, 4, 5, 6])
			Choice.EXTRA_SUBSTITUTIONS: out = PackedInt32Array([0, 0, 0, 0, 1, 0, 0, 0])
			Choice.SEASON_WEATHER:
				for row in [[2, 3, 0], [0, 3, 0], [0, 0, 0], [0, 1, 1], [0, 1, 2], [1, 3, 0], [1, 0, 0], [1, 1, 1], [1, 1, 2], [1, 2, 2]]:
					out.append_array(PackedInt32Array(row + [100 + row[0], 200 + row[1]]))
			_:
				out.resize(count)
		return out

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _setting(order: String, name: String) -> String:
	var words := order.split(" ")
	var at := words.find(name)
	return words[at + 1] if at >= 0 else ""

func _check_packs() -> void:
	var packs := [{"name": "The Bar & Lounge", "slot": 80, "path": "/p"}]
	var choice := Choice.new()
	choice.setup(Lists.new(), PROGRAM, {}, packs)
	choice.set_team(0, 701)
	choice.set_team(1, 703)
	check([_setting(choice.order(), "stadium"), _setting(choice.order(), "stadium-pack")], ["29", ""], "PES's stadium without a pack")
	for i in 3:
		choice.step(choice.surroundings[Choice.STADIUM], 1)
	var order := choice.order()
	check([_setting(order, "stadium"), _setting(order, "stadium-pack").uri_decode()], ["80", "The Bar & Lounge"], "a pack stands in for PES's number 80")
	check(order.split(" ").size() % 2, 1, "its name is one word of the order")
	check(choice.changed()["stadium-pack"], "The Bar & Lounge", "it is kept by name")
	choice = Choice.new()
	choice.setup(Lists.new(), PROGRAM, {"stadium-pack": "The Bar & Lounge"}, packs)
	check(choice.stadium(), 80, "the kept one is offered first")

func _initialize() -> void:
	_check_packs()
	var choice := Choice.new()
	choice.setup(Lists.new(), PROGRAM)
	check(choice.leagues.map(func(l: Dictionary) -> Array: return l["teams"]), [[701, 702], [703]], "a league holds the teams PES has")
	choice.set_team(0, 701)
	choice.set_team(1, 703)
	check(choice.kits(0).map(func(k: Dictionary) -> int: return k["number"]), [0, 3], "a team's kits")
	check([choice.men(0), choice.captain(0)], [[{"number": 70101, "shirt": 1, "height": 190, "look": "-", "name": "Keeper"}, {"number": 70102, "shirt": 23, "height": 175, "look": "0aff", "name": "Two words"}], 1], "a team's eleven")
	check(choice.men(1), [], "a team without a line-up on file")
	check(choice.teams[701]["strength"], [90, 80, 70, 9], "strengths")
	check(choice.kits(1).size(), 1, "a team without kits on file still wears its first")

	var order := choice.order()
	check(order.begins_with("match 701 703 "), true, "the teams come first: " + order)
	check([_setting(order, "minutes"), _setting(order, "stadium"), _setting(order, "ball"), _setting(order, "level")], ["10", "29", "4", "6"], "it starts from what PES had")

	choice.step(choice.settings[Choice.TIME], 1)
	choice.step(choice.settings[Choice.BALL], 1)  # past the last ball: the random one
	order = choice.order()
	check(_setting(order, "minutes"), "11", "one step on")
	check(_setting(order, "ball") in ["1", "4"], true, "a random ball is one of the list")
	choice.step(choice.settings[Choice.BALL], 1)
	check(_setting(choice.order(), "ball"), "1", "around the end")

	var weather: Dictionary = choice.surroundings[Choice.WEATHER]
	check(weather["options"].size(), 9, "no snow where the stadium has none")
	choice.pick(choice.surroundings[Choice.STADIUM], 1)
	check(choice.surroundings[Choice.WEATHER]["options"].size(), 10, "snow in a stadium that has it")
	choice.pick(choice.surroundings[Choice.WEATHER], 9)
	order = choice.order()
	check([_setting(order, "season"), _setting(order, "weather"), _setting(order, "night"), _setting(order, "pitch")], ["1", "2", "1", "2"], "snow in winter on a wet pitch; stadium 80 is played in at night")
	choice.pick(choice.surroundings[Choice.STADIUM], 0)
	check(int(_setting(choice.order(), "weather")) < 2, true, "the snow is gone with the stadium")
	choice.pick(choice.surroundings[Choice.STADIUM], 2)
	choice.pick(choice.surroundings[Choice.WEATHER], 0)
	for i in 50:
		if _setting(choice.order(), "weather") != "0":
			check(false, true, "it never rains in a stadium without rain")
			break

	choice.pick(choice.surroundings[Choice.STADIUM], 3)
	check(_setting(choice.order(), "stadium") in ["29", "80", "7"], true, "a random stadium")
	choice.step(choice.surroundings[Choice.STADIUM], 1)
	check([_setting(choice.order(), "stadium"), choice.stadium()], ["80", 80], "the home team's own ground")
	check(choice.changed().get("stadium"), "", "the home team's own ground is no stadium's number")
	choice.set_team(0, 702)
	check([choice.surroundings[Choice.STADIUM]["options"].size(), choice.surroundings[Choice.STADIUM]["at"]], [4, 0], "a team without one: the entry is gone")
	check([_setting(choice.order(), "entrance-scene"), _setting(choice.order(), "ending-scene")], ["0", "0"], "PES chooses its scenes unless asked")
	var kept := Choice.new()
	kept.setup(Lists.new(), PROGRAM, {"entrance-scene": 0x10028, "entrance-cup": 0x17, "entrance-stage": 5, "ending-scene": 12345, "minutes": 10})
	check(kept.changed(), {}, "what the file said and nobody touched is not written back")
	kept.set_team(0, 701)
	kept.set_team(1, 702)
	order = kept.order()
	check(["entrance-scene", "entrance-cup", "entrance-stage", "ending-scene", "minutes"].map(func(n: String) -> String: return _setting(order, n)),
			[str(0x10028), str(0x17), "5", "0", "10"], "the file's values count over PES's; an unknown scene is PES's choice")
	kept.step(kept.settings[Choice.ENTRANCE], 1)
	check([_setting(kept.order(), "entrance-scene"), _setting(kept.order(), "entrance-stage")], [str(0x10027), "1"], "the next one is no final")
	check(kept.changed(), {"entrance-scene": str(0x10027), "entrance-cup": _setting(kept.order(), "entrance-cup"), "entrance-stage": "1"}, "the stepped row alone is written")
	check(_setting(choice.order(), "all-styles"), "0", "playing styles count where PES allows them unless asked")
	var styles := Choice.new()
	styles.setup(Lists.new(), PROGRAM, {"all-styles": 1})
	styles.set_team(0, 701)
	styles.set_team(1, 702)
	check(_setting(styles.order(), "all-styles"), "1", "the file's choice stands in the menu")
	styles.step(styles.settings[Choice.ALL_STYLES], 1)
	check([_setting(styles.order(), "all-styles"), styles.changed()], ["0", {"all-styles": "0"}], "switched off in the menu, and written")
	check([_setting(choice.order(), "referee"), _setting(choice.order(), "assistant-2")], ["0", "0"], "PES draws the officials unless asked")
	var staff := Choice.new()
	staff.setup(Lists.new(), PROGRAM, {"referee": 8})
	staff.set_team(0, 701)
	staff.set_team(1, 702)
	check([_setting(staff.order(), "referee"), staff.settings[Choice.REFEREE]["options"].size()], ["8", 36], "the file's referee stands in the menu, one of 35 or a random one")
	for i in 8:
		staff.step(staff.settings[Choice.ASSISTANT_1], 1)
	check(_setting(staff.order(), "assistant-1"), "9", "nobody serves twice: the referee is stepped over")
	staff.step(staff.settings[Choice.ASSISTANT_1], -1)
	check([_setting(staff.order(), "assistant-1"), staff.changed()], ["7", {"assistant-1": "7"}], "backwards too, and written")
	for i in 7:
		staff.step(staff.settings[Choice.ASSISTANT_1], -1)
	check(_setting(staff.order(), "assistant-1"), "0", "two may both be random")
	var easier := Choice.new()
	easier.setup(Lists.new(), PROGRAM.replace("level\t6", "level\t5"))
	easier.set_team(0, 701)
	easier.set_team(1, 702)
	easier.step(easier.settings[Choice.LEVEL], 1)
	check(_setting(easier.order(), "level"), "6", "Legend is offered whatever the level was before")
	check([_setting(choice.order(), "freehand"), choice.plan_options().has("--freehand")], ["0", true], "PES's limits on formations hold unless asked")
	var free := Choice.new()
	free.setup(Lists.new(), PROGRAM)
	free.set_team(0, 701)
	free.set_team(1, 702)
	free.step(free.settings[Choice.FREEHAND], 1)
	var for_the_plan := free.plan_options()
	check([_setting(free.order(), "freehand"), for_the_plan[for_the_plan.find("--freehand") + 1], free.changed()], ["1", "1", {"freehand": "1"}],
			"switched on in the menu: for the match, for the plan made before it, and written")
	for which: String in ["entrance", "ending"]:
		var names := Choice.Cutscenes.options(which).map(func(o: Dictionary) -> String: return o["text"])
		check(names.size(), Array(names).reduce(func(seen: Array, n: String) -> Array: return seen if n in seen else seen + [n], []).size(), "no name twice: " + which)
	print("choices checked")
	quit(1 if failures else 0)
