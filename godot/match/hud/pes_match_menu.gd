extends CanvasLayer
## PES's menus before a match, from its own films (PesMenu), pictures and texts: the two teams, then the match menu with strips, stadium and match
## settings. docs/re/pes-re-prematch-menu.md. What there is to choose, and the order that comes of it: pes_match_choice.gd.
## Keys: arrows, Enter, Escape or Backspace; Page Up and Down in a list. The mouse points, clicks and turns lists.

signal chosen(order: String)  # for PesMatch.order

const Choice := preload("res://match/hud/pes_match_choice.gd")
const LAYER := 95  # above the match's curtain
const STAGE := Vector2(1920, 1080)
const FILM_HZ := 60.0
const PES := 0        # PES's numbers of its fonts
const MATCH_BOLD := 21
const FONTS := {PES: "common/menu/font/pes_fnt.bin", MATCH_BOLD: "common/menu/font/matchBold_fnt.bin"}
const FOLDER := "common/menu/%s.bin"
const TEXTURES: PackedStringArray = ["system/cmnTexture", "system/cmnTexturePes", "system/cmnPlate", "system/systemBgAnime_0_tex"]
const PLATES := "system/cmnPlate"
const PARTS := "system/cmnPartsPrimitive"
const EMBLEM := "common/render/symbol/emblemLc/emb_%04d_ll.png"
const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const BALL_PICTURE := "common/render/thumbnail/ball/ball_%03d.dds"
const BALL_RANDOM := "common/render/thumbnail/ball/ball_randam.dds"
const STADIUM_PICTURE := "common/render/thumbnail/stadium/st%03d.dds"
const STADIUM_RANDOM := "common/render/thumbnail/stadium/st_random.dds"
const LEFT := 0
const CENTRE := 1

# PES's colour table (0x1434C08D0, r g b a) and which of it the menus take; INF: read off its pictures, which these match.
const COLOURS := 0x1434C08D0
const COLOUR_COUNT := 0x50
const DARK := 0x00
const WHITE := 0x01
const CHOSEN := 0x4A

const TEXT_SIDES: Array[int] = [0x2BC01CC, 0x2BC01CD]
const TEXT_STRIPS := 0x12C0213
const TEXT_STADIUM := 0x20185      # "Stadium Settings"
const TEXT_SETTINGS := 0x2008D     # "Match Settings"
const TEXT_KICK_OFF := 0x12C0215
const TEXT_OK := 0x6C0001

const SIDES: Array[String] = ["home", "away"]
# The list's film (cmnTeamSelect): the open entry, four above it and four below, of which the outer ones only show while it turns.
const ABOVE := 4
const SLOTS: Array[String] = ["listItem_0", "listItem_1", "listItem_2", "listItem_3", "listItem_large", "listItem_5", "listItem_6", "listItem_7", "listItem_8"]
const TURN_FRAMES := 4  # scroll_up and scroll_down come to rest in so many; the next one belongs to the other label

enum Page { TEAMS, MATCH, STRIPS, STADIUM, SETTINGS }
enum Step { LEAGUE, TEAM, READY }

var _lists := PesMatchLists.new()
var _choice := Choice.new()
var _menu := PesMenu.new()
var _canvas := Node2D.new()
var _colours: Array[Color] = []
var _page := Page.TEAMS
var _frames := 0.0
var _later: Array[Array] = []  # frames to go, what to do then
var _step: Array[int] = [Step.LEAGUE, Step.LEAGUE]
var _league: Array[int] = [0, 0]  # which of the choice's leagues
var _at: Array[int] = [0, 0]      # which entry of the list is open
var _side := 0                    # whose list the keys turn
var _row := {}                    # by page: the row or button the keys are on

## program: what `pes_match STATE IMAGE --menu` prints.
func setup(library: PesLibrary, program: String) -> Error:
	layer = LAYER
	var err := _lists.open(library)
	if err != OK:
		return err
	_choice.setup(_lists, program)
	if _choice.leagues.is_empty():
		return ERR_DOES_NOT_EXIST
	for word: int in _lists.words(COLOURS, COLOUR_COUNT):
		_colours.append(Color8(word & 0xFF, word >> 8 & 0xFF, word >> 16 & 0xFF, word >> 24 & 0xFF))
	_menu.open(library)
	for number: int in FONTS:
		if err == OK:
			err = _menu.add_font(number, FONTS[number])
	for textures in TEXTURES:
		if err == OK:
			err = _menu.add_textures(FOLDER % textures)
	if err == OK:
		err = _menu.add_film("background", FOLDER % "system/systemBgAnime", "systemBgAnime")
	if err != OK:
		return err
	_menu.play("background", "bg_wait")
	_menu.play("background", "systemBg_0")
	_add_teams_page()
	_canvas.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	add_child(_canvas)
	visible = false
	return OK

## Opens on these two teams.
func open(home: int, away: int) -> void:
	for side in 2:
		_stand_on(side, home if side == 0 else away)
	_show_page(Page.TEAMS)
	visible = true

func _process(delta: float) -> void:
	if not visible:
		return
	_frames = minf(_frames + delta * FILM_HZ, FILM_HZ)
	while _frames >= 1.0:
		_frames -= 1.0
		_menu.advance(1)
		for due in _later:
			due[0] -= 1
		for due in _later.filter(func(d: Array) -> bool: return d[0] <= 0):
			due[1].call()
		_later = _later.filter(func(d: Array) -> bool: return d[0] > 0)
	_menu.draw_menu(_canvas.get_canvas_item(), _stage())

func _stage() -> Transform2D:
	var window := _canvas.get_viewport_rect().size
	var scale := minf(window.x / STAGE.x, window.y / STAGE.y)
	return Transform2D(0.0, Vector2(scale, scale), 0.0, (window - STAGE * scale) / 2.0)

func _show_page(page: Page) -> void:
	_page = page
	_menu.show_film("teams", page == Page.TEAMS)

# --- the two teams

func _add_teams_page() -> void:
	_menu.add_film("teams", FOLDER % "general/teamSelectMatch", "teamSelectMatch")
	for side in 2:
		var list := SIDES[side]
		_menu.add_film_in("teams", "teamSelect_" + list, "", list, FOLDER % "parts/cmnTeamSelect", "cmnTeamSelect", false)
		_menu.add_film_in(list, "headline", "", list + "/headline", FOLDER % PARTS, "cmnHeadline", true)
		_menu.add_film_in(list, "plate", "headline", list + "/plate", FOLDER % PLATES, "cmnPlateListHeader", true)
		_menu.add_film_in(list, "plate_1", "", list + "/open", FOLDER % PLATES, "cmnPlateChoiceArea", true)
		_menu.set_text(list + "/headline", "title", _lists.text(TEXT_SIDES[side]), CENTRE, 1.0, MATCH_BOLD, "", _colours[WHITE])
		_menu.play(list, "iconRatingUpdate_off")
		_menu.play(list, "_teamPower_off")
		_menu.play(list, "state_select")
		_menu.play(list, "scroll_stop")
	_menu.play("teams", "frameInProceed")

func _stand_on(side: int, team: int) -> void:
	for l in _choice.leagues.size():
		var at: int = _choice.leagues[l]["teams"].find(team)
		if at >= 0:
			_league[side] = l
			_choice.set_team(side, team)
	_step[side] = Step.LEAGUE
	_at[side] = _league[side]
	_fill(side)

func _entries(side: int) -> Array:
	return _choice.leagues if _step[side] == Step.LEAGUE else _choice.leagues[_league[side]]["teams"]

func _fill(side: int) -> void:
	var list := SIDES[side]
	var entries := _entries(side)
	var of_league: bool = _step[side] == Step.LEAGUE
	_menu.clear_fields(list)
	if not of_league:
		_menu.set_text(list, "leagueName", _choice.leagues[_league[side]]["name"], LEFT, 1.0, PES, "", _colours[WHITE])
	for slot in SLOTS.size():
		var clip := SLOTS[slot]
		var i := _at[side] + slot - ABOVE
		var empty := i < 0 or i >= entries.size()
		_menu.play(list, "choice_empty" if empty else "choice_default", clip)
		_menu.play(list, "emblem_off" if empty else "emblem_on", clip)
		_menu.play(list, "emblemCountry_off", clip)
		if empty:
			continue
		var open := slot == ABOVE
		var name: String = entries[i]["name"] if of_league else _choice.teams[entries[i]]["name"]
		_menu.play(list, "_color_%d" % (posmod(i, 2)), clip)
		_menu.set_text(list, "teamName", name, LEFT, 1.0, MATCH_BOLD if open else PES, clip, _colours[CHOSEN if open and side == _side else DARK])
		if of_league:
			_menu.set_picture(list, "emblemCompe", EMBLEM % entries[i]["competition"], clip)
		else:
			_menu.set_picture(list, "emblem", CREST % entries[i], clip)
