extends "res://match/hud/pes_plan_men.gd"
## The marks: both sides stand on the pitch, the other one turned about, without portraits and goalkeepers. First the man of ours is chosen, then whom
## he marks; the side whose turn it is not is pale.

const TEXT_MARKS := 0x110012
const WITHOUT_THE_BALL := 2
const FIRST := 1  # behind the goalkeeper; PES's hand begins there and, on the other side, at the last man
const FRAME := "gmPlanSquareCursorMarkSetting"
const ANCHOR := "gmPlanSquareCursor_0"  # an empty clip in the corner of the pitch
# INF: the rest by PES's pictures.
const FRAME_PLACE := Vector2(-45, -16.5)
const LINE := Color8(45, 200, 185)
const PALE := Color(1, 1, 1, 0.25)

var _own := NOBODY  # who is to mark; nobody yet: he is being chosen

static func marks() -> RefCounted:
	var page := new()
	page._phase = WITHOUT_THE_BALL
	page._at = FIRST
	return page

static func add(menu: PesMenu, half: String) -> void:
	var pitch := half + "/pitch"
	for i in range(FIRST, ON_PITCH):
		var theirs := "%s/theirs/%d" % [half, i]
		menu.add_film_in(pitch, ANCHOR, "", theirs + "/Name", PlanSide.PLAN, "gmPlanPartsNamePitch", false)
		menu.add_film_in(pitch, ANCHOR, "", theirs + "/Position", PlanSide.PLAN, "gmPlanPartsPositionPitch", false)
		menu.add_film_in(theirs + "/Position", "cmnIconPositionGmPlan", "", theirs + "/plate", PlanSide.POSITION_PLATES, "cmnIconPositionGmPlanPitch", false)
		menu.add_film_in(pitch, "gmPlanPartsName_%d" % i, "player_%d" % i, "%s/%d/mark" % [pitch, i], PlanSide.PLAN, FRAME, false)
		menu.move_clip("%s/%d/mark" % [pitch, i], "main", FRAME_PLACE)

static func hide(menu: PesMenu, half: String) -> void:
	for i in ON_PITCH:
		_tint(menu, half, i, Color.WHITE, Color.WHITE, Color.WHITE)
		if i >= FIRST:
			menu.show_film("%s/pitch/%d/mark" % [half, i], false)
			for part: String in ["Name", "Position"]:
				menu.show_film("%s/theirs/%d/%s" % [half, i, part], false)

static func _tint(menu: PesMenu, half: String, i: int, man: Color, face: Color, name: Color) -> void:
	menu.set_colour(half + "/pitch", "player_%d" % i, man)
	menu.set_colour("%s/pitch/%d/Name" % [half, i], "playerImage", face)
	menu.set_colour("%s/pitch/%d/Name" % [half, i], "pitchPlayerName", name)

func fill() -> void:
	_of_other = _own != NOBODY
	_title = func() -> String: return plan.lists.text(TEXT_MARKS)
	super()
	var half: String = plan.half().film()
	for i in ON_PITCH:
		var pale := _of_other and i != _own
		_tint(plan.menu, half, i, Color.TRANSPARENT if i < FIRST else PALE if pale else Color.WHITE, Color.TRANSPARENT,
				Color.TRANSPARENT if _of_other else Color.WHITE)
		plan.menu.show_film("%s/pitch/%d/captain" % [half, i], false)
		if i >= FIRST:
			_show_theirs(i)
	if _own != NOBODY:
		plan.menu.show_film("%s/pitch/%d/mark" % [half, _own], true)
		plan.menu.play("%s/pitch/%d/mark" % [half, _own], "selected")

func man_at_hand() -> int:
	return -1 if _of_other else _at

func _show_theirs(i: int) -> void:
	var men: Array = plan.orders.sides[1 - plan.side]["men"]
	if i >= men.size():
		return
	var film := "%s/theirs/%d" % [plan.half().film(), i]
	var formation: Dictionary = plan.orders.shape(1 - plan.side, _phase)
	var place := PlanSide.turned(PlanSide.place(formation, i))
	var colour := Color.WHITE if _of_other else PALE
	for part: String in ["mask_start", "mask_end", "pitchPlayerName"]:
		plan.menu.move_clip(film + "/Name", part, place)
	plan.menu.move_clip(film + "/Position", "cmnIconPositionGmPlan", place)
	plan.menu.show_film(film + "/Name", _of_other)
	plan.menu.show_film(film + "/Position", true)
	plan.menu.play(film + "/Position", "pitchFigure")
	plan.menu.set_colour(film + "/Position", "cmnIconPositionGmPlan", colour)
	plan.half().show_name(film + "/Name", men[i])
	plan.half().show_plate(film + "/plate", men[i], formation["position"][i])

func _side_shown() -> int:
	return plan.side

func _show_people() -> void:
	if _own == NOBODY:
		super()
		return
	var ours: Dictionary = plan.orders.sides[plan.side]["men"][_own]
	_show_info(0, ours, plan.orders.shape(plan.side, _phase)["position"][_own])
	_show_info(1, _men()[_at], _position(_at))
	_show_figure([ours, _men()[_at]])

func _frame_men() -> void:
	pass

func _marked() -> PackedByteArray:
	return plan.orders.preset(plan.side)["marks"]

# A line from each who marks to whom he marks, or from the one chosen to the man at the hand.
func _shade_pitch() -> void:
	var film: String = plan.half().film() + "/" + DARK
	plan.menu.show_film(film, true)
	var image := Image.create(480, 573, false, Image.FORMAT_RGBA8)
	var ours: Dictionary = plan.orders.shape(plan.side, _phase)
	var theirs: Dictionary = plan.orders.shape(1 - plan.side, _phase)
	var marked := _marked()
	for own in marked.size():
		var whom: int = marked[own] if _own == NOBODY else _at if own == _own else NOBODY
		if whom < ON_PITCH:
			_draw_line(image, PlanSide.place(ours, own), PlanSide.turned(PlanSide.place(theirs, whom)), LINE)
	plan.menu.set_texture(film, "areaPanel_0", ImageTexture.create_from_image(image))

func _may_stand_at(at: int) -> bool:
	return at >= FIRST

func _box(at: int) -> Rect2:
	return plan.menu.box_of("%s/%s/%d/Position" % [plan.half().film(), "theirs" if _of_other else "pitch", at], "cmnIconPositionGmPlan")

func confirm() -> void:
	plan.sound(Page.SOUND_CONFIRM)
	if _own == NOBODY:
		_own = _at
		_at = _marked()[_own] if _marked()[_own] < ON_PITCH else ON_PITCH - 1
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
