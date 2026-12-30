extends RefCounted
## One team's half of PES's game plan (general/gamePlan.bin): crest, names, the pitch with the eleven, and beside it the bench or the seven instructions.
## What fills which clip, and from where: docs/re/pes-re-game-plan.md. A value PES's memory did not give is left empty.

const Page := preload("res://match/hud/pes_menu_page.gd")
const Orders := preload("res://match/hud/pes_plan_orders.gd")
const PLAN := "common/menu/general/gamePlan.bin"
const POSITION_PLATES := "eng/menu/parts/cmnIconPositionGmPlanPitch.bin"  # with room for the rating
const POSITIONS_SMALL := "eng/menu/parts/cmnIconPositionGmPlan.bin"
const PLATES := "common/menu/system/cmnPlate.bin"
const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const PORTRAIT := "common/render/symbol/player/%d.dds"  # 0x1427BF390

const ON_PITCH := 11
const BENCH := 12  # places in the film
const NOBODY := 255
const POSITION_LABELS: Array[String] = ["GK", "CB", "LSB", "RSB", "DMF", "CMF", "LMF", "RMF", "OMF", "LWG", "RWG", "ST", "CF"]

# Where a man stands: PES's places lie in the film's rectangle "..._area", the keeper on its point "..._areaGK" (gmPlanMain). Depth 4 to 47
# and width 5 to 99 fill the rectangle (0x1434A1560; and in PES's own pictures, to the pixel).
const AREA := Rect2(40.5, 66, 399, 438)
const KEEPER := Vector2(239, 537)
const KEEPERS_SPOT: Array[int] = [3, 52]  # depth, width of the man in place 0 in all of PES's formations (0x143508980)
const MIDDLE := Vector2(162, 0)  # from "locatorUpperPlateGameFieldLeft" to "...Center"
# Of a square around a man: "gmPlanSquareCursor" in gmPlanMainChoicePlayerSetting, "gmPlanSquareCursorMini" in ...Substitution.
const FRAME_PLACE := Vector2(-37.5, -84)
const SMALL_FRAME_PLACE := Vector2(4, 0)
const PITCH_MIDDLE := Vector2(240, 306)  # INF: about which PES turns the other side, measured on its picture of the marks
# The grounds of a number for a duty: up to which each of the first three goes (0x142629E60).
const GROUNDS: Array[int] = [74, 84, 94]
const BEST_CONDITION := 4  # the film counts its arrows from the best down
const BAR := Vector2i(100, 4)
const BAR_EMPTY := Color8(36, 43, 45)
const RESTED := Color8(16, 232, 180)
const TIRING := Color8(56, 224, 48)
static var _bars := {}  # textures by percent
const NEAREST := 4.0
const FARTHEST := 47.0
const LEFTMOST := 5.0
const RIGHTMOST := 99.0

# PES's texts, by number.
const TEXTS_PHASES: Array[int] = [0x110015, 0x110016, 0x110017]
const TEXT_CHANGES := 0x15000F
# By clip: its name and its two words, that of 0 first; in the order of the plan's bytes. Seen in a picture with its memory, and so are numbered PES's films
# of them (gamePlanAnime, concept01 to 14).
const STYLES := {
	"attackingType": [0x3D0073, 0x3D0074, 0x3D0056], "buildUp": [0x250065, 0x18009E, 0x18009D], "attackingArea": [0x3D0075, 0x3D0076, 0xB00FF],
	"positioning": [0x250006, 0x3D0077, 0x3D0078], "defensiveType": [0x3D007B, 0x3D007C, 0x3D004E], "containmentArea": [0x3D007D, 0xB00FF, 0x3D0076],
	"pressuring": [0x23000CB, 0x3D007E, 0x3D003A],
}
# INF: by PES's pictures. A text fills its clip's height, 42 lines at scale 1; the bold ones are an eighth smaller.
const TITLE_SCALE := 0.69
const TEAM_SCALE := 1.0
const PITCH_RATING_SCALE := 0.5
const BENCH_RATING_SCALE := 0.6
const FORMATION_SCALE := 0.67
const PITCH_NAME_SCALE := 0.785
const BENCH_NAME_SCALE := 0.88
const STYLE_NAME_SCALE := 0.667
const GREY := Color8(110, 110, 104)  # INF: of the instructions' names, read off PES's picture

enum Beside { BENCH, STYLES, NOTHING }

var _menu: PesMenu
var _lists: PesMatchLists
var _colours: Array[Color]
var _film: String
var rated_at := -1  # a position at which every man's rating is shown; -1: his own
var duty := -1  # a taker's kind, or 6 to join the attack: each man's number for it stands in place of position and rating; -1: none
var before_match := false
var shows_condition := false  # in place of position and rating
var turned_about := false  # the men shown are the other side's
var framed := {}  # by place: the colour of the square around him ("selected", "changeable")

func _init(menu: PesMenu, lists: PesMatchLists, colours: Array[Color], film: String) -> void:
	_menu = menu
	_lists = lists
	_colours = colours
	_film = film

## host, clip: the place of this half in the page.
func add(host: String, clip: String) -> Error:
	var err := _menu.add_film_in(host, clip, "", _film, PLAN, "gmPlanMain", false)
	if err != OK:
		return err
	_menu.add_film_in(_film, "plateListHeader", "", _film + "/header", PLATES, "cmnPlateListHeader", true)
	_menu.add_film_in(_film, "plate", "", _film + "/plate", PLATES, "cmnPlateBasePopup", true)
	_menu.add_film_in(_film, "locatorBottomPlate", "", _film + "/below", PLATES, "cmnPlateBasePopup", true)
	_menu.add_film_in(_film, "locatorUpperPlateGameFieldLeft", "", _film + "/pitch", PLAN, "gmPlanPitchFigure", false)
	_menu.add_film_in(_film + "/pitch", "gmPlanPitchFormation", "", _film + "/formation", PLAN, "gmPlanPitchFormation", false)
	_menu.add_film_in(_film, "locatorUpperPlateGameFieldLeft", "", _film + "/phase", PLAN, "gmPlanMainTacticsName", false)
	_menu.add_film_in(_film, "locatorUpperPlateMemberList", "", _film + "/bench", PLAN, "gmPlanSubMember", false)
	_menu.add_film_in(_film, "locatorUpperPlateMemberList", "", _film + "/styles", PLAN, "gmPlanSubConcept", false)
	for i in ON_PITCH:
		_add_man(_film + "/pitch", i, "Pitch")
		_menu.add_film_in(_film + "/pitch", "gmPlanPartsName_%d" % i, "player_%d" % i, _part("pitch", i, "captain"), PLAN, "gmPlanPartsCaptain", false)
		_menu.add_film_in(_film + "/pitch", "gmPlanPartsName_%d" % i, "player_%d" % i, _part("pitch", i, "frame"), PLAN, "gmPlanSquareCursor", false)
		_menu.move_clip(_part("pitch", i, "frame"), "main", FRAME_PLACE)
		_menu.add_film_in(_part("pitch", i, "Position"), "cmnIconPositionGmPlan", "", _part("pitch", i, "plate"), POSITION_PLATES, "cmnIconPositionGmPlanPitch", false)
		_menu.add_film_in(_part("pitch", i, "Position"), "gmPlanPartsIconAbilityNumber", "", _part("pitch", i, "number"), PLAN, "gmPlanPartsIconAbilityNumber", false)
	for i in BENCH:
		_add_man(_film + "/bench", i, "Sub")
		_menu.add_film_in(_part("bench", i, "Position"), "cmnIconPositionGmPlan", "", _part("bench", i, "plate"), POSITIONS_SMALL, "cmnIconPositionGmPlan", false)
		_menu.add_film_in(_film + "/bench", "gmPlanPartsPosition_%d" % i, "player_%d" % i, _part("bench", i, "frame"), PLAN, "gmPlanSquareCursorMini", false)
		_menu.move_clip(_part("bench", i, "frame"), "main", SMALL_FRAME_PLACE)
	return OK

func film() -> String:
	return _film

func hide_pitch() -> void:
	_menu.show_film(_film + "/pitch", false)
	_menu.show_film(_film + "/phase", false)

func _add_man(host: String, i: int, where: String) -> void:
	for part: String in ["Name", "Condition", "Position"]:
		_menu.add_film_in(host, "gmPlanParts%s_%d" % [part, i], "player_%d" % i, "%s/%d/%s" % [host, i, part], PLAN, "gmPlanParts" + part + where, false)
	var condition := "%s/%d/Condition" % [host, i]
	_menu.add_film_in(condition, "iconCondition", "", condition + "/arrow", PLAN, "gmPlanPartsIconCondition", where == "Sub")

func _part(where: String, i: int, part: String) -> String:
	return "%s/%s/%d/%s" % [_film, where, i, part]

func show_heading(team: int, name: String, title: String, small: bool) -> void:
	for film: String in ["plate", "header"]:
		_menu.show_film(_film + "/" + film, true)
	_menu.set_text(_film, "titleHeadlineTextB", "", Page.LEFT, 1.0)
	_menu.play(_film, "plate_mainSmall" if small else "plate_mainFull")
	_menu.set_picture(_film, "emblem", CREST % team)
	_menu.set_text(_film, "teamHeadlineText", name, Page.LEFT, TEAM_SCALE, Page.MATCH_BOLD, "", _colours[Page.WHITE])
	_menu.set_text(_film, "titleHeadlineText", title, Page.LEFT, TITLE_SCALE, Page.MATCH_BOLD, "", _colours[Page.WHITE])

## The dark plate behind one man's pages; the rest of this half goes.
func show_details_plate(title: String) -> void:
	hide_pitch()
	for film: String in ["plate", "header", "bench", "styles"]:
		_menu.show_film(_film + "/" + film, false)
	_menu.play(_film, "plate_playerDetail")
	_menu.set_picture(_film, "emblem", "")
	_menu.set_text(_film, "teamHeadlineText", "", Page.LEFT, 1.0)
	_menu.set_text(_film, "titleHeadlineText", "", Page.LEFT, 1.0)
	_menu.play(_film, "onLr", "titleHeadlineB")
	_menu.set_text(_film, "titleHeadlineTextB", title, Page.LEFT, TITLE_SCALE, Page.MATCH_BOLD, "", _colours[Page.WHITE])

## middle: the pitch stands in the middle, alone.
func show_plan(side: Dictionary, phase: int, beside: Beside, worked_on: bool, middle := false, instead := {}) -> void:
	var preset: Dictionary = side["presets"][side["plan"]]
	var formation := Orders.by_man(side, instead if instead else preset["phases"][phase if preset["fluid"] else 0])
	var men: Array = side["men"]
	for i in ON_PITCH:
		_menu.show_film(_part("pitch", i, "Name"), i < men.size())
		_menu.show_film(_part("pitch", i, "Position"), i < men.size() and not (shows_condition and duty < 0))
		_menu.show_film(_part("pitch", i, "captain"), i == side["captain"])
		_show_condition("pitch", i, men[i] if i < men.size() else {})
		if i < men.size():
			_show_man(men[i], i, formation)
	_menu.set_text(_film + "/formation", "formation", name_of(formation["position"]), Page.LEFT, FORMATION_SCALE, Page.MATCH_BOLD, "", _colours[Page.WHITE])
	_menu.show_film(_film + "/phase", worked_on)
	_menu.set_text(_film + "/phase", "tacticsNameText", _lists.text(TEXTS_PHASES[phase]), Page.LEFT, BENCH_NAME_SCALE, Page.PES, "", _colours[Page.DARK])
	var turns: bool = preset["fluid"] and not middle
	_menu.play(_film + "/phase", "changableFormation_on" if turns else "changableFormation_off")
	_menu.play(_film + "/phase", "pageIcon_%d" % phase if turns else "pageIcon_none")
	_menu.stand_film(_film + "/pitch", "multiFormationIcon_%d" % phase if turns else "multiFormationIcon_off")  # the edges of the others behind it
	for i in ON_PITCH + BENCH:
		var frame := _part("pitch" if i < ON_PITCH else "bench", i % ON_PITCH if i < ON_PITCH else i - ON_PITCH, "frame")
		_menu.show_film(frame, framed.has(i))
		if framed.has(i):
			_menu.play(frame, framed[i])
	_menu.show_film(_film + "/bench", beside == Beside.BENCH)
	_menu.show_film(_film + "/styles", beside == Beside.STYLES)
	var to_middle := MIDDLE if middle else Vector2.ZERO
	_menu.move_clip(_film, "locatorUpperPlateGameFieldLeft", to_middle)
	_menu.show_film(_film + "/pitch", true)
	if beside == Beside.BENCH:
		_show_bench(side)
	elif beside == Beside.STYLES:
		_show_styles(preset["styles"])

func _show_man(man: Dictionary, i: int, formation: Dictionary) -> void:
	_menu.move_clip(_film + "/pitch", "player_%d" % i, turned(place(formation, i)) if turned_about else place(formation, i))
	var named := _part("pitch", i, "Name")
	_menu.set_picture(named, "playerImage", PORTRAIT % man["id"])
	show_name(named, man)
	var position: int = formation["position"][i]
	var plate := _part("pitch", i, "plate")
	_menu.play(_part("pitch", i, "Position"), "setPlay" if duty >= 0 else "pitchFigure")
	_menu.show_film(plate, duty < 0)
	_menu.show_film(_part("pitch", i, "number"), duty >= 0)
	if duty >= 0:
		var number: int = man["duty"][duty]
		_menu.play(_part("pitch", i, "number"), "abilityNumberBg_%d" % GROUNDS.bsearch(number))
		_menu.set_text(_part("pitch", i, "number"), "abilityNumber", str(number) if number else "", Page.CENTRE, PITCH_RATING_SCALE, Page.MATCH_BOLD, "", _colours[Page.DARK])
	show_plate(plate, man, position, rated_at if rated_at >= 0 else position)

func show_name(film: String, man: Dictionary) -> void:
	_name(film, "pitchPlayerName", man["shown_name"], PITCH_NAME_SCALE, true)

## at: the position his rating is for.
func show_plate(plate: String, man: Dictionary, position: int, at := position) -> void:
	_menu.play(plate, "position_" + POSITION_LABELS[position])
	_menu.set_text(plate, "overall", rating(man, at), Page.RIGHT, PITCH_RATING_SCALE, Page.MATCH_BOLD, "", _colours[Page.WHITE])

func _show_condition(where: String, i: int, man: Dictionary) -> void:
	var film := _part(where, i, "Condition")
	_menu.show_film(film, shows_condition and duty < 0 and not man.is_empty())
	if man.is_empty():
		return
	_menu.show_film(film + "/arrow", man["condition"] >= 0)
	if man["condition"] >= 0:
		_menu.play(film + "/arrow", "condition_%d" % (BEST_CONDITION - man["condition"]))
	_menu.set_texture(film, "gauge_bar", stamina_bar(man["stamina"]))

## A bar as wide as its place, filled as far as his strength goes. INF: read off PES's pictures, where a rested man's is of another green.
static func stamina_bar(percent: int) -> Texture2D:
	if not _bars.has(percent):
		var image := Image.create(BAR.x, BAR.y, false, Image.FORMAT_RGBA8)
		image.fill(BAR_EMPTY)
		image.fill_rect(Rect2i(0, 0, roundi(BAR.x * percent / 100.0), BAR.y), RESTED if percent == 100 else TIRING)
		_bars[percent] = ImageTexture.create_from_image(image)
	return _bars[percent]

func _show_bench(side: Dictionary) -> void:
	var men: Array = side["men"]
	for i in BENCH:
		var at := ON_PITCH + i
		_menu.show_film(_part("bench", i, "Name"), at < men.size())
		_menu.show_film(_part("bench", i, "Position"), at < men.size() and not shows_condition)
		_show_condition("bench", i, men[at] if at < men.size() else {})
		if at >= men.size():
			continue
		var man: Dictionary = men[at]
		var own: int = man["own_position"]
		_name(_part("bench", i, "Name"), "subPlayerName", man["shown_name"], BENCH_NAME_SCALE, false)
		_menu.show_film(_part("bench", i, "plate"), own >= 0)
		if own >= 0:
			_menu.play(_part("bench", i, "plate"), "position_" + POSITION_LABELS[own])
		_menu.set_text(_part("bench", i, "Position"), "overall", rating(man, rated_at if rated_at >= 0 else own), Page.CENTRE, BENCH_RATING_SCALE, Page.MATCH_BOLD, "", _colours[Page.DARK])
	_menu.play(_film + "/bench", "separator_off")
	_menu.set_text(_film + "/bench", "text_0", "" if before_match else _lists.text(TEXT_CHANGES), Page.RIGHT, 1.0, Page.PES, "", _colours[Page.DARK])
	_menu.set_text(_film + "/bench", "text_1", "" if before_match else _changes(side), Page.LEFT, 1.0, Page.PES, "", _colours[Page.DARK])

func _show_styles(styles: PackedByteArray) -> void:
	var film := _film + "/styles"
	for i in STYLES.size():
		var clip: String = STYLES.keys()[i]
		var texts: Array = STYLES[clip]
		_menu.set_text(film, clip + "_value", _lists.text(texts[1 + styles[i]]), Page.LEFT, 1.0, Page.PES, "", _colours[Page.DARK])
		_menu.set_text(film, clip + "_item", _lists.text(texts[0]), Page.LEFT, STYLE_NAME_SCALE, Page.PES, "", GREY)

func _name(film: String, clip: String, text: String, scale: float, on_pitch: bool) -> void:
	_menu.set_text(film, clip, text, Page.CENTRE if on_pitch else Page.LEFT, scale, Page.PES, "", _colours[Page.WHITE if on_pitch else Page.DARK])
	_menu.roll_text(film, clip)

func _changes(side: Dictionary) -> String:
	return "%d/%d" % [side["changes_left"], side["changes_allowed"]] if side["changes_allowed"] else str(side["changes_left"])

## His overall rating there; empty when PES gave none.
static func rating(man: Dictionary, position: int) -> String:
	var rating: int = man["rating"][position] if position >= 0 else 0
	return str(rating) if rating else ""

## The place of a man on the pitch's film, from its corner. The first man stands on the keeper's point unless freehand has moved him.
static func place(formation: Dictionary, i: int) -> Vector2:
	if i == 0 and formation["depth"][i] == KEEPERS_SPOT[0] and formation["width"][i] == KEEPERS_SPOT[1]:
		return KEEPER
	return spot(formation["depth"][i], formation["width"][i])

## The depth and width at a point of the pitch's film: spot() turned round, within the pitch's half that a formation is laid out on.
static func spot_at(at: Vector2) -> Vector2i:
	var share := (at - AREA.position) / AREA.size
	return Vector2i(clampi(roundi(lerpf(FARTHEST, NEAREST, share.y)), 0, 52), clampi(roundi(lerpf(LEFTMOST, RIGHTMOST, share.x)), 0, 104))

## The same place of the other side, who come towards us.
static func turned(at: Vector2) -> Vector2:
	return PITCH_MIDDLE * 2.0 - at

static func spot(depth: float, width: float) -> Vector2:
	return AREA.position + AREA.size * Vector2(inverse_lerp(LEFTMOST, RIGHTMOST, width), inverse_lerp(FARTHEST, NEAREST, depth))

## "4-2-1-3", as PES counts it (0x14152B200, 0x14150F220): defenders, holding and central midfielders, wide and attacking ones, forwards. A middle row
## without a man is left out.
static func name_of(positions: PackedByteArray) -> String:
	var rows := [0, 0, 0, 0]
	for position in positions:
		if position:
			rows[0 if position <= 3 else 1 if position <= 5 else 2 if position <= 8 else 3] += 1
	return "-".join(range(4).filter(func(row: int) -> bool: return row in [0, 3] or rows[row]).map(func(row: int) -> String: return str(rows[row])))
