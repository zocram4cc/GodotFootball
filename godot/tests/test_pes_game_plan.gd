extends SceneTree
## The game plan's own reckoning (match/hud/pes_plan_*.gd), without an install: how PES names a formation, where a man stands, and what each change does
## to the plan here and orders from PES. Exit 0/1.

const PlanSide := preload("res://match/hud/pes_plan_side.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")
const Offer := preload("res://match/hud/pes_plan_offer.gd")
const NOBODY := Orders.NOBODY

class Match:
	var given: Array[String] = []
	var freehand := false
	func order(text: String) -> void:
		given.append(text)
	func coach() -> Array:
		var men := range(14).map(func(i: int) -> Dictionary: return {"name": "man %d" % i, "may_play": i != 12,
				"duty": PackedByteArray([0, 60 + i, 60 + i, 0, 0, 0, 0])})
		var phase := {"position": PackedByteArray([0, 1, 1, 3, 2, 4, 5, 11, 11, 8, 12]), "depth": PackedByteArray([3, 11, 11, 13, 13, 19, 21, 47, 40, 33, 47]),
				"width": PackedByteArray([52, 64, 40, 88, 16, 61, 41, 61, 52, 51, 44])}
		var preset := {"phases": [phase, phase.duplicate(true), phase.duplicate(true)], "fluid": false, "styles": PackedByteArray([0, 0, 0, 0, 0, 0, 0]),
				"sliders": PackedByteArray([5, 0, 5, 5, 0]), "instructions": PackedByteArray([0, 0, 0, 0]), "instruction_men": PackedByteArray([255, 255, 255, 255])}
		return [{"men": men, "presets": [preset, preset.duplicate(true), preset.duplicate(true)], "plan": 0, "changes_left": 1, "captain": 0,
				"place_of": PackedByteArray(range(11)), "takers": PackedByteArray([0, 8, 9, 0, 0, 0]), "freehand": freehand}]

var failures := 0

# pes_plan_men.gd's page as the game plan would hold it, without PES's films: what keys and mouse do there.
class Sheet extends "res://match/hud/pes_plan_men.gd":
	func fill() -> void:
		pass
	func _under(at: Vector2) -> int:
		for i in range(10, -1, -1):
			if (_pitch_corner() + PlanSide.place(_formation(), i)).distance_to(at) < 5.0:
				return i
		return -1

class Plan:
	var side := 0
	var phase := 0
	var orders: Orders
	func sound(_cue: String) -> void:
		pass
	func refill() -> void:
		pass
	func on_top(_page: RefCounted) -> bool:
		return false

func _sheet(played: Match) -> Sheet:
	var page := Sheet.new()
	page._is_sheet = true
	page._with_bench = true
	page.plan = Plan.new()
	page.plan.orders = Orders.new(played)
	return page

func _hold(page: Sheet) -> void:  # as pes_game_plan.gd does with a confirm that is held
	if not page.press():
		page.confirm()
		return
	for tick in page.HOLD_TICKS:
		page.tick()
	page.lift()

# The setting freehand: the man in place 0 moves like any other, any man takes any position, and a man goes where the keys or the mouse put him.
# Without it a held or dragged man stays where he is.
func _freehand() -> void:
	var played := Match.new()
	played.freehand = true
	var page := _sheet(played)
	_hold(page)
	page.move(0, -1)
	page.move(1, 0)
	page.turn(-1)  # GK back to CF
	page.confirm()
	check(played.given, ["1 in 1 place #0 12 4 54"] as Array[String], "the keeper moved and made a centre-forward")
	played.given.clear()
	var corner: Vector2 = page._pitch_corner()
	page.click(corner + PlanSide.place(page._formation(), 10))
	var to := PlanSide.spot(10, 20)
	page.point(corner + to)
	page.lift()
	check(played.given, ["1 in 1 place #10 12 10 20"] as Array[String], "dragged by the mouse to where it was let go")
	played.given.clear()
	page.click(corner + PlanSide.place(page._formation(), 0))
	page.point(corner + PlanSide.spot(47, 99))
	page.lift()
	check(played.given, ["1 in 1 place #0 12 47 99"] as Array[String], "the first man, in goal at the start, is dragged to the far corner too")
	played.given.clear()
	page.click(corner + PlanSide.place(page._formation(), 10))
	page.lift()
	check(page._held, 10, "a click without a drag takes him up as before")
	check(played.given, [] as Array[String], "and moves nobody")

	var kept := _sheet(Match.new())
	_hold(kept)
	check(kept._held, 0, "without freehand a confirm takes him up, however long it is held")
	kept.move(0, -1)
	check(kept.editing(), false, "and nothing moves him")

	var whole := Match.new()
	whole.freehand = true
	var orders := Orders.new(whole)
	orders.take_presets(0, orders.sides[0]["presets"].duplicate(true))
	check(whole.given.has("1 in 1 place #0 0 3 52 kick-off"), true, "a saved plan moves the first man too")

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	_freehand()
	var played := Match.new()
	var phase: Dictionary = played.coach()[0]["presets"][0]["phases"][0]
	check(PlanSide.name_of(phase["position"]), "4-2-1-3", "a formation's name")
	check(PlanSide.name_of(PackedByteArray([0, 1, 1, 1, 1, 1, 4, 5, 5, 11, 12])), "5-3-2", "a row without a man is left out")
	check(PlanSide.place(phase, 0), PlanSide.KEEPER, "the keeper has a place of his own")
	check(PlanSide.spot(47, 5), PlanSide.AREA.position, "foremost and leftmost")
	check(PlanSide.spot(4, 99), PlanSide.AREA.end, "hindmost and rightmost")

	var orders := Orders.new(played)
	check(orders.swap(0, 3, 12), false, "a man who may not play stays on the bench")
	check(orders.swap(0, 13, 3), true, "a change")
	check(orders.man(0, 3)["name"], "man 13", "the man who came on")
	check(orders.swap(0, 4, 11), false, "no change is left")
	check(orders.swap(0, 1, 2), true, "two men on the pitch")
	orders.use_preset(0, 2)
	orders.style(0, 4, 1)
	orders.slider(0, "line", 7)
	orders.copy_preset(0, 2, 0)
	check(orders.sides[0]["presets"][0]["styles"][4], 1, "the copied preset has the style")
	check(orders.sides[0]["presets"][1]["styles"][4], 0, "the third does not")
	check(played.given, ["1 change #3 #13", "1 swap #1 #2", "1 plan 3", "1 in 3 style defence 1", "1 in 3 slider line 7", "1 copy 3 1"] as Array[String], "the orders")
	check(orders.shape(0, 0)["position"][1], 1, "a man who changed places has the other's position")
	check(orders.sides[0]["place_of"].slice(1, 3), PackedByteArray([2, 1]), "and place")
	orders.taker(0, 1, 9)
	check(orders.sides[0]["takers"].slice(1, 3), PackedByteArray([9, 3]), "the short free kick's two men are two: the best of the rest takes the other task")

	var before := Orders.new(Match.new())
	before.before_match = true
	check(before.swap(0, 3, 12), true, "before a match anybody of the bench may begin")
	check(before.sides[0]["changes_left"], 1, "and it costs no change")
	# Auto Lineup Select: a choice takes the place of the one made on the same page, "Unedited" takes it away.
	var asked: Array[String] = []
	var offer := Offer.new([1, 2] as Array[int], Match.new().coach(), [] as Array[Color], func(orders: Array[String]) -> Array:
		asked.assign(orders)
		return Match.new().coach())
	offer.order("2 captain #3")
	var opened := offer.orders.size()
	offer.lineup(1, 1, opened)
	offer.lineup(1, 3, opened)
	check(asked, ["2 captain #3", "2 lineup 3"] as Array[String], "the last choice alone")
	offer.lineup(1, 0, opened)
	check(asked, ["2 captain #3"] as Array[String], "unedited")
	# Simple Settings: each choice starts from the plan the page was opened with.
	offer.simple(1, 4, opened)
	offer.simple(1, 7, opened)
	check(asked, ["2 captain #3", "2 simple 7"] as Array[String], "the last simple setting alone")

	print("game plan: %d failure(s)" % failures)
	quit(1 if failures else 0)
