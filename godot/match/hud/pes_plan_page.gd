extends RefCounted
## One page of PES's game plan: what stands in a team's half, and what keys and mouse do there. pes_game_plan.gd keeps a pile of them for each team.

const Page := preload("res://match/hud/pes_menu_page.gd")
const PlanSide := preload("res://match/hud/pes_plan_side.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")

var any_phase := false  # shows whichever phase of a fluid formation is turned to
var plan: Object  # pes_game_plan.gd

## Which film stands below the pitch (pes_game_plan.gd, BELOW); none: "".
func below() -> String:
	return ""

func fill() -> void:
	pass

func move(_across: int, _down: int) -> void:
	pass

func confirm() -> void:
	pass

## False: nothing of its own to leave, so the page is left.
func back() -> bool:
	return false

func point(_at: Vector2) -> void:
	pass

## The man whose pages open; -1: none.
func man_at_hand() -> int:
	return -1

## Freehand: confirm is pressed; true: the page waits to see whether it is held.
func press() -> bool:
	return false

func lift() -> void:  # what was pressed or dragged is let go
	pass

func tick() -> void:  # each of PES's 60 pictures a second
	pass

## A man is being moved about the pitch (freehand).
func editing() -> bool:
	return false

## A man could be moved about now: the man at hand.
func can_edit() -> bool:
	return false

func start_edit() -> void:
	pass

func turn(_by: int) -> void:  # the position of the man being moved, on through PES's thirteen
	pass

func commit() -> void:  # the man being moved stands; the order goes out
	pass

func click(at: Vector2) -> void:
	point(at)
	confirm()

func _preset() -> Dictionary:
	return plan.orders.preset(plan.side)

func _men() -> Array:
	return plan.orders.sides[plan.side]["men"]
