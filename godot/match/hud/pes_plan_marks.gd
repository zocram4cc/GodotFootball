extends "res://match/hud/pes_plan_men.gd"
## The marks: first the man of ours, then whom he marks, for whom the other side stands on the pitch turned about. Lines lead to those marked already.
## PES shows both sides at once, ours pale; here they take turns.

const TEXT_MARKS := 0x110012
const WITHOUT_THE_BALL := 2
const LINE := Color8(255, 255, 255, 220)

var _own := NOBODY  # who is to mark; nobody yet: he is being chosen

static func marks() -> RefCounted:
	var page := new()
	page._phase = WITHOUT_THE_BALL
	return page

func fill() -> void:
	_of_other = _own != NOBODY
	_title = func() -> String: return plan.lists.text(TEXT_MARKS)
	super()

func _frame_men() -> void:
	var marked := _marked()
	if _own == NOBODY:
		for place in marked.size():
			if marked[place] != NOBODY:
				plan.half().framed[place] = "selected"
	elif marked[_own] != NOBODY:
		plan.half().framed[marked[_own]] = "changeable"

func _marked() -> PackedByteArray:
	return plan.orders.preset(plan.side)["marks"]

func _shade_pitch() -> void:
	var film: String = plan.half().film() + "/" + DARK
	plan.menu.show_film(film, true)
	var image := Image.create(480, 573, false, Image.FORMAT_RGBA8)
	var ours: Dictionary = plan.orders.preset(plan.side)["phases"][WITHOUT_THE_BALL]
	var theirs: Dictionary = plan.orders.preset(1 - plan.side)["phases"][WITHOUT_THE_BALL]
	var marked := _marked()
	for place in marked.size():
		if marked[place] < ON_PITCH:
			_draw_line(image, PlanSide.place(ours, place), PlanSide.turned(PlanSide.place(theirs, marked[place])), LINE)
	plan.menu.set_texture(film, "areaPanel_0", ImageTexture.create_from_image(image))

func confirm() -> void:
	plan.sound(Page.SOUND_CONFIRM)
	if _own == NOBODY:
		_own = _at
	else:
		plan.orders.mark(plan.side, _own, NOBODY if _marked()[_own] == _at else _at)
		_at = _own
		_own = NOBODY
	fill()

func back() -> bool:
	if _own == NOBODY:
		return false
	_at = _own
	_own = NOBODY
	plan.sound(Page.SOUND_RETURN)
	fill()
	return true
