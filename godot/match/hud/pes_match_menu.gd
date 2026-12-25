extends CanvasLayer
## PES's menus before a match, from its own films (PesMenu), pictures, texts and sounds: the two teams, then the match menu with strips, stadium and
## match settings. docs/re/pes-re-prematch-menu.md. What there is to choose, and the order that comes of it: pes_match_choice.gd.
## Keys: arrows, Enter, Escape or Backspace; Page Up and Down in a list; R: a random entry. The mouse points and clicks, the wheel turns lists and
## choices, the right button returns.

signal chosen(order: String)  # for PesMatch.order
signal left  # without a choice
signal sounded(cue: String)   # one of PES's menu sounds

const Choice := preload("res://match/hud/pes_match_choice.gd")
const Models := preload("res://match/hud/pes_menu_models.gd")
const LAYER := 95  # above the match's curtain
const STAGE := Vector2(1920, 1080)
const FILM_HZ := 60.0
const PES := 0        # PES's numbers of its fonts
const MATCH_BOLD := 21
const ICONS := -1     # PesHud's for the coloured pictures among the letters
const FONTS := {PES: "common/menu/font/pes_fnt.bin", MATCH_BOLD: "common/menu/font/matchBold_fnt.bin", ICONS: "common/menu/font/ext_fnt.bin"}
const FOLDER := "common/menu/%s.bin"
const TEXTURES: PackedStringArray = ["system/cmnTexture", "system/cmnTexturePes", "system/cmnPlate", "system/systemBgAnime_0_tex"]
const PLATES := "system/cmnPlate"
const PARTS := "system/cmnPartsPrimitive"
const COMPOSITE := "system/cmnPartsComposite"
const MATCH_BACKGROUND := "system/systemBg_tex/systemBgMlFavoritePlayers"  # INF: the one PES's pictures of the match menu show
const EMBLEM := "common/render/symbol/emblemLc/emb_%04d_ll.png"
const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const FLAG := "common/render/symbol/flag/flag_%03d_ll.png"
const BALL_PICTURE := "common/render/thumbnail/ball/ball_%03d.dds"
const BALL_RANDOM := "common/render/thumbnail/ball/ball_randam.dds"
const STADIUM_PICTURE := "common/render/thumbnail/stadium/st%03d.dds"
const STADIUM_HOME := "common/render/thumbnail/stadium/st_home.dds"
const STADIUM_RANDOM := "common/render/thumbnail/stadium/st_random.dds"
const LEFT := 0
const CENTRE := 1
const RIGHT := 2

# PES's colour table (0x1434C08D0, r g b a) and which of it the menus take; INF: read off its pictures, which these match.
const COLOURS := 0x1434C08D0
const COLOUR_COUNT := 0x50
const DARK := 0x00
const WHITE := 0x01
const CHOSEN := 0x4A

const TEXT_SIDES: Array[int] = [0x2BC01CC, 0x2BC01CD]
const TEXT_STRIPS := 0x12C0213
const TEXT_STADIUM := 0x12C0214
const TEXT_KICK_OFF := 0x12C0215
const TEXT_SETTINGS := 0x12C0217
const TEXT_KEEPER := 0x650001
const TEXT_LINES: Array[int] = [0x65001F, 0x650011, 0x650003]  # FW, MF, DF
const TEXT_OK := 0x6C0019
const TEXT_CONFIRM := 0x6C0023
const TEXT_RETURN := 0x6C0029
const TEXT_RANDOM := 0x6C003A
const PAD_CONFIRM := "\uE001"
const PAD_RETURN := "\uE000"
const PAD_RANDOM := "\uE002"

const SOUND_MOVE := "SE_SYS_CURSOR"
const SOUND_CONFIRM := "SE_SYS_DECIDE"
const SOUND_RETURN := "SE_SYS_CANCEL"
const SOUND_KICK_OFF := "SE_DECIDE_KICKOFF"

const SIDES: Array[String] = ["home", "away"]
# The list's film (cmnTeamSelect): the open entry, four above it and four below, of which the outer ones only show while it turns.
const ABOVE := 4
const SLOTS: Array[String] = ["listItem_0", "listItem_1", "listItem_2", "listItem_3", "listItem_large", "listItem_5", "listItem_6", "listItem_7", "listItem_8"]
const TURN_FRAMES := 4  # scroll_up and scroll_down come to rest in so many; the next one belongs to the other label
const PAGE := 7
const LINES: Array[String] = ["FW", "MF", "DF"]
const GAUGE_WIDTH := 320.0  # of the strengths' bars, from gauge_min to gauge_max

enum Page { TEAMS, MATCH, STRIPS, STADIUM, SETTINGS }
enum Step { LEAGUE, TEAM, READY }
const FILMS := {Page.TEAMS: "teams", Page.MATCH: "match", Page.STRIPS: "strips", Page.STADIUM: "stadium", Page.SETTINGS: "settings"}

# The match menu's buttons, left to right; PES has the game plan and the camera among them, which are not here.
const BUTTONS: Array[int] = [TEXT_STRIPS, TEXT_STADIUM, TEXT_KICK_OFF, TEXT_SETTINGS]
const BUTTON_PAGES: Array[int] = [Page.STRIPS, Page.STADIUM, -1, Page.SETTINGS]
const KICK_OFF := 2
const FIRST_BUTTON := 2  # the film's clip c_button_2 is the first that shows

const STRIP_ICONS: Array[String] = ["icon_home", "icon_away"]
const STADIUM_ICONS: Array[String] = ["icon_stadium", "icon_time", "icon_weather", "icon_grassLength", "icon_pitchCondition"]
const SETTING_ICONS: Array[String] = ["icon_matchLevel", "icon_matchTime", "icon_ExtraTime", "icon_PK", "icon_numSubs", "icon_conditionHome", "icon_conditionAway",
		"icon_injury", "icon_ball"]
const SELECTOR_WIDENED := Vector2(257, 0)  # cmnSelector is 400 wide, its place in a row 657
const HELP_WIDTH := 1350.0  # the help box without its margins
const HELP_TEXT_MOVED := Vector2(-7.1, 0)  # cmnHelpBox is stretched from 1142 to 1422, its text's margin of 36 is not
const WEATHER_PICTURE := "general/matchMenuStadium_tex/matchMenuStadium_%s"
const WEATHERS: Array[String] = ["random", "sun", "cloud", "rain", "snow"]  # down the picture (0x140ABA5D0)

var _lists := PesMatchLists.new()
var _choice := Choice.new()
var _menu := PesMenu.new()
var _models := Models.new()
var _canvas := Node2D.new()
var _colours: Array[Color] = []
var _page := Page.TEAMS
var _frames := 0.0
var _turning: Array[int] = [0, 0]  # frames until a list stands still again
var _step: Array[int] = [Step.LEAGUE, Step.LEAGUE]
var _league: Array[int] = [0, 0]  # which of the choice's leagues
var _at: Array[int] = [0, 0]      # which entry of the list is open
var _side := 0                    # whose list the keys turn
var _row := {Page.MATCH: KICK_OFF, Page.STRIPS: 0, Page.STADIUM: 0, Page.SETTINGS: 0}  # the row or button the keys are on
var _footer: Array[Array] = []    # from, to (stage), what a click there does
var _in_teams := true
var _over_a_match := false        # it can be left without a choice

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
	_menu.add_film("match background", FOLDER % "system/systemBgTexture", "systemBgTexture")
	_menu.set_sheet("match background", "bg", FOLDER % MATCH_BACKGROUND)
	_menu.show_film("match background", false)
	_add_teams_page()
	_add_match_page()
	_add_strips_page()
	_add_stadium_page()
	_add_settings_page()
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	var black := ColorRect.new()  # beside the stage, in a window of another shape
	black.color = Color.BLACK
	black.set_anchors_preset(Control.PRESET_FULL_RECT)
	black.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(black)
	_canvas.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	add_child(_canvas)
	add_child(_models)
	_models.setup(library, _lists)
	visible = false
	return OK

## Opens on these two teams (0: the first there is). over_a_match: Return on the first page closes it.
func open(home: int, away: int, over_a_match := false) -> void:
	_over_a_match = over_a_match
	_side = 0
	for side in 2:
		_stand_on(side, home if side == 0 else away)
	for page: int in FILMS:
		_menu.show_film(FILMS[page], page == Page.TEAMS)
	_page = Page.TEAMS
	_enter_page()
	_menu.play("footer", "frameInProceed")
	visible = true

func close() -> void:
	visible = false
	_models.clear()

func _process(delta: float) -> void:
	if not visible:
		return
	_frames = minf(_frames + delta * FILM_HZ, FILM_HZ)
	while _frames >= 1.0:
		_frames -= 1.0
		_menu.advance(1)
		for side in 2:
			if _turning[side] > 0:
				_turning[side] -= 1
				if _turning[side] == 0:
					_menu.play(SIDES[side], "scroll_stop")
	_show_models()
	_menu.draw_menu(_canvas.get_canvas_item(), _stage())

func _stage() -> Transform2D:
	var window := _canvas.get_viewport_rect().size
	var scale := minf(window.x / STAGE.x, window.y / STAGE.y)
	return Transform2D(0.0, Vector2(scale, scale), 0.0, (window - STAGE * scale) / 2.0)

func _turn_to(page: Page, back: bool) -> void:
	_menu.turn_film(FILMS[_page], "returnOut" if back else "frameOut")
	_menu.turn_film(FILMS[page], "returnIn" if back else "frameIn")
	_page = page
	_enter_page()

func _enter_page() -> void:
	var before_match := _page == Page.TEAMS
	if before_match != _in_teams:
		_in_teams = before_match
		_menu.show_film("match background", not before_match)
		_menu.play("match background", "bg_fadeIn")
	match _page:
		Page.MATCH: _fill_match_page()
		Page.STRIPS: _fill_strips()
		Page.STADIUM: _fill_stadium()
		Page.SETTINGS: _fill_settings()
	var entries := [[PAD_CONFIRM, TEXT_CONFIRM, _confirm]] if _page in [Page.TEAMS, Page.MATCH] else []
	entries.append([PAD_RETURN, TEXT_RETURN, _return])
	if _page == Page.TEAMS:
		entries.append([PAD_RANDOM, TEXT_RANDOM, _pick_random])
	_fill_footer(entries)

# One line of the pad's buttons and what they do; PES places each by its width.
func _fill_footer(entries: Array) -> void:
	_footer.clear()
	var line := ""
	var from := _menu.box_of("footer", "text", "button_0").position.x
	for entry: Array in entries:
		var start := from + _menu.text_width(line, PES, 1.0)
		line += "%s %s" % [entry[0], _lists.text(entry[1])]
		_footer.append([start, from + _menu.text_width(line, PES, 1.0), entry[2]])
		line += "  "
	_menu.set_text("footer", "text", line, LEFT, 1.0, PES, "button_0", _colours[WHITE])

# --- parts

func _add_headline(film: String, text: String) -> void:
	_menu.add_film_in(film, "headline", "", film + "/headline", FOLDER % PARTS, "cmnHeadline", true)
	_menu.set_text(film + "/headline", "title", text, CENTRE, 1.0, MATCH_BOLD, "", _colours[WHITE])

func _add_plate(film: String, clip: String, plate: String, in_clip := "") -> String:
	var name := "/".join([film, in_clip, clip])
	_menu.add_film_in(film, clip, in_clip, name, FOLDER % PLATES, plate, true)
	return name

func _add_arrows(film: String, in_clip: String) -> void:
	for i in 2:
		var arrow := "%s/%s/arrow_%d" % [film, in_clip, i]
		_menu.add_film_in(film, "arrow_%d" % i, in_clip, arrow, FOLDER % PARTS, "cmnArrowH", false)
		_menu.play(arrow, "flip_left" if i == 0 else "flip_right")
		_menu.play(arrow, "cursorOver")

# The rows of a page: a plate each, by turns of two shades, a picture, and a selector.
func _add_rows(film: String, icons: Array[String], selectors := true) -> void:
	for i in icons.size():
		var row := "choice_%d" % i
		_menu.play(_add_plate(film, "plate", "cmnPlateChoiceArea", row), "color_%d" % (i % 2))
		_menu.play(film, icons[i], row)
		if selectors:
			var selector := "%s/%s/selector" % [film, row]
			_menu.add_film_in(film, "selector", row, selector, FOLDER % PARTS, "cmnSelector", false)
			_menu.move_clip(selector, "arrow_1", SELECTOR_WIDENED)
			_add_arrows(selector, "")
		else:
			_add_arrows(film, row)

func _fill_rows(film: String, rows: Array[Dictionary], at: int) -> void:
	for i in rows.size():
		var row := "choice_%d" % i
		var on := i == at
		var label := "cursorOver" if on else "cursorOut"
		_menu.play(film, label, row)
		_menu.play("%s/%s/plate" % [film, row], label)
		_menu.play("%s/%s/selector" % [film, row], label)
		_menu.set_text(film, "text", rows[i]["label"], LEFT, 1.0, PES, row, _colours[CHOSEN if on else DARK])
		if not rows[i]["options"].is_empty():
			_menu.set_text(film, "selector", rows[i]["options"][rows[i]["at"]].get("text", ""), CENTRE, 1.0, PES, row, _colours[CHOSEN if on else DARK])

func _set_count(film: String, clip: String, at: int, of: int) -> void:
	_menu.set_text(film, "number_current", str(at + 1), RIGHT, 1.0, MATCH_BOLD, clip, _colours[WHITE])
	_menu.set_text(film, "slash", "/", CENTRE, 1.0, MATCH_BOLD, clip, _colours[WHITE])
	_menu.set_text(film, "number_all", str(of), LEFT, 1.0, MATCH_BOLD, clip, _colours[WHITE])

# --- the two teams

func _add_teams_page() -> void:
	_menu.add_film("teams", FOLDER % "general/teamSelectMatch", "teamSelectMatch")
	for side in 2:
		var list := SIDES[side]
		_menu.add_film_in("teams", "teamSelect_" + list, "", list, FOLDER % "parts/cmnTeamSelect", "cmnTeamSelect", false)
		_add_headline(list, _lists.text(TEXT_SIDES[side]))
		_menu.add_film_in(list, "plate", "headline", list + "/plate", FOLDER % PLATES, "cmnPlateListHeader", true)
		_menu.add_film_in(list, "plate_1", "", list + "/open", FOLDER % PLATES, "cmnPlateChoiceArea", true)
		_menu.play(list, "iconRatingUpdate_off")
		_menu.add_film_in(list, "loaderSwf", "teamPower", list + "/power", FOLDER % "parts/cmnTeamSelect", "cmnTeamSelectTeamPower", false)
		_menu.play(list + "/power", "teamPower_active")
		_menu.play(list + "/power", "switch_gauge")
		for line in LINES.size():
			_menu.set_text(list + "/power", LINES[line] + "_item", _lists.text(TEXT_LINES[line]), LEFT, 1.0, PES)
		_menu.play(list, "scroll_stop")
	_menu.play("teams", "frameInProceed")
	_menu.finish("teams")

func _stand_on(side: int, team: int) -> void:
	_league[side] = 0
	for l in _choice.leagues.size():
		if _choice.leagues[l]["teams"].has(team):
			_league[side] = l
			_choice.set_team(side, team)
			break
	if _choice.team[side] == 0:
		_choice.set_team(side, _choice.leagues[0]["teams"][0])
	_menu.play(SIDES[side], "state_select")
	_take_step(side, Step.LEAGUE)

func _take_step(side: int, step: Step) -> void:
	if step == Step.READY:
		_menu.play(SIDES[side], "state_select_to_ready")
	elif _step[side] == Step.READY:
		_menu.play(SIDES[side], "state_ready_to_select")
	_step[side] = step
	match step:
		Step.LEAGUE: _at[side] = _league[side]
		Step.TEAM: _at[side] = maxi(0, _entries(side).find(_choice.team[side]))
	_fill(side)

func _entries(side: int) -> Array:
	return _choice.leagues if _step[side] == Step.LEAGUE else _choice.leagues[_league[side]]["teams"]

func _fill(side: int) -> void:
	var list := SIDES[side]
	var entries := _entries(side)
	var of_league: bool = _step[side] == Step.LEAGUE
	_menu.clear_fields(list)
	if not of_league:
		_menu.set_text(list, "leagueName", _choice.leagues[_league[side]]["name"], CENTRE, 1.0, PES, "", _colours[WHITE])
	_menu.set_text(list, "ok_text", _lists.text(TEXT_OK), CENTRE, 1.0, MATCH_BOLD, "", _colours[WHITE])
	_menu.show_film(list + "/power", not of_league)
	if not of_league:
		_show_strength(side, entries[_at[side]])
	for slot in SLOTS.size():
		var clip := SLOTS[slot]
		var i := _at[side] + slot - ABOVE
		var empty := i < 0 or i >= entries.size()
		_menu.play(list, "choice_empty" if empty else "choice_default", clip)
		_menu.play(list, "emblem_off" if empty else "emblem_on", clip)
		var flag: int = 0 if empty or not of_league else entries[i]["flag"]
		_menu.play(list, "emblemCountry_on" if flag else "emblemCountry_off", clip)
		if empty:
			continue
		var open := slot == ABOVE
		var name: String = entries[i]["name"] if of_league else _choice.teams[entries[i]]["name"]
		_menu.play(list, "_color_%d" % posmod(i, 2), clip)
		_menu.set_text(list, "teamName", name, LEFT, 1.0, MATCH_BOLD if open else PES, clip, _colours[DARK if open and side != _side else WHITE])  # white: as the film colours it
		if of_league:
			_menu.set_picture(list, "emblemCompe", EMBLEM % entries[i]["competition"], clip)
			if flag:
				_menu.set_picture(list, "emblemCountry", FLAG % flag, clip)
		else:
			_menu.set_picture(list, "emblem", CREST % entries[i], clip)

func _show_strength(side: int, team: int) -> void:
	var film := SIDES[side] + "/power"
	var strength: Array = _choice.teams[team]["strength"]
	for line in LINES.size():
		var part: float = strength[line] / 100.0
		var bar := "gaugeTL_%d" % line
		_menu.set_text(film, LINES[line] + "_value", str(strength[line]), RIGHT, 1.0, PES)
		_menu.move_clip(film, "gaugeTL_1", Vector2.ZERO, bar, part)
		_menu.move_clip(film, "gaugeTL_2", Vector2((part - 1.0) * GAUGE_WIDTH, 0), bar)
	_menu.hold_clip(film, "star", "info", strength[LINES.size()] / 10.0)

func _turn_list(by: int) -> void:
	var to := clampi(_at[_side] + by, 0, _entries(_side).size() - 1)
	if _step[_side] == Step.READY or to == _at[_side]:
		return
	sounded.emit(SOUND_MOVE)
	_menu.play(SIDES[_side], "scroll_up" if to > _at[_side] else "scroll_down")
	_turning[_side] = TURN_FRAMES
	_at[_side] = to
	_fill(_side)

func _pick_random() -> void:
	if _page == Page.TEAMS:
		_turn_list(randi() % _entries(_side).size() - _at[_side])

func _go_on_to_side(side: int) -> void:
	_side = side
	for each in 2:
		_fill(each)

func _confirm_team() -> void:
	match _step[_side]:
		Step.LEAGUE:
			_league[_side] = _at[_side]
			_take_step(_side, Step.TEAM)
		Step.TEAM:
			_choice.set_team(_side, _entries(_side)[_at[_side]])
			_take_step(_side, Step.READY)
			if _side == 0:
				_go_on_to_side(1)
			else:
				_row[Page.MATCH] = KICK_OFF
				_turn_to(Page.MATCH, false)

func _return_from_teams() -> bool:
	if _step[_side] != Step.LEAGUE:
		_take_step(_side, Step.TEAM if _step[_side] == Step.READY else Step.LEAGUE)
	elif _side == 1:
		_side = 0
		_take_step(0, Step.TEAM)
		_fill(1)
	elif _over_a_match:
		close()
		left.emit()
	else:
		return false
	return true

# --- the match menu

func _add_match_page() -> void:
	_menu.add_film("match", FOLDER % "general/matchMenu", "matchMenu")
	for label: String in ["emblemCompe_on", "coach_on", "ready_off", "setNumChoices_%d" % BUTTONS.size(), "scroll_stop", "playerModel_show"]:
		_menu.play("match", label)

func _fill_match_page() -> void:
	_menu.set_picture("match", "emblemCompe", EMBLEM % _choice.leagues[_league[0]]["competition"])
	for side in 2:
		var info := "d_teamInfo_%d" % side
		_menu.set_picture("match", "emblem", CREST % _choice.team[side], info)
		_menu.set_text("match", "teamName", _choice.teams[_choice.team[side]]["name"], CENTRE, 1.0, MATCH_BOLD, info, _colours[WHITE])
		var men: Array = _choice.men(side)
		for i in men.size():
			var words: String = men[i]["name"]
			if i == 0:
				words += " (%s)" % _lists.text(TEXT_KEEPER)
			if i == _choice.captain(side):
				words += " (C)"
			_menu.set_text("match", "playerName_" + SIDES[side], words, CENTRE, 1.0, PES, "c_lineup_%d" % i, _colours[WHITE])
	for i in BUTTONS.size():
		var button := "c_button_%d" % (FIRST_BUTTON + i)
		var on: bool = i == _row[Page.MATCH]
		_menu.play("match", "cursorOver" if on else "cursorOut", button)
		_menu.set_text("match", "itemName", _lists.text(BUTTONS[i]), CENTRE, 1.0, PES, button, _colours[CHOSEN if on else DARK])

func _confirm_button() -> void:
	var at: int = _row[Page.MATCH]
	if at != KICK_OFF:
		sounded.emit(SOUND_CONFIRM)
		_turn_to(BUTTON_PAGES[at], false)
		return
	sounded.emit(SOUND_KICK_OFF)
	close()
	chosen.emit(_choice.order())

# --- strips

func _add_strips_page() -> void:
	_menu.add_film("strips", FOLDER % "general/matchMenuUniform", "matchMenuUniform")
	_add_headline("strips", _lists.text(TEXT_STRIPS))
	_add_plate("strips", "plate", "cmnPlateListHeader", "listHeader")
	_add_plate("strips", "plate", "cmnPlateHelpBox", "preview")
	_add_rows("strips", STRIP_ICONS, false)
	for side in 2:
		_menu.set_text("strips", "text_" + SIDES[side], _lists.text(TEXT_SIDES[side]), CENTRE, 1.0, PES, "", _colours[WHITE])

func _strip_rows() -> Array[Dictionary]:
	return [{"label": _lists.text(TEXT_SIDES[0]), "options": []}, {"label": _lists.text(TEXT_SIDES[1]), "options": []}]

func _fill_strips() -> void:
	_fill_rows("strips", _strip_rows(), _row[Page.STRIPS])
	for side in 2:
		var kits: Array = _choice.kits(side)
		_set_count("strips", "d_count_" + SIDES[side], _choice.kit[side], kits.size())
		_menu.set_colour("strips", "choice_%d/colorPlate" % side, kits[_choice.kit[side]]["colours"][0])

# --- the stadium

func _add_stadium_page() -> void:
	_menu.add_film("stadium", FOLDER % "general/matchMenuStadium", "matchMenuStadium")
	_add_headline("stadium", _lists.text(TEXT_STADIUM))
	_add_plate("stadium", "plate", "cmnPlateHelpBox", "preview")
	_add_rows("stadium", STADIUM_ICONS)

func _fill_stadium() -> void:
	_fill_rows("stadium", _choice.surroundings, _row[Page.STADIUM])
	var row: Dictionary = _choice.surroundings[Choice.STADIUM]
	_set_count("stadium", "d_count", row["at"], row["options"].size())
	var stadium: int = _choice.stadium()
	_menu.set_texture("stadium", "loaderTex", null)
	_menu.set_picture("stadium", "loaderTex", STADIUM_HOME if row["options"][row["at"]].has("home") else STADIUM_RANDOM if stadium == Choice.NO_STADIUM else STADIUM_PICTURE % stadium)
	var at: int = _choice.weather_picture()
	for i in WEATHERS.size():
		var state := "_over" if i == at else "" if _choice.may_be(i) else "_inactive"
		_menu.set_sheet("stadium", "loaderTex_weather", FOLDER % (WEATHER_PICTURE % (WEATHERS[i] + state)), "d_weather_%d" % i)

# --- match settings

func _add_settings_page() -> void:
	_menu.add_film("settings", FOLDER % "general/matchMenuSettingList", "matchMenuSettingList")
	_add_headline("settings", _lists.text(TEXT_SETTINGS))
	_menu.add_film_in("settings", "helpBox", "", "settings/help", FOLDER % PARTS, "cmnHelpBox", true)
	_menu.move_clip("settings/help", "text", HELP_TEXT_MOVED)
	_add_plate("settings", "plate", "cmnPlateHelpBox", "helpBoxBall")
	_add_rows("settings", SETTING_ICONS)

func _fill_settings() -> void:
	var at: int = _row[Page.SETTINGS]
	_fill_rows("settings", _choice.settings, at)
	_menu.play("settings", "help_ball" if at == Choice.BALL else "help_text")
	_menu.set_text("settings/help", "text", _broken(_choice.settings[at]["help"]), LEFT, 1.0, PES, "", _colours[WHITE])
	var balls: Dictionary = _choice.settings[Choice.BALL]
	var ball: Dictionary = balls["options"][balls["at"]]
	_set_count("settings", "d_count", balls["at"], balls["options"].size())
	_menu.set_texture("settings", "loaderTex", null)
	_menu.set_picture("settings", "loaderTex", BALL_PICTURE % ball["set"]["ball"] if ball.has("set") else BALL_RANDOM)

# Lines no longer than the help box; always more than one, which PesMenu then draws from the box's top.
func _broken(text: String) -> String:
	var lines := PackedStringArray()
	for paragraph in text.split("\n"):
		var line := ""
		for word in paragraph.split(" "):
			var longer := word if line.is_empty() else line + " " + word
			if _menu.text_width(longer, PES, 1.0) > HELP_WIDTH:
				lines.append(line)
				longer = word
			line = longer
		lines.append(line)
	return "\n".join(lines) + "\n"

# --- the men in the strips

func _show_models() -> void:
	if _page not in [Page.MATCH, Page.STRIPS]:
		return
	for side in 2:
		var on_strips := _page == Page.STRIPS
		var picture := _models.picture(side, _choice.team[side], _choice.kits(side)[_choice.kit[side]]["number"], _choice.men(side), on_strips)
		if on_strips:
			_menu.set_texture("strips", "loaderTex_" + SIDES[side], picture)
		else:
			_menu.set_texture("match", "loaderTex_model", picture, "d_playerModel_%d" % side)

# --- keys and mouse

func _input(event: InputEvent) -> void:
	if not visible:
		return
	if event is InputEventKey and event.pressed:
		if _press(event.physical_keycode if event.physical_keycode else event.keycode, event.echo):
			get_viewport().set_input_as_handled()
	elif event is InputEventMouseMotion:
		_point(_stage().affine_inverse() * event.position)
	elif event is InputEventMouseButton and event.pressed:
		_click(event.button_index, _stage().affine_inverse() * event.position)
		get_viewport().set_input_as_handled()

func _press(key: Key, held: bool) -> bool:
	match key:
		KEY_UP: _move(0, -1)
		KEY_DOWN: _move(0, 1)
		KEY_LEFT: _move(-1, 0)
		KEY_RIGHT: _move(1, 0)
		KEY_PAGEUP: _move(0, -PAGE)
		KEY_PAGEDOWN: _move(0, PAGE)
		KEY_ENTER, KEY_KP_ENTER:
			if not held:
				_confirm()
		KEY_ESCAPE, KEY_BACKSPACE:
			if not held:
				_return()
		KEY_R:
			_pick_random()
		_:
			return false
	return true

func _move(across: int, down: int) -> void:
	match _page:
		Page.TEAMS:
			if down:
				_turn_list(down)
		Page.MATCH:
			if across:
				_go_to_row(posmod(_row[_page] + across, BUTTONS.size()))
		_:
			if across:
				_change_choice(across)
			elif absi(down) == 1:
				_go_to_row(posmod(_row[_page] + down, _row_count()))

func _row_count() -> int:
	return {Page.MATCH: BUTTONS, Page.STRIPS: SIDES, Page.STADIUM: _choice.surroundings, Page.SETTINGS: _choice.settings}[_page].size()

func _go_to_row(row: int) -> void:
	if row == _row[_page]:
		return
	_row[_page] = row
	sounded.emit(SOUND_MOVE)
	_refill()

func _refill() -> void:
	match _page:
		Page.MATCH: _fill_match_page()
		Page.STRIPS: _fill_strips()
		Page.STADIUM: _fill_stadium()
		Page.SETTINGS: _fill_settings()

func _change_choice(by: int) -> void:
	var row: int = _row[_page]
	match _page:
		Page.STRIPS: _choice.kit[row] = posmod(_choice.kit[row] + by, _choice.kits(row).size())
		Page.STADIUM: _choice.step(_choice.surroundings[row], by)
		Page.SETTINGS: _choice.step(_choice.settings[row], by)
	sounded.emit(SOUND_MOVE)
	_refill()

func _confirm() -> void:
	match _page:
		Page.TEAMS:
			sounded.emit(SOUND_CONFIRM)
			_confirm_team()
		Page.MATCH: _confirm_button()

func _return() -> void:
	match _page:
		Page.TEAMS:
			if not _return_from_teams():
				return
		Page.MATCH:
			_take_step(1, Step.TEAM)
			_turn_to(Page.TEAMS, true)
		_: _turn_to(Page.MATCH, true)
	sounded.emit(SOUND_RETURN)

func _point(at: Vector2) -> void:
	if _page != Page.TEAMS:
		var row := _row_under(at)
		if row >= 0:
			_go_to_row(row)

func _row_under(at: Vector2) -> int:
	for i in _row_count():
		var clip := "c_button_%d" % (FIRST_BUTTON + i) if _page == Page.MATCH else "choice_%d" % i
		if _menu.box_of(FILMS[_page], "rect", clip).has_point(at):
			return i
	return -1

func _click(button: MouseButton, at: Vector2) -> void:
	match button:
		MOUSE_BUTTON_RIGHT: _return()
		MOUSE_BUTTON_WHEEL_UP: _turn_wheel(-1)
		MOUSE_BUTTON_WHEEL_DOWN: _turn_wheel(1)
		MOUSE_BUTTON_LEFT:
			if _menu.box_of("footer", "text", "button_0").has_point(at):
				for entry in _footer:
					if at.x >= entry[0] and at.x < entry[1]:
						entry[2].call()
						return
			elif _page == Page.TEAMS:
				_click_list(at)
			elif _row_under(at) >= 0:
				_go_to_row(_row_under(at))
				if _page == Page.MATCH:
					_confirm()
				elif at.x >= STAGE.x / 2.0:  # the choices' half: before their middle the one before
					var values := _menu.box_of(FILMS[_page], "arrow_0", "choice_%d" % _row[_page]).merge(_menu.box_of(FILMS[_page], "arrow_1", "choice_%d" % _row[_page])) \
							if _page == Page.STRIPS else _menu.box_of(FILMS[_page], "selector", "choice_%d" % _row[_page])
					_change_choice(-1 if at.x < values.get_center().x else 1)

func _turn_wheel(by: int) -> void:
	if _page == Page.TEAMS:
		_turn_list(by)
	elif _page != Page.MATCH:
		_change_choice(by)

func _click_list(at: Vector2) -> void:
	for slot in SLOTS.size():
		if _menu.box_of(SIDES[_side], "rect", SLOTS[slot]).has_point(at) and _at[_side] + slot - ABOVE in range(_entries(_side).size()):
			if slot == ABOVE:
				_confirm()
			else:
				_turn_list(slot - ABOVE)
			return
	if _side == 1 and _menu.box_of(SIDES[0], "rect", "listItem_large").has_point(at):  # home chosen, and thought better of
		while _side == 1:
			_return()
