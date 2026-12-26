extends RefCounted
## Both teams' plans before their match is loaded, in the place of PesMatch for the game plan's page: PES's own from a run of the match program, and the
## orders given meanwhile, which count from the kick-off.

var teams: Array[int]
var orders: Array[String] = []
var run: PackedStringArray    # the match program's words the sides came of
var condition_seed: int       # the match has to roll the men's conditions from it
var _sides: Array
var _colours: Array[Color]
var _plans: Callable

## sides: PesMatch.plans(). colours: the first of each side's strip. plans: PesMatch.plans() of these teams with a list of orders.
func _init(of_teams: Array[int], sides: Array, colours: Array[Color], plans: Callable) -> void:
	teams = of_teams
	_sides = sides
	_colours = colours
	_plans = plans

## PES's Auto Lineup Select: after the first `from` orders, `side` with its option (0: none, what stood there before). The sides that come of it;
## empty when the match program gives none.
func lineup(side: int, option: int, from: int) -> Array:
	return _choose(side, "lineup", option, from)

## PES's Simple Settings: after the first `from` orders, `side` with one of its choices, 1 to 11.
func simple(side: int, choice: int, from: int) -> Array:
	return _choose(side, "simple", choice, from)

func _choose(side: int, what: String, value: int, from: int) -> Array:
	orders.resize(from)
	if value > 0:
		orders.append("%d %s %d" % [side + 1, what, value])
	return _plans.call(orders)

func coach() -> Array:
	return _sides

func order(text: String) -> void:
	orders.append(text)

func hud() -> Dictionary:
	return {"sides": _colours.map(func(colour: Color) -> Dictionary: return {"first_colour": colour})}

## What the page made of them, for when it is opened again.
func keep(sides: Array) -> void:
	_sides = sides
