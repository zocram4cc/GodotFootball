extends "res://match/hud/pes_plan_men.gd"
## One man in PES's four pages: who he is, what he can do (two pages), and his skills and playing styles. Up and down show the next man, left and right
## the next page. PES's second column, for the man he is held against, stays empty as PES's does with nobody held.

const FRAME := "details"
const FILMS: Array[String] = ["details/common", "details/ability", "details/skills"]
const FILM_OF_PAGE: Array[int] = [0, 1, 1, 2]
const TITLES: Array[int] = [0x1A00A6, 0x150054, 0x150054, 0x1D0213]
const PRIMITIVES := "common/menu/system/cmnPartsPrimitive.bin"
const PARTS := "common/menu/parts/%s.bin"

# PES's texts, by number.
const TEXTS_BODY := {"age_item": 0x1901FA, "height_item": 0x230002, "weight_item": 0x230163, "favorFoot_item": 0x23001E,
		"listHeader_playerStrength": 0x1600074, "playerStrength_item_0": 0x31002D, "playerStrength_item_1": 0x240093, "playerStrength_item_2": 0x17016B}
const VALUES := {"age_value": "age", "height_value": "height", "weight_value": "weight"}
# In PES's order, by page.
const TEXTS_ABILITIES := {
	1: [0x240071, 0x240074, 0x180002, 0x240097, 0x240093, 0x240092, 0x240075, 0x240026, 0x24006C, 0x24002C, 0x24005E, 0x24006A, 0x24006B, 0x240028,
		0x240096, 0x240095, 0x240006],
	2: [0x240072, 0x240078, 0x240098, 0x240073, 0x1C0095, 0x1C0096, 0x1C0097, 0x1C0098, 0x240044, 0x240056, 0x240048, 0x24007B],
}
const FULL_ABILITIES := 25  # after them come four with a scale of their own, on the blue ground
const GROUND_SMALL := 0
const ROWS := 18
const TEXT_SKILLS := 0x160005B
const TEXT_COM_STYLES := 0x160005D
const SKILL_ROWS := 10
const COM_STYLE_ROWS := 5
const NOTHING := "-"
# The film's fields in the order of PES's positions.
const AREAS_OF_FILM: Array[String] = ["GK", "CB", "LSB", "RSB", "DMF", "CMF", "LMF", "RMF", "OMF", "LWF", "RWF", "ST", "CF"]
const FILM_PLACE := Vector2(0, 101)  # the films, 878 high, in the middle of the screen's 1080
const HEADING := 0.64

var _page := 0

static func of(at: int) -> RefCounted:
	var page := new()
	page._at = at
	page._with_bench = true
	return page

static func add(menu: PesMenu, half: String) -> void:
	var frame := "%s/%s" % [half, FRAME]
	_add_film(menu, half, FRAME, "gmPlanPlayerDetailFrame")
	menu.add_film_in(half, "titleHeadlineLrSwitchB", "", frame + "/switch", PRIMITIVES, "cmnLRSwitch", false)
	menu.set_text(frame + "/switch", "LR_left", Page.PAD_LEFT, Page.CENTRE, 1.0)
	menu.set_text(frame + "/switch", "LR_right", Page.PAD_RIGHT, Page.CENTRE, 1.0)
	menu.add_film_in(frame, "playerGraph", "", frame + "/graph", GRAPH, "playerGraph", false)
	prepare_graph(menu, frame + "/graph")
	for icon in 2:
		menu.add_film_in(frame, "iconPosition_%d" % icon, "playerInfo_0", "%s/0/%d" % [frame, icon], PlanSide.POSITIONS_SMALL, "cmnIconPositionGmPlan", false)
	menu.add_film_in(frame, "cmnParamChangeArrow", "playerInfo_0", frame + "/0/becomes", ARROW, "cmnParamChangeArrowDark", false)
	var common := "%s/%s" % [half, FILMS[0]]
	_add_film(menu, half, FILMS[0], "gmPlanPlayerDetail")
	menu.play(common, "mode_default")
	menu.add_film_in(common, "favorFoot", "playerInfo_0", common + "/foot", PARTS % "playerFavorFootSmall", "playerFavorFootSmall", false)
	menu.add_film_in(common, "playerPositionArea", "playerInfo_0", common + "/areas", PARTS % "playerPositionArea", "playerPositionArea", false)
	for i in 3:
		menu.add_film_in(common, "playerStrength_%d" % i, "playerInfo_0", "%s/stars_%d" % [common, i], PARTS % "playerStrength", "playerStrength", false)
	var ability := "%s/%s" % [half, FILMS[1]]
	_add_film(menu, half, FILMS[1], "gmPlanPlayerAbility")
	for row in ROWS:
		menu.add_film_in(ability, "abilityNumber_0", "c_list_%d" % row, "%s/%d" % [ability, row], PRIMITIVES, "cmnAbilityNumber", false)
	_add_film(menu, half, FILMS[2], "gmPlanPlayerDetailPlayingStyle")

static func _add_film(menu: PesMenu, half: String, film: String, movie: String) -> void:
	menu.add_film_in("base", "homeLocatorMain" if half == "home" else "awayLocatorMain", "", "%s/%s" % [half, film], PlanSide.PLAN, movie, false)
	menu.move_clip("%s/%s" % [half, film], "main", FILM_PLACE)

static func hide(menu: PesMenu, half: String) -> void:
	for film: String in FILMS + [FRAME, FRAME + "/switch"]:
		menu.show_film("%s/%s" % [half, film], false)

func below() -> String:
	return ""

func fill() -> void:
	var half: String = plan.half().film()
	plan.half().show_details_plate(plan.lists.text(TITLES[_page]))
	for film: String in [FRAME, FRAME + "/switch", FILMS[FILM_OF_PAGE[_page]]]:
		plan.menu.show_film("%s/%s" % [half, film], true)
	_text(FRAME + "/switch", "page_current", str(_page + 1), Page.CENTRE, HEADING, "", Page.DARK)
	_text(FRAME + "/switch", "page_all", str(TITLES.size()), Page.CENTRE, HEADING, "", Page.DARK)
	_text(FRAME + "/switch", "slash", "/", Page.CENTRE, HEADING, "", Page.DARK)
	var man: Dictionary = _men()[_at]
	_show_info(0, man, _position(_at))
	_show_figure([man])
	match _page:
		0: _show_common(man)
		3: _show_skills(man)
		_: _show_abilities(man)

func _info_film() -> String:
	return "%s/%s" % [plan.half().film(), FRAME]

func _ink() -> Color:
	return plan.colours[Page.WHITE]

func _text(film: String, clip: String, text: String, align := Page.CENTRE, scale := 1.0, in_clip := "", colour := Page.WHITE) -> void:
	plan.menu.set_text("%s/%s" % [plan.half().film(), film], clip, text, align, scale, Page.PES, in_clip, plan.colours[colour])

func _show_common(man: Dictionary) -> void:
	var film := FILMS[0]
	for clip: String in TEXTS_BODY:
		_text(film, clip, plan.lists.text(TEXTS_BODY[clip]), Page.CENTRE, HEADING if clip.begins_with("list") else 1.0)
	for clip: String in VALUES:
		_text(film, clip, str(man[VALUES[clip]]), Page.CENTRE, 1.0, "playerInfo_0")
		_text(film, clip, NOTHING, Page.CENTRE, 1.0, "playerInfo_1")
	_text(film, "playStyle", plan.lists.text(man["playing_style"]) if man["playing_style"] else NOTHING, Page.CENTRE, 1.0, "playerInfo_0")
	var whole: String = plan.half().film() + "/" + film
	plan.menu.play(whole + "/foot", "favorFoot_left" if man["left_footed"] else "favorFoot_right")
	for i in 3:
		plan.menu.play("%s/stars_%d" % [whole, i], "numStars_%d" % man["inspire"][i])
	plan.menu.play(whole + "/areas", "GK_on" if man["aptitude"][0] else "GK_off")
	for position in AREAS_OF_FILM.size():
		plan.menu.play(whole + "/areas", "playLevel_%d" % man["aptitude"][position], "panel_" + AREAS_OF_FILM[position])

func _show_abilities(man: Dictionary) -> void:
	var texts: Array = TEXTS_ABILITIES[_page]
	var before: int = 0 if _page == 1 else TEXTS_ABILITIES[1].size()
	for row in ROWS:
		var clip := "c_list_%d" % row
		var there := row < texts.size()
		plan.menu.play(_ability_film(), "value_abilityNumber", clip)
		plan.menu.set_colour(_ability_film(), clip, Color.WHITE if there else Color.TRANSPARENT)
		_text(FILMS[1], "itemName", plan.lists.text(texts[row]) if there else "", Page.CENTRE, 1.0, clip)
		if there:
			var value: int = man["abilities"][before + row]
			var box := "%s/%d" % [_ability_film(), row]
			plan.menu.play(box, "abilityNumberBg_%d" % (GROUND_SMALL if before + row >= FULL_ABILITIES else PlanSide.GROUNDS.bsearch(value)))
			plan.menu.set_text(box, "abilityNumber", str(value), Page.CENTRE, 1.0, Page.PES, "", plan.colours[Page.DARK])

func _ability_film() -> String:
	return "%s/%s" % [plan.half().film(), FILMS[1]]

func _show_skills(man: Dictionary) -> void:
	_text(FILMS[2], "subHead_text_0", plan.lists.text(TEXT_SKILLS), Page.CENTRE, HEADING)
	_text(FILMS[2], "subHead_text_1", plan.lists.text(TEXT_COM_STYLES), Page.CENTRE, HEADING)
	_show_list("skill_%d", SKILL_ROWS, man["skills"])
	_show_list("playStyleCom_%d", COM_STYLE_ROWS, man["com_styles"])

func _show_list(clip: String, rows: int, texts: PackedInt32Array) -> void:
	for row in rows:
		_text(FILMS[2], clip % row, plan.lists.text(texts[row]) if row < texts.size() else NOTHING, Page.CENTRE, 1.0, "page_0")

# --- keys and mouse

func move(across: int, down: int) -> void:
	if across:
		_page = posmod(_page + across, TITLES.size())
	if down:
		_at = posmod(_at + down, _count())
	plan.sound(Page.SOUND_MOVE)
	fill()

func man_at_hand() -> int:
	return -1

func confirm() -> void:
	pass

func back() -> bool:
	return false

func point(_place: Vector2) -> void:
	pass

func click(_place: Vector2) -> void:
	pass
