extends "res://match/hud/pes_plan_men.gd"
## One man in PES's four pages: who he is, what he can do (two pages), and his skills and playing styles. Up and down show the next man, left and right
## the next page. PES's second column, for the man he is held against, stays empty as PES's does with nobody held, but for what our cards do.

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
	1: [0x240071, 0x240074, 0x2300B3, 0x240097, 0x240093, 0x240092, 0x240075, 0x240026, 0x24006C, 0x24002C, 0x24005E, 0x24006A, 0x24006B, 0x240028,
		0x240096, 0x240095, 0x240006],
	2: [0x240072, 0x240078, 0x240098, 0x240073, 0x1C0095, 0x1C0096, 0x1C0097, 0x1C0098, 0x240044, 0x240056, 0x240048, 0x24007B],
}
const STEPS_FROM := 25  # the last four count steps from 1, up to these; INF: their ground goes by the share, as that of the others by the number
const MOST_STEPS: Array[int] = [4, 4, 8, 3]
const ROWS := 18
const TEXT_SKILLS := 0x160005B
const TEXT_COM_STYLES := 0x160005D
const SKILL_ROWS := 10
const COM_STYLE_ROWS := 5
# How well he knows a position, 0 to 2. INF: the last by PES's picture, the middle one between them.
const AREA_COLOURS: Array[Color] = [Color.TRANSPARENT, Color(0, 1, 0.76, 0.4), Color(0, 1, 0.76)]
const HEADING := 0.785
const COMMON_LINES := 8
const LINE_BELOW := "cmnPlateUnderLineB"
const NOTHING := "-"
# By PES's numbers of them: 0x140EA67B0, 0x140EA67F0, 0x1415132B0.
const TEXTS_STYLES: Array[int] = [0x19003D, 0x1600015, 0x1600016, 0x160001B, 0x250002, 0x25005E, 0x25005F, 0x250069, 0x25006A, 0x1600009,
		0x250060, 0x250061, 0x250062, 0x25006B, 0x160003B, 0x250064, 0x25006C, 0x250066, 0x250065, 0x160003E, 0x250067, 0x250068]
const TEXTS_SKILLS: Array[int] = [0x160004E, 0x1600067, 0x160002C, 0x160004F, 0x1600050, 0x1600068, 0x160005E, 0x160005F, 0x1600069,
		0x1600061, 0x160003D, 0x160006A, 0x1600072, 0x1600042, 0x160006B, 0x160006C, 0x1600052, 0x1600062, 0x1600053, 0x1600054, 0x1600073,
		0x1600055, 0x1600056, 0x1600057, 0x1600063, 0x160006D, 0x1600064, 0x1600058, 0x160006E, 0x25001B, 0x160004B, 0x160006F, 0x1600070,
		0x1600065, 0x250023, 0x160003F, 0x1600071, 0x1600066, 0x1600059, 0x1600030, 0x1600060]
const TEXTS_COM_STYLES: Array[int] = [0x160000B, 0x160000D, 0x160004C, 0x1600012, 0x160004D, 0x160000F, 0x1600013]
# Skills of ours (src/pes/player_skills), which PES has no texts for: in the order of their bits, from the one behind PES's last.
# Each with what it does (src/pes/player_skills/README.md), which PES's empty second column has room for.
# What the computer does with them: docs/re/pes-re-card-triggers.md.
const RARE_FOR_COM := " Hardly ever used by COM."
const NOT_FOR_COM := " Not used by COM."
const CARDS := {
	"All Out": "Runs at his top pace without the ball.",
	"Sweeper Keeper": "Comes far off his line.",
	"Feint Artist": "Neymar's feints and sole touches." + RARE_FOR_COM,
	"Lurker": "Waits by the box, starts runs freely.",
	"Storming Full Back": "Overtakes the man on the ball.",
	"Thunder Free Kick": "Harder free kicks with more swerve.",
	"Joga Bonito": "Ronaldinho's feints and touches. COM: feints rarely.",
	"Step Master": "Cristiano Ronaldo's feints and kicks. COM: no feints.",
	"Cut-in Touch": "Cuts inside with a double touch.",
	"Curl Master": "Beckham's curled long kick.",
	"Show Fall": "Neymar's way of falling." + RARE_FOR_COM,
	"Sole Trap": "Takes high balls under the sole.",
	"Roulette Touch": "First touch as a roulette.",
	"Chapeau Touch": "Flicks the ball over his man." + NOT_FOR_COM,
	"Sombrero Touch": "Traps the ball as a sombrero." + NOT_FOR_COM,
	"Turning Lean": "Leans into turns like Figo.",
	"Raw Strike": "Kicks with less correction of the aim.",
	"Box Crosser": "A move of his own for balls into the box.",
	"Eighth Move": "A move of his own; what it does is not known.",
	"Switch Turn": "Two turns of his own.",
	"Nedved Drive": "Nedved's curled long kick.",
	"Outside Touch": "Short passes with the outside of the foot.",
	"Robben Drive": "Robben's long instep kick." + RARE_FOR_COM,
}
# The film's fields in the order of PES's positions.
const AREAS_OF_FILM: Array[String] = ["GK", "CB", "LSB", "RSB", "DMF", "CMF", "LMF", "RMF", "OMF", "LWF", "RWF", "ST", "CF"]
const FILM_PLACE := Vector2(0, 101)  # the films, 878 high, in the middle of the screen's 1080

var _page := 0
static var _areas := {}  # textures by how well he knows it

static func of(at: int) -> RefCounted:
	var page := new()
	page._at = at
	page._with_bench = true
	return page

static func add(menu: PesMenu, half: String) -> void:
	var frame := "%s/%s" % [half, FRAME]
	_add_film(menu, half, FRAME, "gmPlanPlayerDetailFrame")
	menu.add_film_in(frame, "plate", "", frame + "/plate", PlanSide.PLATES, "cmnPlateHelpBoxB", true)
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
	_add_lines(menu, common, "plate_%d", COMMON_LINES)
	menu.add_film_in(common, "favorFoot", "playerInfo_0", common + "/foot", PARTS % "playerFavorFootSmall", "playerFavorFootSmall", false)
	menu.add_film_in(common, "playerPositionArea", "playerInfo_0", common + "/areas", PARTS % "playerPositionArea", "playerPositionArea", false)
	for i in 3:
		menu.add_film_in(common, "playerStrength_%d" % i, "playerInfo_0", "%s/stars_%d" % [common, i], PARTS % "playerStrength", "playerStrength", false)
	var ability := "%s/%s" % [half, FILMS[1]]
	_add_film(menu, half, FILMS[1], "gmPlanPlayerAbility")
	for row in ROWS:
		menu.add_film_in(ability, "abilityNumber_0", "c_list_%d" % row, "%s/%d" % [ability, row], PRIMITIVES, "cmnAbilityNumber", false)
		menu.add_film_in(ability, "plate", "c_list_%d" % row, "%s/%d/line" % [ability, row], PlanSide.PLATES, LINE_BELOW, true)
	_add_film(menu, half, FILMS[2], "gmPlanPlayerDetailPlayingStyle")
	_add_lines(menu, "%s/%s" % [half, FILMS[2]], "plate_%d", SKILL_ROWS + COM_STYLE_ROWS)

static func _add_film(menu: PesMenu, half: String, film: String, movie: String) -> void:
	menu.add_film_in("base", "homeLocatorMain" if half == "home" else "awayLocatorMain", "", "%s/%s" % [half, film], PlanSide.PLAN, movie, false)
	menu.move_clip("%s/%s" % [half, film], "main", FILM_PLACE)

static func _add_lines(menu: PesMenu, film: String, clip: String, count: int) -> void:
	for i in count:
		menu.add_film_in(film, clip % i, "", "%s/line_%d" % [film, i], PlanSide.PLATES, LINE_BELOW, true)

static func hide(menu: PesMenu, half: String) -> void:
	for film: String in FILMS + [FRAME, FRAME + "/switch"]:
		menu.show_film("%s/%s" % [half, film], false)

func below() -> String:
	return ""

func fill() -> void:
	var half: String = plan.half().film()
	hide(plan.menu, half)
	plan.half().show_details_plate(plan.lists.text(TITLES[_page]))
	for film: String in [FRAME, FRAME + "/switch", FILMS[FILM_OF_PAGE[_page]]]:
		plan.menu.show_film("%s/%s" % [half, film], true)
	_text(FRAME + "/switch", "page_current", str(_page + 1), false, "", Page.DARK)
	_text(FRAME + "/switch", "page_all", str(TITLES.size()), false, "", Page.DARK)
	_text(FRAME + "/switch", "slash", "/", false, "", Page.DARK)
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

func _text(film: String, clip: String, text: String, heading := false, in_clip := "", colour := Page.WHITE) -> void:
	plan.menu.set_text("%s/%s" % [plan.half().film(), film], clip, text, Page.CENTRE, HEADING if heading else 1.0, Page.MATCH_BOLD if heading else Page.PES,
			in_clip, plan.colours[colour])

func _show_common(man: Dictionary) -> void:
	var film := FILMS[0]
	var details: Dictionary = man["details"]
	for clip: String in TEXTS_BODY:
		_text(film, clip, plan.lists.text(TEXTS_BODY[clip]), clip.begins_with("list"))
	for clip: String in VALUES:
		_text(film, clip, str(details[VALUES[clip]]), false, "playerInfo_0")
		_text(film, clip, NOTHING, false, "playerInfo_1")
	_text(film, "playStyle", plan.lists.text(TEXTS_STYLES[details["playing_style"]]), false, "playerInfo_0")
	var whole: String = plan.half().film() + "/" + film
	plan.menu.play(whole + "/foot", "favorFoot_left" if details["left_footed"] else "favorFoot_right")
	for i in 3:
		plan.menu.play("%s/stars_%d" % [whole, i], "numStars_%d" % details["inspire"][i])
	plan.menu.play(whole + "/areas", "GK_on" if man["aptitude"][0] else "GK_off")
	for position in AREAS_OF_FILM.size():
		plan.menu.set_texture(whole + "/areas", "plate", _area(man["aptitude"][position]), "panel_" + AREAS_OF_FILM[position])

static func _area(knows: int) -> Texture2D:
	if not _areas.has(knows):
		var image := Image.create(1, 1, false, Image.FORMAT_RGBA8)
		image.fill(AREA_COLOURS[knows])
		_areas[knows] = ImageTexture.create_from_image(image)
	return _areas[knows]

func _show_abilities(man: Dictionary) -> void:
	var texts: Array = TEXTS_ABILITIES[_page]
	var before: int = 0 if _page == 1 else TEXTS_ABILITIES[1].size()
	for row in ROWS:
		var clip := "c_list_%d" % row
		var there := row < texts.size()
		plan.menu.play(_ability_film(), "value_abilityNumber", clip)
		plan.menu.set_colour(_ability_film(), clip, Color.WHITE if there else Color.TRANSPARENT)
		_text(FILMS[1], "itemName", plan.lists.text(texts[row]) if there else "", false, clip)
		if there:
			var value: int = man["details"]["ability"][before + row]
			var box := "%s/%d" % [_ability_film(), row]
			var which := before + row
			var share: int = value if which < STEPS_FROM else 100 * value / MOST_STEPS[which - STEPS_FROM]
			plan.menu.play(box, "abilityNumberBg_%d" % PlanSide.GROUNDS.bsearch(share))
			plan.menu.set_text(box, "abilityNumber", str(value), Page.CENTRE, 1.0, Page.PES, "", plan.colours[Page.DARK])

func _ability_film() -> String:
	return "%s/%s" % [plan.half().film(), FILMS[1]]

func _show_skills(man: Dictionary) -> void:
	_text(FILMS[2], "subHead_text_0", plan.lists.text(TEXT_SKILLS), true)
	_text(FILMS[2], "subHead_text_1", plan.lists.text(TEXT_COM_STYLES), true)
	_show_list("skill_%d", SKILL_ROWS, TEXTS_SKILLS, man["details"]["skills"], CARDS)
	_show_list("playStyleCom_%d", COM_STYLE_ROWS, TEXTS_COM_STYLES, man["details"]["com_styles"])

# has: a bit for each of the texts, then for each of our cards behind them. Ours are shown first: a man can have more than the page has lines.
func _show_list(clip: String, rows: int, texts: Array[int], has: int, cards := {}) -> void:
	var own := (range(texts.size(), texts.size() + cards.size()) + range(texts.size())).filter(func(i: int) -> bool: return has >> i & 1)
	for row in rows:
		var line := NOTHING
		var about := ""
		if row < own.size():
			var card: String = "" if own[row] < texts.size() else cards.keys()[own[row] - texts.size()]
			line = card if card else plan.lists.text(texts[own[row]])
			about = cards.get(card, "")
		_text(FILMS[2], clip % row, line, false, "page_0")
		_text(FILMS[2], clip % row, about, false, "page_1")

# --- keys and mouse

func move(across: int, down: int) -> void:
	if across:
		_page = posmod(_page + across, TITLES.size())
	if down:
		_at = posmod(_at + down, _count())
	plan.sound(Page.SOUND_PAGE if across else Page.SOUND_MOVE)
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
