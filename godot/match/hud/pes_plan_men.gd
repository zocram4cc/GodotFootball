extends "res://match/hud/pes_plan_page.gd"
## The pages on which a man is pointed at: the team sheet, where he is taken up and put down; one that a setting needs. The hand goes from
## man to man, on the pitch and through the bench.

const INFO := "info"
const HAND := "hand"
const DARK := "dark"
const ON_PITCH := PlanSide.ON_PITCH
const NOBODY := Orders.NOBODY

const ARROW := "common/menu/parts/cmnParamChangeArrow.bin"
const GRAPH := "common/menu/parts/playerGraph.bin"
# What the corners stand for, from the top clockwise; and how wide PES's tiny rectangles there are made for the words.
const TEXTS_FIGURE: Array[int] = [0x15003E, 0x15003D, 0x15001F, 0x15001C, 0x15001D, 0x15003F]
const CORNER_WIDENED := 25.0
const CORNER_SCALE := 0.62  # INF: by PES's picture
const TEXT_SHEET := 0x100032

# From a man's place on the pitch, and from a bench row's corner, to the hand's film. INF: the first by PES's picture; the second is "rect" of a row in
# gmPlanMainChoiceSubstitution.
const HAND_ON_PITCH := Vector2(32, 2)
const HAND_AT_ROW := Vector2(-33, -1)
const ROW_HEIGHT := 42.0
const PITCH_CORNER := Vector2(24, 216)
const BENCH_CORNER := Vector2(528, 224)
const PORTRAIT_MIDDLE := Vector2(0, -46)
# The hexagon in a square picture; playerGraph (180 x 213) has its middle at (90, 106) and its corners 60 from it.
const GRAPH_SIZE := 180
const GRAPH_MIDDLE := Vector2(90, 90)
const GRAPH_REACH := 60.0
const FIGURE_FILL := Color8(96, 214, 220, 150)
const FIGURE_LINES: Array[Color] = [Color8(0, 190, 200), Color8(236, 90, 120)]
const HAND_POINTS := "gmPlanPointer_0"
const HAND_HOLDS := "gmPlanPointer_1"

# The pitch's twelve areas (depth from, to, width from, to) and, by position, a bit for each it belongs to: 0x1408ED310.
const AREAS := 0x1434A1700
const AREA_COUNT := 12
const AREAS_OF_POSITION := 0x142619FB8
const POSITIONS := 13
const SHADE := Color(0, 0, 0, 0.6)  # INF: by PES's picture
# Freehand's moving of a man: PES's "Edit Position" (0x110003), entered as PES enters it, by holding confirm down (0x107001C), or by dragging him.
const TEXT_EDIT_POSITION := 0x110003
const HOLD_TICKS := 24  # INF: PES's time is not read; 0.4 s
const DRAG_FROM := 8.0  # the mouse moved so far with its button down drags the man
const DEPTH_STEP := 1
const WIDTH_STEP := 2

var _title: Callable
var _taken: Callable  # with a place
var _frame: Callable  # frames the men chosen now
var _of_other := false  # the other side's men stand here
var _with_bench := false
var _phase := 0
var _at := 0
var _held := -1
var _is_sheet := false
var _edit := -1  # the man being moved about
var _as_he_stood: Array = []  # his position, depth and width before
var _holding := 0  # ticks left until a held confirm moves the man instead
var _grab := Vector2.INF  # where the mouse button went down, while it is down
var _dragged := false
var _grip := Vector2.ZERO  # of a man dragged, from the pointer

static func sheet() -> RefCounted:
	var page := new()
	page._is_sheet = true
	page.any_phase = true
	page._with_bench = true
	return page

## One man for a setting; taken is told his place; frame marks who is chosen now.
static func pick(title: String, phase: int, of_other: bool, taken: Callable, frame := Callable()) -> RefCounted:
	var page := new()
	page._title = func() -> String: return title
	page._phase = phase
	page._of_other = of_other
	page._taken = taken
	page._frame = frame
	return page

static func add(menu: PesMenu, half: String) -> void:
	menu.add_film_in(half + "/pitch", "gmPlanTeamSpiritValue", "", "%s/%s" % [half, DARK], PlanSide.PLAN, "gmPlanMainChoiceSubstitution", false)
	menu.move_clip("%s/%s" % [half, DARK], "window", -Vector2(416, 6))  # the place of that clip, the undermost of the men's
	menu.add_film_in("base", "homeLocatorMain" if half == "home" else "awayLocatorMain", "", "%s/%s" % [half, HAND], PlanSide.PLAN, "gmPlanPointer", false)
	menu.play("%s/%s" % [half, HAND], "padDescription_off")
	for i in 2:
		var icon := "playerInfo_%d" % i
		for which in 2:
			menu.add_film_in("%s/%s" % [half, INFO], "iconPosition_%d" % which, icon, "%s/%s/%d/%d" % [half, INFO, i, which], PlanSide.POSITIONS_SMALL,
					"cmnIconPositionGmPlan", false)
		menu.add_film_in("%s/%s" % [half, INFO], "cmnParamChangeArrow", icon, "%s/%s/%d/becomes" % [half, INFO, i], ARROW, "cmnParamChangeArrowDark", false)
	menu.add_film_in("%s/%s" % [half, INFO], "playerGraph", "", "%s/%s/graph" % [half, INFO], GRAPH, "playerGraph", false)
	prepare_graph(menu, "%s/%s/graph" % [half, INFO])

static func prepare_graph(menu: PesMenu, graph: String) -> void:
	for corner in TEXTS_FIGURE.size():
		menu.move_clip(graph, "xywh_%d" % (corner + 1), Vector2(-CORNER_WIDENED, 0), "", CORNER_WIDENED)
	for own in ["pentagon_0", "pentagon_1"]:  # its lines and corners, which PES lays out by the numbers; _show_figure() draws them
		menu.set_colour(graph, own, Color.TRANSPARENT)

static func hide(menu: PesMenu, half: String) -> void:
	menu.show_film("%s/%s" % [half, DARK], false)
	menu.show_film("%s/%s" % [half, HAND], false)

func below() -> String:
	return INFO

func fill() -> void:
	if any_phase:
		_phase = plan.phase
	var bench := PlanSide.Beside.BENCH if _with_bench else PlanSide.Beside.NOTHING
	_frame_men()
	plan.half().turned_about = _of_other and _side_shown() != plan.side
	var title: String = plan.lists.text(TEXT_EDIT_POSITION if editing() else TEXT_SHEET) if _is_sheet else _title.call()
	plan.show_side(title, bench, _phase, not _with_bench, _side_shown())
	plan.half().framed = {}
	plan.half().duty = -1
	plan.half().turned_about = false
	plan.half().rated_at = -1
	_shade_pitch()
	_show_hand()
	_show_people()

func _show_people() -> void:
	var first := _held if _held >= 0 else _at
	_show_info(0, _men()[first], _position(first), _would_play(first, _at))
	_show_info(1, _men()[_at] if _held >= 0 else {}, _position(_at), _would_play(_at, _held))
	_show_figure([_men()[first], _men()[_at]] if _held >= 0 else [_men()[_at]])

# Whose name stands above.
func _side_shown() -> int:
	return _whose()

func _whose() -> int:
	return 1 - plan.side if _of_other else plan.side

func _men() -> Array:
	return plan.orders.sides[_whose()]["men"]

func _formation() -> Dictionary:
	return plan.orders.shape(_whose(), _phase)

# While a man is held everybody's rating is the one at his position, and those who know it are framed.
func _frame_men() -> void:
	if _frame:
		_frame.call()
	if editing():
		plan.half().framed[_edit] = "selected"
	if _held < 0:
		return
	var position := _position(_held)
	plan.half().rated_at = position
	for at in _count():
		if position >= 0 and _men()[at]["aptitude"][position] > 0:
			plan.half().framed[at] = "changeable"
	plan.half().framed[_held] = "selected"

func _position(at: int) -> int:
	return _formation()["position"][at] if at < ON_PITCH else _men()[at]["own_position"]

func _show_hand() -> void:
	var film: String = plan.half().film() + "/" + HAND
	plan.menu.show_film(film, true)
	plan.menu.play(film, HAND_HOLDS if _held >= 0 else HAND_POINTS)
	plan.menu.move_clip(film, "main", _hand_place(_at))

func _pitch_corner() -> Vector2:
	return PITCH_CORNER + (Vector2.ZERO if _with_bench else PlanSide.MIDDLE)

func _hand_place(at: int) -> Vector2:
	if at < ON_PITCH:
		var place := PlanSide.place(_formation(), at)
		return _pitch_corner() + (PlanSide.turned(place) if _of_other else place) + HAND_ON_PITCH
	return BENCH_CORNER + Vector2(0, ROW_HEIGHT * (at - ON_PITCH)) + HAND_AT_ROW

# While a man is held the areas of the pitch where he does not play are dark. None is while freehand moves him: he may stand anywhere.
func _shade_pitch() -> void:
	var film: String = plan.half().film() + "/" + DARK
	var shaded := not editing() and _held >= 0 and _held < ON_PITCH
	plan.menu.show_film(film, shaded)
	if not shaded:
		return
	var masks: PackedInt32Array = plan.lists.words(AREAS_OF_POSITION, POSITIONS)
	var mask := masks[_formation()["position"][_held]]
	var areas: PackedInt32Array = plan.lists.words(AREAS, AREA_COUNT * 4)
	var image := Image.create(480, 573, false, Image.FORMAT_RGBA8)
	image.fill(SHADE)
	for i in AREA_COUNT:
		if mask >> i & 1:
			var from := PlanSide.spot(areas[4 * i + 1] + 0.5, areas[4 * i + 2] - 0.5)
			image.fill_rect(Rect2i(Rect2(from, PlanSide.spot(areas[4 * i] - 0.5, areas[4 * i + 3] + 0.5) - from)), Color.TRANSPARENT)
	plan.menu.set_texture(film, "areaPanel_0", ImageTexture.create_from_image(image))

func _info_film() -> String:
	return plan.below(INFO)

func _ink() -> Color:
	return plan.colours[Page.DARK]

func _show_info(which: int, man: Dictionary, position := -1, would := -1) -> void:
	var film: String = _info_film()
	var clip := "playerInfo_%d" % which
	var there := not man.is_empty()
	var ink := _ink()
	for icon in 2:
		plan.menu.show_film("%s/%d/%d" % [film, which, icon], false)
	plan.menu.play(film, "scene_usual", clip)
	plan.menu.play(film, "staminaGauge_on" if there else "staminaGauge_off", clip)
	plan.menu.show_film("%s/%d/becomes" % [film, which], there)
	plan.menu.set_texture(film, "gauge_bar", PlanSide.stamina_bar(man["stamina"]) if there else null, clip)
	plan.menu.play(film, "cardWarning_off", clip)
	if not there:
		for text: String in ["playerName", "overall_0", "overall_1"]:
			plan.menu.set_text(film, text, "", Page.LEFT, 1.0, Page.PES, clip, ink)
		plan.menu.set_texture(film, "player", null, clip)
		return
	plan.menu.set_picture(film, "player", PlanSide.PORTRAIT % man["id"], clip)
	plan.menu.set_text(film, "playerName", "%d %s" % [man["shirt"], man["shown_name"]], Page.LEFT, 1.0, Page.PES, clip, ink)
	plan.menu.set_text(film, "overall_0", PlanSide.rating(man, position), Page.CENTRE, 1.0, Page.MATCH_BOLD, clip, ink)
	plan.menu.set_text(film, "overall_1", PlanSide.rating(man, would) if would >= 0 else "-", Page.CENTRE, 1.0, Page.MATCH_BOLD, clip, ink)
	for icon in 2:
		var shown := position if icon == 0 else would
		plan.menu.show_film("%s/%d/%d" % [film, which, icon], shown >= 0)
		if shown >= 0:
			plan.menu.play("%s/%d/%d" % [film, which, icon], "position_" + PlanSide.POSITION_LABELS[shown])

# The hexagon of what a man can do (0x140910C30), its corners from the top clockwise; of two men the second's outline. INF: that his numbers come in the
# corners' order, and the colours.
func _show_figure(men: Array) -> void:
	for corner in TEXTS_FIGURE.size():
		plan.menu.set_text(_info_film() + "/graph", "xywh_%d" % (corner + 1), plan.lists.text(TEXTS_FIGURE[corner]), Page.CENTRE, CORNER_SCALE, Page.PES, "",
				_ink())
	var image := Image.create(GRAPH_SIZE, GRAPH_SIZE, false, Image.FORMAT_RGBA8)
	for i in men.size():
		var figure: PackedByteArray = men[i]["figure"]
		var corners := PackedVector2Array()
		for corner in figure.size():
			corners.append(GRAPH_MIDDLE + Vector2.UP.rotated(TAU * corner / figure.size()) * GRAPH_REACH * figure[corner] / 100.0)
		for y in GRAPH_SIZE:
			for x in GRAPH_SIZE:
				if i == 0 and Geometry2D.is_point_in_polygon(Vector2(x, y), corners):
					image.set_pixel(x, y, FIGURE_FILL)
		for corner in corners.size():
			_draw_line(image, corners[corner], corners[(corner + 1) % corners.size()], FIGURE_LINES[i])
	plan.menu.set_texture(_info_film(), "playerGraph", ImageTexture.create_from_image(image))

static func _draw_line(image: Image, from: Vector2, to: Vector2, colour: Color) -> void:
	for step in ceili(from.distance_to(to)) + 1:
		image.fill_rect(Rect2i(Vector2i(from.move_toward(to, step)), Vector2i(2, 2)).intersection(Rect2i(Vector2i.ZERO, image.get_size())), colour)

# Where he would play if the man held were put down now, in the other's place; -1: nowhere else.
func _would_play(at: int, other: int) -> int:
	return _formation()["position"][other] if _held >= 0 and at != other and other < ON_PITCH else -1

# --- keys and mouse

func move(across: int, down: int) -> void:
	if editing():
		var now := _stands()
		_move_to(Vector2i(clampi(now[1] - down * DEPTH_STEP, 0, 52), clampi(now[2] + across * WIDTH_STEP, 0, 104)))
		return
	var to := _next(Vector2(across, down))
	if to != _at:
		_at = to
		plan.sound(Page.SOUND_MOVE)
		fill()

# The nearest man that way: what lies aside counts double. Men on one spot, as freehand may put them, are gone through in their order first.
func _next(way: Vector2) -> int:
	var from := _hand_place(_at)
	var best := _at
	var least := INF
	var onwards := way.x + way.y > 0
	for at in range(_count()).filter(_may_stand_at):
		var off := _hand_place(at) - from
		var ahead := off.dot(way)
		if at != _at and off.length_squared() < 1.0:
			ahead = 0.001 * (at - _at) * (1 if onwards else -1)
		elif ahead <= 1.0:
			continue
		var far := ahead + 2.0 * absf(off.dot(way.orthogonal()))
		if ahead > 0 and (far < least or (far == least and not onwards)):
			least = far
			best = at
	return best

func _may_stand_at(_at_man: int) -> bool:
	return true

func _count() -> int:
	return mini(_men().size(), ON_PITCH + (PlanSide.BENCH if _with_bench else 0))

## The man whose pages open; -1: none.
func man_at_hand() -> int:
	return _at

func confirm() -> void:
	if editing():
		commit()
		plan.sound(Page.SOUND_CONFIRM)
		plan.refill()
		return
	if not _is_sheet:
		plan.sound(Page.SOUND_CONFIRM)
		_taken.call(_at)
		if plan.on_top(self):
			fill()
		return
	if _held < 0:
		_held = _at
	elif _held == _at or plan.orders.swap(plan.side, _held, _at):
		_held = -1
	else:
		plan.sound(Page.SOUND_ERROR)
		return
	plan.sound(Page.SOUND_CONFIRM)
	fill()

func back() -> bool:
	if editing():
		commit()
		plan.sound(Page.SOUND_RETURN)
		plan.refill()
		return true
	if _held < 0:
		return false
	_held = -1
	plan.sound(Page.SOUND_RETURN)
	fill()
	return true

func point(at: Vector2) -> void:
	if _grab != Vector2.INF and not _dragged and at.distance_to(_grab) > DRAG_FROM:
		if not editing():
			start_edit()
		_dragged = true
		_grip = PlanSide.place(_formation(), _edit) - (_grab - _pitch_corner())
	if _dragged:
		_move_to(PlanSide.spot_at(at - _pitch_corner() + _grip))
		return
	if editing():
		return
	var under := _under(at)
	if under >= 0 and under != _at:
		_at = under
		plan.sound(Page.SOUND_MOVE)
		fill()

func click(at: Vector2) -> void:
	var on_pitch := Rect2(_pitch_corner() + PlanSide.AREA.position, PlanSide.AREA.size).grow(HAND_ON_PITCH.x).has_point(at)
	if editing():
		if not on_pitch:
			confirm()
			return
		_grab = at  # put there, and dragged on from there
		_dragged = true
		_grip = Vector2.ZERO
		_move_to(PlanSide.spot_at(at - _pitch_corner()))
		return
	if _under(at) < 0:
		return
	point(at)
	if press():
		_grab = at  # confirmed when the button is let go, unless he is dragged
	else:
		confirm()

# --- freehand: moving a man

func can_edit() -> bool:
	return _is_sheet and plan.orders.freehand(plan.side) and not editing() and _held < 0 and _at < mini(ON_PITCH, _men().size())

func editing() -> bool:
	return _edit >= 0

func press() -> bool:
	if not can_edit():
		return false
	_holding = HOLD_TICKS
	return true

func lift() -> void:
	_grab = Vector2.INF
	if _dragged:
		commit()
		plan.sound(Page.SOUND_CONFIRM)
		plan.refill()
	elif _holding > 0:
		_holding = 0
		confirm()

func tick() -> void:
	if _holding > 0:
		_holding -= 1
		if _holding == 0:
			start_edit()

func start_edit() -> void:
	_holding = 0
	_edit = _at
	_as_he_stood = _stands()
	plan.sound(Page.SOUND_CONFIRM)
	plan.refill()

func turn(by: int) -> void:
	if not editing():
		return
	var now := _stands()
	plan.orders.stand(plan.side, _edit, _phase_to(), posmod(now[0] + by, POSITIONS), now[1], now[2])
	plan.sound(Page.SOUND_VALUE)
	fill()

func commit() -> void:
	_holding = 0
	_grab = Vector2.INF
	_dragged = false
	if not editing():
		return
	var now := _stands()
	if now != _as_he_stood:
		plan.orders.place(plan.side, _edit, _phase_to(), now[0], now[1], now[2])
	_edit = -1

# His position, depth and width in the formation shown.
func _stands() -> Array:
	var formation := _formation()
	return [formation["position"][_edit], formation["depth"][_edit], formation["width"][_edit]]

# Of a fluid formation the phase shown is moved, else all three.
func _phase_to() -> int:
	return _phase if plan.orders.preset(plan.side)["fluid"] else -1

func _move_to(to: Vector2i) -> void:
	var now := _stands()
	if now[1] == to.x and now[2] == to.y:
		return
	plan.orders.stand(plan.side, _edit, _phase_to(), now[0], to.x, to.y)
	fill()

func _under(at: Vector2) -> int:
	for i in range(_count() - 1, -1, -1):
		if _may_stand_at(i) and _box(i).has_point(at):
			return i
	return -1

func _box(at: int) -> Rect2:
	var film: String = plan.half().film()
	if at < ON_PITCH:
		return plan.menu.box_of("%s/pitch/%d/Name" % [film, at], "playerImage")
	return plan.menu.box_of(film + "/bench", "gmPlanPartsPenalty_%d" % (at - ON_PITCH))
