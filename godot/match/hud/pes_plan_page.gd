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

func click(at: Vector2) -> void:
	point(at)
	confirm()

func _preset() -> Dictionary:
	return plan.orders.preset(plan.side)

func _men() -> Array:
	return plan.orders.sides[plan.side]["men"]
