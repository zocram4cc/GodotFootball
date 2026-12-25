extends RefCounted
## Both teams' plans before their match is loaded, in the place of PesMatch for the game plan's page: PES's own from a run of the match program, and the
## orders given meanwhile, which count from the kick-off.

var teams: Array[int]
var orders: Array[String] = []
var _sides: Array
var _colours: Array[Color]

## sides: PesMatch.plans(). colours: the first of each side's strip.
func _init(of_teams: Array[int], sides: Array, colours: Array[Color]) -> void:
	teams = of_teams
	_sides = sides
	_colours = colours

func coach() -> Array:
	return _sides

func order(text: String) -> void:
	orders.append(text)

func hud() -> Dictionary:
	return {"sides": _colours.map(func(colour: Color) -> Dictionary: return {"first_colour": colour})}

## What the page made of them, for when it is opened again.
func keep(sides: Array) -> void:
	_sides = sides
