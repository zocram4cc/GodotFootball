extends "res://match/hud/pes_plan_page.gd"
## The pages on which a man is pointed at: the team sheet, where he is taken up and put down; one that a setting needs. The hand goes from
## man to man, on the pitch and through the bench.

const INFO := "info"
const HAND := "hand"
const DARK := "dark"
const ON_PITCH := PlanSide.ON_PITCH
const NOBODY := Orders.NOBODY

const TEXT_SHEET := 0x100032

# From a man's place on the pitch, and from a bench row's corner, to the hand's film. INF: the first by PES's picture; the second is "rect" of a row in
# gmPlanMainChoiceSubstitution.
const HAND_ON_PITCH := Vector2(32, 2)
const HAND_AT_ROW := Vector2(-33, -1)
const ROW_HEIGHT := 42.0
const PITCH_CORNER := Vector2(24, 216)
const BENCH_CORNER := Vector2(528, 224)
const PORTRAIT_MIDDLE := Vector2(0, -46)
const HAND_POINTS := "gmPlanPointer_0"
const HAND_HOLDS := "gmPlanPointer_1"

# The pitch's twelve areas (depth from, to, width from, to) and, by position, a bit for each it belongs to: 0x1408ED310.
const AREAS := 0x1434A1700
const AREA_COUNT := 12
const AREAS_OF_POSITION := 0x142619FB8
const POSITIONS := 13
const SHADE := Color(0, 0, 0, 0.6)  # INF: by PES's picture

var _title: Callable
var _taken: Callable  # with a place
var _with_bench := false
var _phase := 0
var _at := 0
var _held := -1
var _is_sheet := false

static func sheet() -> RefCounted:
	var page := new()
	page._is_sheet = true
	page._with_bench = true
	return page

## One man for a setting; taken is told his place.
static func pick(title: String, phase: int, taken: Callable) -> RefCounted:
	var page := new()
	page._title = func() -> String: return title
	page._phase = phase
	page._taken = taken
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

static func hide(menu: PesMenu, half: String) -> void:
	menu.show_film("%s/%s" % [half, DARK], false)
	menu.show_film("%s/%s" % [half, HAND], false)

func below() -> String:
	return INFO

func fill() -> void:
	var bench := PlanSide.Beside.BENCH if _with_bench else PlanSide.Beside.NOTHING
	plan.show_side(plan.lists.text(TEXT_SHEET) if _is_sheet else _title.call(), bench, _phase, not _with_bench)
	_shade_pitch()
	_show_hand()
	_show_info(0, _held if _held >= 0 else _at)
	_show_info(1, _at if _held >= 0 else -1)

func _formation() -> Dictionary:
	return _preset()["phases"][_phase]

func _show_hand() -> void:
	var film: String = plan.half().film() + "/" + HAND
	plan.menu.show_film(film, true)
	plan.menu.play(film, HAND_HOLDS if _held >= 0 else HAND_POINTS)
	plan.menu.move_clip(film, "main", _hand_place(_at))

func _pitch_corner() -> Vector2:
	return PITCH_CORNER + (Vector2.ZERO if _with_bench else PlanSide.MIDDLE)

func _hand_place(at: int) -> Vector2:
	if at < ON_PITCH:
		return _pitch_corner() + PlanSide.place(_formation(), at) + HAND_ON_PITCH
	return BENCH_CORNER + Vector2(0, ROW_HEIGHT * (at - ON_PITCH)) + HAND_AT_ROW

# While a man is held the areas of the pitch where he does not play are dark.
func _shade_pitch() -> void:
	var film: String = plan.half().film() + "/" + DARK
	var shaded := _held >= 0 and _held < ON_PITCH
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

func _show_info(which: int, at: int) -> void:
	var film: String = plan.below(INFO)
	var clip := "playerInfo_%d" % which
	var there := at >= 0 and at < _men().size()
	var ink: Color = plan.colours[Page.DARK]
	for icon in 2:
		plan.menu.show_film("%s/%d/%d" % [film, which, icon], false)
	plan.menu.play(film, "scene_usual", clip)
	plan.menu.play(film, "cardWarning_off", clip)
	if not there:
		for text: String in ["playerName", "overall_0", "overall_1"]:
			plan.menu.set_text(film, text, "", Page.LEFT, 1.0, Page.PES, clip, ink)
		plan.menu.set_texture(film, "player", null, clip)
		return
	var man: Dictionary = _men()[at]
	var position: int = _formation()["position"][at] if at < ON_PITCH else man["own_position"]
	plan.menu.set_picture(film, "player", PlanSide.PORTRAIT % man["id"], clip)
	plan.menu.set_text(film, "playerName", "%d %s" % [man["shirt"], man["shown_name"]], Page.LEFT, 1.0, Page.PES, clip, ink)
	plan.menu.set_text(film, "overall_0", PlanSide.rating(man, position), Page.CENTRE, 1.0, Page.MATCH_BOLD, clip, ink)
	var would := _would_play(which, at)
	plan.menu.set_text(film, "overall_1", PlanSide.rating(man, would) if would >= 0 else "-", Page.CENTRE, 1.0, Page.MATCH_BOLD, clip, ink)
	for icon in 2:
		var shown := position if icon == 0 else would
		plan.menu.show_film("%s/%d/%d" % [film, which, icon], shown >= 0)
		if shown >= 0:
			plan.menu.play("%s/%d/%d" % [film, which, icon], "position_" + PlanSide.POSITION_LABELS[shown])

# Where he would play if the man held were put down now; -1: nowhere else.
func _would_play(which: int, at: int) -> int:
	if _held < 0 or _held == _at:
		return -1
	var other := _at if which == 0 else _held
	return _formation()["position"][other] if other < ON_PITCH and at != other else -1

# --- keys and mouse

func move(across: int, down: int) -> void:
	var to := _next(Vector2(across, down))
	if to != _at:
		_at = to
		plan.sound(Page.SOUND_MOVE)
		fill()

# The nearest man that way: what lies aside counts double.
func _next(way: Vector2) -> int:
	var from := _hand_place(_at)
	var best := _at
	var least := INF
	for at in _count():
		var off := _hand_place(at) - from
		var ahead := off.dot(way)
		if ahead > 1.0:
			var far := ahead + 2.0 * absf(off.dot(way.orthogonal()))
			if far < least:
				least = far
				best = at
	return best

func _count() -> int:
	return mini(_men().size(), ON_PITCH + (PlanSide.BENCH if _with_bench else 0))

func confirm() -> void:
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
	if _held < 0:
		return false
	_held = -1
	plan.sound(Page.SOUND_RETURN)
	fill()
	return true

func point(at: Vector2) -> void:
	var under := _under(at)
	if under >= 0 and under != _at:
		_at = under
		plan.sound(Page.SOUND_MOVE)
		fill()

func click(at: Vector2) -> void:
	if _under(at) >= 0:
		point(at)
		confirm()

func _under(at: Vector2) -> int:
	var film: String = plan.half().film()
	for i in range(_count() - 1, -1, -1):
		var box: Rect2 = plan.menu.box_of("%s/pitch/%d/Name" % [film, i], "playerImage") if i < ON_PITCH else plan.menu.box_of(film + "/bench", "gmPlanPartsPenalty_%d" % (i - ON_PITCH))
		if box.has_point(at):
			return i
	return -1
