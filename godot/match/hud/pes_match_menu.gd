extends "res://match/hud/pes_menu_page.gd"
## PES's menus before a match, from its own films (PesMenu), pictures, texts and sounds: the two teams, then the match menu with strips, stadium and
## match settings. docs/re/pes-re-prematch-menu.md. What there is to choose, and the order that comes of it: pes_match_choice.gd.
## Keys beside the common ones: Page Up and Down in a list; R: a random entry. The wheel turns lists and choices.

signal chosen(order: String)  # for PesMatch.order
signal left  # without a choice
signal plan_asked  # the game plan of the two teams chosen
signal system_asked(page: int)  # the system settings, which are not a match's; 0: their first page
signal sides_left  # from Select Sides over a match that stands still

const Choice := preload("res://match/hud/pes_match_choice.gd")
const Models := preload("res://match/hud/pes_menu_models.gd")
const Sides := preload("res://match/hud/pes_sides.gd")
const SystemSettings := preload("res://match/hud/pes_system_settings.gd")
const EMBLEM := "common/render/symbol/emblemLc/emb_%04d_ll.png"
const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const FLAG := "common/render/symbol/flag/flag_%03d_ll.png"
const BALL_PICTURE := "common/render/thumbnail/ball/ball_%03d.dds"
const BALL_RANDOM := "common/render/thumbnail/ball/ball_randam.dds"
const STADIUM_PICTURE := "common/render/thumbnail/stadium/st%03d.dds"
const STADIUM_HOME := "common/render/thumbnail/stadium/st_home.dds"
const STADIUM_RANDOM := "common/render/thumbnail/stadium/st_random.dds"
const TEXT_SIDES: Array[int] = [0x2BC01CC, 0x2BC01CD]
const TEXT_STRIPS := 0x12C0213
const TEXT_STADIUM := 0x12C0214
const TEXT_PLAN := 0x12C0216
const TEXT_KICK_OFF := 0x12C0215
const TEXT_SETTINGS := 0x12C0217
const TEXT_CAMERA := 0xC0091
const TEXT_SYSTEM := 0x3A200E8
const TEXT_KEEPER := 0x650001
const TEXT_LINES: Array[int] = [0x65001F, 0x650011, 0x650003]  # FW, MF, DF
const TEXT_OK := 0x6C0019
const TEXT_RANDOM := 0x6C003A
const PAD_RANDOM := "\uE002"

const SOUND_KICK_OFF := "SE_DECIDE_KICKOFF"

const SIDES: Array[String] = ["home", "away"]
# The list's film (cmnTeamSelect): the open entry, four above it and four below, of which the outer ones only show while it turns.
const ABOVE := 4
const SLOTS: Array[String] = ["listItem_0", "listItem_1", "listItem_2", "listItem_3", "listItem_large", "listItem_5", "listItem_6", "listItem_7", "listItem_8"]
const TURN_FRAMES := 4  # scroll_up and scroll_down come to rest in so many; the next one belongs to the other label
const PAGE := 7
const LINES: Array[String] = ["FW", "MF", "DF"]
const GAUGE_WIDTH := 320.0  # of the strengths' bars, from gauge_min to gauge_max

enum Page { SIDES, TEAMS, MATCH, STRIPS, STADIUM, SETTINGS }
enum Step { LEAGUE, TEAM, READY }
const FILMS := {Page.SIDES: "sides", Page.TEAMS: "teams", Page.MATCH: "match", Page.STRIPS: "strips", Page.STADIUM: "stadium", Page.SETTINGS: "settings"}

# Select Sides: a box for each controller, with a place for it at home, in the middle and away (sideSelect.bin).
const SIDES_FILM := "general/sideSelect"
const BOX := "sides/box_%d"
const PLACES := 3
const OWN_NAME := "P%d"  # INF: PES writes its users' names there

# The match menu's buttons, left to right, as in PES's table (0x1434AB280, 0x48 bytes each); text only, its film has no place for icons.
const BUTTONS: Array[int] = [TEXT_STRIPS, TEXT_STADIUM, TEXT_KICK_OFF, TEXT_PLAN, TEXT_SETTINGS, TEXT_CAMERA, TEXT_SYSTEM]
const BUTTON_PAGES: Array[int] = [Page.STRIPS, Page.STADIUM, -1, -1, Page.SETTINGS, -1, -1]
const KICK_OFF := 2
const PLAN := 3
const CAMERA := 5
const SYSTEM := 6
# The film has nine buttons (c_button_0 to 8), of which five stand whole on the screen: c_button_2 to 6 (0x140EA6220).
const BUTTON_CLIPS := 9
const FIRST_BUTTON := 2
const BUTTONS_SEEN := 5

const STRIP_ICONS: Array[String] = ["icon_home", "icon_away"]
const STADIUM_ICONS: Array[String] = ["icon_stadium", "icon_time", "icon_weather", "icon_grassLength", "icon_pitchCondition"]
const SETTING_ICONS: Array[String] = ["icon_matchLevel", "icon_matchTime", "icon_ExtraTime", "icon_PK", "icon_numSubs", "icon_conditionHome", "icon_conditionAway",
		"icon_injury", "icon_ball", "icon_numSubs", "icon_matchLevel", "icon_conditionHome", "icon_matchTime", "icon_conditionHome", "icon_conditionAway", "icon_conditionHome"]  # by row
# PES's film has nine rows: more stand below them, out of the same film hung into it again. So many fit the screen; a longer list slides.
const FILM_ROWS := 9
const MORE_SETTINGS := "settings/more"
const SETTINGS_SEEN := 14
const ROW_HEIGHT := 45.0
const OFF_STAGE := Vector2(0, 4000)
const WEATHER_PICTURE := "general/matchMenuStadium_tex/matchMenuStadium_%s"
const WEATHERS: Array[String] = ["random", "sun", "cloud", "rain", "snow"]  # down the picture (0x140ABA5D0)

var sides := Sides.new()  # which controller stands where; the game plan shares it
var _choice := Choice.new()
var _models := Models.new()
var _page := Page.TEAMS
var _turning: Array[int] = [0, 0]  # frames until a list stands still again
var _step: Array[int] = [Step.LEAGUE, Step.LEAGUE]
var _league: Array[int] = [0, 0]  # which of the choice's leagues
var _at: Array[int] = [0, 0]      # which entry of the list is open
var _side := 0                    # whose list the keys turn
var _row := {Page.MATCH: KICK_OFF, Page.STRIPS: 0, Page.STADIUM: 0, Page.SETTINGS: 0}  # the row or button the keys are on
var _first_seen := 0    # the button at the left of the five
var _first_setting := 0  # the row at the top of the match settings
var _sliding := 0       # frames until the buttons stand still again
var _in_teams := true
var _over_a_match := false        # it can be left without a choice
var sides_alone := false          # Select Sides out of the pause: that page only, over the pitch
var _beside := ColorRect.new()    # black beside the stage, in a window of another shape

## program: what `pes_match STATE IMAGE --menu` prints.
var _file: PesSystemFile
var _library: PesLibrary

func setup(library: PesLibrary, program: String, file: PesSystemFile, kept: Dictionary, packs: Array = []) -> Error:
	_file = file
	_library = library
	var err := _open_films(library)
	if err != OK:
		return err
	_choice.setup(_lists, program, kept, packs)
	if _choice.leagues.is_empty():
		return ERR_DOES_NOT_EXIST
	err = _menu.add_film("background", FOLDER % "system/systemBgAnime", "systemBgAnime")
	if err != OK:
		return err
	_menu.play("background", "bg_wait")
	_menu.play("background", "systemBg_0")
	_menu.add_film("match background", FOLDER % "system/systemBgTexture", "systemBgTexture")
	_menu.set_sheet("match background", "bg", FOLDER % MATCH_BACKGROUND)
	_menu.show_film("match background", false)
	_add_sides_page()
	_add_teams_page()
	_add_match_page()
	_add_strips_page()
	_add_stadium_page()
	_add_settings_page()
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	_beside.color = Color.BLACK
	_beside.set_anchors_preset(Control.PRESET_FULL_RECT)
	_beside.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_beside)
	move_child(_beside, 0)
	add_child(_models)
	_models.setup(library, _lists)
	return OK

## Opens on these two teams (0: the first there is). over_a_match: Return on the first page closes it.
func open(home: int, away: int, over_a_match := false) -> void:
	_over_a_match = over_a_match
	_show_background(true)
	_side = 0
	for side in 2:
		_stand_on(side, home if side == 0 else away)
	for page: int in FILMS:
		_menu.show_film(FILMS[page], page == Page.SIDES)
	_page = Page.SIDES
	_enter_page()
	_menu.play("footer", "frameInProceed")
	visible = true

## PES's Select Sides out of the pause: this page alone, over the pitch.
func open_sides() -> void:
	sides_alone = true
	_show_background(false)
	for page: int in FILMS:
		_menu.show_film(FILMS[page], page == Page.SIDES)
	_menu.show_film("match background", false)
	_in_teams = true
	_page = Page.SIDES
	_enter_page()
	_menu.play("footer", "frameInProceed")
	visible = true

func _leave_sides() -> void:
	close()
	sides_alone = false
	sides_left.emit()

func _show_background(on: bool) -> void:
	_beside.visible = on
	_menu.show_film("background", on)

func team_name(number: int) -> String:
	return _choice.teams.get(number, {}).get("name", "")

func close() -> void:
	visible = false
	_models.clear()

func _tick() -> void:
	if _sliding > 0:
		_sliding -= 1
		if _sliding == 0:
			_menu.play("match", "scroll_stop")
	for side in 2:
		if _turning[side] > 0:
			_turning[side] -= 1
			if _turning[side] == 0:
				_menu.play(SIDES[side], "scroll_stop")
	_show_models()

func _turn_to(page: Page, back: bool) -> void:
	_menu.turn_film(FILMS[_page], "returnOut" if back else "frameOut")
	_menu.turn_film(FILMS[page], "returnIn" if back else "frameIn")
	_page = page
	if page == Page.SETTINGS:
		_models.expect_official()
	_enter_page()

func _enter_page() -> void:
	var before_match := _page in [Page.SIDES, Page.TEAMS]
	if before_match != _in_teams:
		_in_teams = before_match
		_menu.show_film("match background", not before_match)
		_menu.play("match background", "bg_fadeIn")
	_refill()
	var entries := [[PAD_CONFIRM, TEXT_CONFIRM, _confirm]] if _page in [Page.SIDES, Page.TEAMS, Page.MATCH] else []
	entries.append([PAD_RETURN, TEXT_RETURN, _return])
	if _page == Page.TEAMS:
		entries.append([PAD_RANDOM, TEXT_RANDOM, _pick_random])
	_fill_footer(entries)

# --- which controller stands where

func _add_sides_page() -> void:
	_menu.add_film("sides", FOLDER % SIDES_FILM, "sideSelect")
	for side in 2:
		_menu.set_text("sides", "text_" + SIDES[side], _lists.text(TEXT_SIDES[side]), CENTRE, 1.0, MATCH_BOLD, "headline", _colours[WHITE])
	# INF: which plates; the film has one large rectangle and seven lines, and the names on it are dark.
	_add_plate("sides", "plate_0", "cmnPlateBasePopup")
	for line in range(1, Sides.BOXES):
		_add_plate("sides", "plate_%d" % line, "cmnPlateUnderLine")
	for box in Sides.BOXES:
		_menu.add_film_in("sides", "sideSelectWindow_%d" % box, "", BOX % box, FOLDER % SIDES_FILM, "sideSelectWindow", false)
		_add_arrows(BOX % box, "arrows")
	Input.joy_connection_changed.connect(func(_pad: int, _on: bool) -> void:
		if _page == Page.SIDES:
			_fill_sides())

func _fill_sides() -> void:
	for box in Sides.BOXES:
		var film := BOX % box
		var on := box < sides.boxes()
		_menu.play(film, "pad_connected" if on else "pad_unconnectedSub")
		var at := sides.place(box)
		for place in PLACES:
			var clip := "c_pad_%d" % place
			_menu.move_clip(film, clip, Vector2.ZERO if on and place == at else OFF_STAGE)
			_menu.play(film, "padColor_%d" % box, clip)
			_menu.play(film, "cursorOver", clip)
			_menu.set_text(film, "personalDataName", OWN_NAME % (box + 1), CENTRE, 1.0, PES, clip, _colours[DARK])
			# PES draws the empty places of every box, connected or not; of the first one not the middle (0x140C67F32).
			_menu.play(film, "padShape_off" if box == 0 and place == Sides.MIDDLE else "padShape_on", "d_padShape_%d" % place)
		for arrow in 2:
			_menu.show_film("%s/arrows/arrow_%d" % [film, arrow], on and sides.may_go(box, at + (1 if arrow else -1)))
		_menu.play(film, "manager_home" if at == Sides.HOME else "manager_away")
		_menu.play(film, "manager_on" if on and at != Sides.MIDDLE else "manager_off")

func _move_pad(box: int, by: int) -> void:
	if sides.move(box, by):
		sounded.emit(SOUND_MOVE)
		_fill_sides()

func _keys_of_pad() -> Dictionary:
	return KEYS_OF_PAD.merged({JOY_BUTTON_Y: KEY_R})

func _press_by_pad(pad: int, key: Key) -> void:
	if _page == Page.SIDES and key in [KEY_LEFT, KEY_RIGHT]:
		_move_pad(sides.box_of(pad), -1 if key == KEY_LEFT else 1)
	else:
		super(pad, key)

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
				_first_seen = 0
				_turn_to(Page.MATCH, false)

func _return_from_teams() -> void:
	if _step[_side] != Step.LEAGUE:
		_take_step(_side, Step.TEAM if _step[_side] == Step.READY else Step.LEAGUE)
	elif _side == 1:
		_side = 0
		_take_step(0, Step.TEAM)
		_fill(1)
	else:
		_turn_to(Page.SIDES, true)

# --- the match menu

func _add_match_page() -> void:
	_menu.add_film("match", FOLDER % "general/matchMenu", "matchMenu")
	# PES has a label for up to five buttons; more of them slide (0x140EA5970).
	for label: String in ["emblemCompe_on", "coach_off", "ready_off", "setNumChoices_more", "scroll_stop", "playerModel_show"]:
		_menu.play("match", label)

func _fill_match_page() -> void:
	_menu.set_picture("match", "emblemCompe", competition_emblem())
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
	for clip in BUTTON_CLIPS:
		var button := "c_button_%d" % clip
		var i := _first_seen + clip - FIRST_BUTTON
		var there := i >= 0 and i < BUTTONS.size()  # PES shows nothing before the first and behind the last (0x140EA5D50)
		_menu.move_clip("match", button, Vector2.ZERO if there else OFF_STAGE)
		if not there:
			continue
		var on: bool = i == _row[Page.MATCH]
		_menu.play("match", "cursorOver" if on else "cursorOut", button)
		_menu.set_text("match", "itemName", _lists.text(BUTTONS[i]), CENTRE, 1.0, PES, button, _colours[CHOSEN if on else DARK])

# PES's five slide along the row by one as the keys leave them (0x140EA5BAA, 0x140EA5C8A); they do not go round.
func _bring_into_sight(button: int) -> void:
	var first := clampi(_first_seen, button - BUTTONS_SEEN + 1, button)
	if first == _first_seen:
		return
	_menu.play("match", "scroll_left" if first > _first_seen else "scroll_right")
	_sliding = TURN_FRAMES
	_first_seen = first

# Its background stays behind the page it makes room for.
func step_aside() -> void:
	_aside = true
	_show_match_page(false)

func come_back() -> void:
	if _aside:
		_aside = false
		_show_match_page(true)

func _show_match_page(on: bool) -> void:
	for film: String in [FILMS[Page.MATCH], "footer"]:
		_menu.show_film(film, on)

## The two teams, and the first colour of the strip each wears.
func teams() -> Array[int]:
	return _choice.team

func plan_options() -> PackedStringArray:
	return _choice.plan_options()

func competition_emblem() -> String:
	return EMBLEM % _choice.leagues[_league[0]]["competition"]

func kit_colours() -> Array[Color]:
	return [_choice.kits(0)[_choice.kit[0]]["colours"][0], _choice.kits(1)[_choice.kit[1]]["colours"][0]]

func _confirm_button() -> void:
	var at: int = _row[Page.MATCH]
	if at in [PLAN, CAMERA, SYSTEM]:
		sounded.emit(SOUND_CONFIRM)
		step_aside()
		if at == PLAN:
			plan_asked.emit()
		else:
			system_asked.emit(SystemSettings.CAMERA_PAGE if at == CAMERA else 0)
		return
	if at != KICK_OFF:
		sounded.emit(SOUND_CONFIRM)
		_turn_to(BUTTON_PAGES[at], false)
		return
	sounded.emit(SOUND_KICK_OFF)
	close()
	_keep_choices()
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
	var pack: Dictionary = row["options"][row["at"]].get("pack", {})
	if not pack.is_empty():
		var picture := _library.stadium_pack_picture(pack)
		if picture:
			_menu.set_texture("stadium", "loaderTex", picture)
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
	_add_rows("settings", SETTING_ICONS.slice(0, FILM_ROWS))
	_menu.add_film_in("settings", "headline", "", MORE_SETTINGS, FOLDER % "general/matchMenuSettingList", "matchMenuSettingList", false)  # a clip there is once
	var down := Vector2(0, ROW_HEIGHT * FILM_ROWS) - _menu.box_of("settings", "headline").position
	for i in FILM_ROWS:
		_menu.move_clip(MORE_SETTINGS, "choice_%d" % i, down if i < SETTINGS_SEEN - FILM_ROWS else OFF_STAGE)
	_menu.move_clip(MORE_SETTINGS, "helpBoxBall", OFF_STAGE)
	_add_rows(MORE_SETTINGS, SETTING_ICONS.slice(FILM_ROWS, SETTINGS_SEEN), true, FILM_ROWS)

func _keep_choices() -> void:
	var values := _choice.changed()
	for key: String in values:
		if _file.put(key, values[key]) != OK:
			push_warning("system.conf is not written: %s %s" % [key, values[key]])

func _fill_settings() -> void:
	var at: int = _row[Page.SETTINGS]
	_first_setting = clampi(_first_setting, at - SETTINGS_SEEN + 1, at)
	for i in SETTINGS_SEEN:
		_menu.play("settings" if i < FILM_ROWS else MORE_SETTINGS, SETTING_ICONS[_first_setting + i], "choice_%d" % (i % FILM_ROWS))
	var seen := _choice.settings.slice(_first_setting, _first_setting + SETTINGS_SEEN)
	_fill_rows("settings", seen.slice(0, FILM_ROWS), at - _first_setting)
	_fill_rows(MORE_SETTINGS, seen.slice(FILM_ROWS), at - _first_setting - FILM_ROWS)
	var posted := at >= Choice.REFEREE and at <= Choice.ASSISTANT_2  # an official's row
	var official := _choice.official(_choice.settings[at]) if posted else Choice.Officials.RANDOM
	_menu.play("settings", "help_ball" if at == Choice.BALL or official != Choice.Officials.RANDOM else "help_text")
	_menu.set_text("settings/help", "text", broken(_choice.settings[at]["help"]), LEFT, 1.0, PES, "", _colours[WHITE])
	var balls: Dictionary = _choice.settings[Choice.BALL]
	var ball: Dictionary = balls["options"][balls["at"]]
	var counted: Dictionary = _choice.settings[at] if posted else balls
	_set_count("settings", "d_count", counted["at"], counted["options"].size())
	_menu.set_texture("settings", "loaderTex", _models.official(official) if official != Choice.Officials.RANDOM else null)
	if official != Choice.Officials.RANDOM:
		return
	_menu.set_picture("settings", "loaderTex", BALL_PICTURE % ball["set"]["ball"] if ball.has("set") else BALL_RANDOM)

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

func _move(across: int, down: int) -> void:
	match _page:
		Page.SIDES:
			if across:
				_move_pad(0, across)
		Page.TEAMS:
			if down:
				_turn_list(down)
		Page.MATCH:
			if across:
				_go_to_row(clampi(_row[_page] + across, 0, BUTTONS.size() - 1))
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
	if _page == Page.MATCH:
		_bring_into_sight(row)
	sounded.emit(SOUND_MOVE)
	_refill()

func _refill() -> void:
	match _page:
		Page.SIDES: _fill_sides()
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
	sounded.emit(SOUND_VALUE)
	_refill()

func _confirm() -> void:
	match _page:
		Page.SIDES:
			sounded.emit(SOUND_CONFIRM)
			if sides_alone:
				_leave_sides()
			else:
				_turn_to(Page.TEAMS, false)
		Page.TEAMS:
			sounded.emit(SOUND_CONFIRM)
			_confirm_team()
		Page.MATCH: _confirm_button()

func _return() -> void:
	match _page:
		Page.SIDES:
			if sides_alone:
				_leave_sides()
			elif not _over_a_match:
				return
			else:
				close()
				left.emit()
		Page.TEAMS: _return_from_teams()
		Page.MATCH:
			_take_step(1, Step.TEAM)
			_turn_to(Page.TEAMS, true)
		_: _turn_to(Page.MATCH, true)
	sounded.emit(SOUND_RETURN)

func _point(at: Vector2) -> void:
	if _page not in [Page.SIDES, Page.TEAMS]:
		var row := _row_under(at)
		# a cut-off button is taken by a click only: under a resting pointer the row would slide on and on
		if row >= 0 and (_page != Page.MATCH or row - _first_seen in range(BUTTONS_SEEN)):
			_go_to_row(row)

func _row_under(at: Vector2) -> int:
	for i in _row_count():
		if _page == Page.MATCH and _menu.box_of(FILMS[_page], "rect", "c_button_%d" % (FIRST_BUTTON + i - _first_seen)).has_point(at) \
				or _page != Page.MATCH and _box_in_row(i, "rect").has_point(at):
			return i
	return -1

func _box_in_row(row: int, clip: String) -> Rect2:
	if _page == Page.SETTINGS:
		row -= _first_setting
		if row not in range(SETTINGS_SEEN):
			return Rect2()
		if row >= FILM_ROWS:
			return _menu.box_of(MORE_SETTINGS, clip, "choice_%d" % (row - FILM_ROWS))
	return _menu.box_of(FILMS[_page], clip, "choice_%d" % row)

func _press_other(key: Key) -> bool:
	match key:
		KEY_PAGEUP: _move(0, -PAGE)
		KEY_PAGEDOWN: _move(0, PAGE)
		KEY_R: _pick_random()
		_: return false
	return true

func _click_at(at: Vector2) -> void:
	if _page == Page.SIDES:
		return
	if _page == Page.TEAMS:
		_click_list(at)
	elif _row_under(at) >= 0:
		_go_to_row(_row_under(at))
		if _page == Page.MATCH:
			_confirm()
		elif at.x >= STAGE.x / 2.0:  # the choices' half: before their middle the one before
			var row: int = _row[_page]
			var values := _box_in_row(row, "arrow_0").merge(_box_in_row(row, "arrow_1")) if _page == Page.STRIPS else _box_in_row(row, "selector")
			_change_choice(-1 if at.x < values.get_center().x else 1)

func _turn_wheel(by: int) -> void:
	if _page == Page.TEAMS:
		_turn_list(by)
	elif _page not in [Page.SIDES, Page.MATCH]:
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
