extends "res://match/hud/pes_plan_page.gd"
## The opening view: five symbols under the pitch. The first turns through the three preset tactics.

const FILM := "symbols"
const TEXT_TITLE := 0x100025
const TEXTS_PRESETS: Array[int] = [0x230019B, 0x230019C, 0x230019D]
# The names of the symbols after the presets' own. Their pictures are the film's labels gmPlanIcon_1 on.
const TEXTS: Array[int] = [0x100032, 0x100031, 0x320019, 0x3C002F]
const COUNT := 5
const PRESETS := 0

var _at := 0
var _pages: Array[Callable]  # what each leads to

func _init(pages: Array[Callable]) -> void:
	_pages = pages
	any_phase = true

func below() -> String:
	return FILM

static func add(menu: PesMenu, film: String) -> void:
	for arrow: String in ["arrowUp", "arrowDown"]:
		var name := film + "/" + arrow
		menu.add_film_in(film, arrow, "iconBtn_0", name, Page.FOLDER % Page.PARTS, "cmnArrowV", false)
		menu.play(name, "flip_up" if arrow == "arrowUp" else "flip_down")
		menu.play(name, "cursorOver")

func fill() -> void:
	var film: String = plan.below(FILM)
	var preset: int = plan.orders.sides[plan.side]["plan"]
	plan.show_side(plan.lists.text(TEXT_TITLE), PlanSide.Beside.STYLES if _at == PRESETS else PlanSide.Beside.BENCH, plan.phase)
	plan.menu.play(film, "setNumChoices_%d" % COUNT)
	for i in COUNT:
		var button := "iconBtn_%d" % i
		plan.menu.play(film, "cursorOver" if i == _at else "cursorOut", button)
		plan.menu.play(film, "gmPlanIcon_0_%d" % (preset + 1) if i == PRESETS else "gmPlanIcon_%d" % i, button)
		plan.menu.play(film, "tacticsPlan_on" if i == PRESETS and i == _at else "tacticsPlan_off", button)
	plan.menu.set_text(film, "text", plan.lists.text(TEXTS_PRESETS[preset] if _at == PRESETS else TEXTS[_at - 1]), Page.CENTRE, 1.0, Page.PES, "",
			plan.colours[Page.DARK])

func move(across: int, down: int) -> void:
	if across:
		_at = posmod(_at + across, COUNT)
	elif _at == PRESETS:
		plan.orders.use_preset(plan.side, posmod(plan.orders.sides[plan.side]["plan"] + down, TEXTS_PRESETS.size()))
	else:
		return
	plan.sound(Page.SOUND_MOVE)
	fill()

func confirm() -> void:
	plan.open_page(_pages[_at].call())

func point(at: Vector2) -> void:
	var i := _under(at)
	if i >= 0 and i != _at:
		_at = i
		plan.sound(Page.SOUND_MOVE)
		fill()

func click(at: Vector2) -> void:
	if _under(at) >= 0:
		point(at)
		confirm()

func _under(at: Vector2) -> int:
	for i in COUNT:
		if plan.menu.box_of(plan.below(FILM), "rect", "iconBtn_%d" % i).has_point(at):
			return i
	return -1
