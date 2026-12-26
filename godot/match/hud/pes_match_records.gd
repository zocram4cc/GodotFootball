extends "res://match/hud/pes_menu_page.gd"
## PES's "Individual Match Records" (0x1404DCEE0), at half-time and after the match: a side's men with their ratings, and of the one chosen his counts
## and the ground he was on. docs/re/pes-re-match-report.md 4.
## Keys beside the common ones: up and down choose the man, Page Up and Down the side.

signal left

const PlanSide := preload("res://match/hud/pes_plan_side.gd")

const FILM := "records"
const MOVIE := "resultPlayerStats"
const MOM := "parts/cmnIconMOM"
const LINES := 18  # of the film's list
const TEXT_TITLE := 0xA0040
const TEXT_RATINGS := 0x1A00CF
const TEXT_OUTFIELD := 0x260039
const TEXT_KEEPER := 0x1800AA
const TEXT_AREA := 0xA0036
# PES's rows, in its order (0x1404DCA70): 0 to 16 everybody's, 17 and 18 a keeper's.
const TEXTS_ROWS: Array[int] = [0xA0081, 0x3800C7, 0x3800C8, 0xB0131, 0xA00BE, 0xA00CC, 0xA0108, 0xA00BF, 0xA00BB, 0xA0090, 0xA00BA, 0xA00CD, 0xA00CE,
		0xA00CF, 0xA010A, 0xA010C, 0xA0109, 0xA00D0, 0xA007C]
const WITH_PART: Array[int] = [4, 5, 7, 15, 17]
const TIME := 11
const DRIBBLED := 13
const SPEED := 14
const KEEPERS := 17
const TEXT_WITH_PART := 0xB011F  # "%d (%d)"
const TEXT_NUMBER := 0x670000    # "%d"
const TEXT_ONE_PLACE := 0x670095  # "%0.1f"
const TEXT_METRES := 0x360026    # "%s m"
const TEXT_SPEED := 0xA0130      # "%s km/h "
const NONE := "-"
const CELLS := 140

var _match: Object  # PesMatch
var _team: Callable       # a side's number of its team
var _team_name: Callable
var _records: Array = []
var _side := 0
var _at := 0

## of: PesMatch. team: the number of a side's team; team_name: its name.
func setup(library: PesLibrary, of: Object, team: Callable, team_name: Callable) -> Error:
	_match = of
	_team = team
	_team_name = team_name
	var err := _open_films(library)
	if err == OK:
		err = _menu.add_film(FILM, FOLDER % "general/resultPlayerStats", MOVIE)
	if err != OK:
		return err
	_menu.paint_shapes(FILM)  # the yellow of the play area is the film's own shapes
	for head in 2:
		_menu.add_film_in(FILM, "headline_%d" % head, "", _head(head), FOLDER % PARTS, "cmnHeadline", true)
	# INF: the plates by PES's picture of the page, whose panels have the headline's colour.
	for panel in 3:
		_menu.add_film_in(FILM, "plate_1", "p_info_%d" % panel, "%s/panel_%d" % [FILM, panel], FOLDER % PARTS, "cmnHeadline", true)
	for line in range(2, TEXTS_ROWS.size() + 1):
		_add_plate(FILM, "plate_%d" % line, "cmnPlateUnderLine", "p_info_0")
	_add_plate(FILM, "plate_2", "cmnPlateUnderLine", "p_info_1")
	for line in LINES:
		var row := "c_list_%d" % line
		_menu.add_film_in(FILM, "plate", row, _part(line, "plate"), FOLDER % PLATES, "cmnPlateChoiceArea", true)
		_menu.add_film_in(FILM, "iconPosition", row, _part(line, "position"), PlanSide.POSITIONS_SMALL, "cmnIconPositionGmPlan", true)
		_menu.add_film_in(FILM, "loaderSwf_cmnIconMOM", row, _part(line, "mom"), FOLDER % MOM, "cmnIconMOM", false)
		_menu.play(_part(line, "plate"), "color_%d" % (line % 2))
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	return OK

func open() -> void:
	_records = _match.records()
	_side = 0
	_at = 0
	_fill()
	_menu.play("footer", "frameInProceed")
	_fill_footer([[PAD_RETURN, TEXT_RETURN, _return]])
	visible = true

func _head(head: int) -> String:
	return "%s/head_%d" % [FILM, head]

func _part(line: int, what: String) -> String:
	return "%s/%d/%s" % [FILM, line, what]

func _fill() -> void:
	var men: Array = _records[_side]
	_menu.clear_fields(FILM)
	_menu.set_text(_head(0), "title", _team_name.call(_side), LEFT, 1.0, MATCH_BOLD, "", _colours[WHITE])
	_menu.set_text(_head(0), "lr", "%s %s  %d/2" % [PAD_LEFT, PAD_RIGHT, _side + 1], RIGHT, 1.0, PES, "", _colours[WHITE])
	_menu.set_text(_head(1), "title", _lists.text(TEXT_TITLE), LEFT, 1.0, MATCH_BOLD, "", _colours[WHITE])
	for heading: Array in [["p_list", TEXT_RATINGS], ["p_info_0", TEXT_OUTFIELD], ["p_info_1", TEXT_KEEPER], ["p_info_2", TEXT_AREA]]:
		_menu.set_text(FILM, "listHeader", _lists.text(heading[1]), LEFT, 1.0, PES, heading[0], _colours[WHITE])
	for line in LINES:
		_fill_line(line, men[line] if line < men.size() else {})
	if not men.is_empty():
		_fill_man(men[_at])

func _fill_line(line: int, man: Dictionary) -> void:
	var row := "c_list_%d" % line
	var on := line == _at
	for part: String in ["plate", "position", "mom"]:
		_menu.show_film(_part(line, part), not man.is_empty())
	if man.is_empty():
		return
	var colour := _colours[CHOSEN if on else DARK]
	_menu.play(_part(line, "plate"), "cursorOver" if on else "cursorOut")
	_menu.play(_part(line, "position"), "position_" + PlanSide.POSITION_LABELS[man["position"]])
	_menu.set_text(FILM, "playerName", man["name"], LEFT, 1.0, PES, row, colour)
	_menu.set_text(FILM, "playerRating", rating(man, _match.over()), RIGHT, 1.0, PES, row, colour)
	_menu.play(_part(line, "mom"), "MOM_on" if _match.over() and man["man_of_the_match"] and man["rating"] > 0.0 else "MOM_off")

## PES shows a rating once the match is over (0x1404DC740).
static func rating(man: Dictionary, over: bool) -> String:
	return "%.1f" % man["rating"] if over and man["rating"] > 0.0 else NONE

func _fill_man(man: Dictionary) -> void:
	for row in TEXTS_ROWS.size():
		var keepers := row >= KEEPERS
		var clip := "p_info_%d/d_info_%d" % [int(keepers), row - (KEEPERS if keepers else 0)]
		_menu.set_text(FILM, "info_item", _lists.text(TEXTS_ROWS[row]), LEFT, 1.0, PES, clip, _colours[WHITE])
		_menu.set_text(FILM, "info_value", value(man, row, _lists.text), RIGHT, 1.0, PES, clip, _colours[WHITE])
	var area: PackedByteArray = man["area"]
	for cell in CELLS:
		_menu.play(FILM, "playDistance_%d" % (area[cell] + 1), "areaDistancePanelShape_%d" % cell)

## What stands in a row of a man's record; text: PES's texts, by number.
static func value(man: Dictionary, row: int, text: Callable) -> String:
	if row >= KEEPERS and not man["keeper"]:
		return NONE
	match row:
		TIME: return text.call(TEXT_NUMBER) % man["minutes"]
		DRIBBLED: return text.call(TEXT_METRES) % (text.call(TEXT_ONE_PLACE) % man["dribbled_m"])
		SPEED: return text.call(TEXT_SPEED) % (text.call(TEXT_ONE_PLACE) % man["speed_kmh"])
	if row in WITH_PART:
		return text.call(TEXT_WITH_PART) % [man["value"][row], man["of"][row]]
	return text.call(TEXT_NUMBER) % man["value"][row]

# --- keys and mouse

func _move(_across: int, down: int) -> void:
	_choose(posmod(_at + down, maxi(_records[_side].size(), 1)))

func _choose(line: int) -> void:
	if line != _at:
		_at = line
		sounded.emit(SOUND_MOVE)
		_fill()

func _press_other(key: Key) -> bool:
	if key not in [KEY_PAGEUP, KEY_PAGEDOWN]:
		return false
	_side = 1 - _side
	_at = 0
	sounded.emit(SOUND_PAGE)
	_fill()
	return true

func _return() -> void:
	sounded.emit(SOUND_RETURN)
	visible = false
	left.emit()

func _line_under(at: Vector2) -> int:
	for line in _records[_side].size():
		if _menu.box_of(FILM, "rect", "c_list_%d" % line).has_point(at):
			return line
	return -1

func _point(at: Vector2) -> void:
	if _line_under(at) >= 0:
		_choose(_line_under(at))

func _turn_wheel(by: int) -> void:
	_move(0, by)
