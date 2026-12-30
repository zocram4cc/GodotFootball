extends "res://match/hud/pes_menu_page.gd"
## PES's screens over a match that stands still: the pause, half-time and what comes after the match. First, after a period, its statistics over the
## picture; then its panel with its pages (the statistics, after the match the ratings, the course of the match) and what one can do.
## docs/re/pes-re-match-report.md.
## Keys beside the common ones: Page Up and Down turn the panel's pages.

signal chosen(what: What)

enum What { GO_ON, GAME_PLAN, SYSTEM, REMATCH, TEAMS, LEAVE, RECORDS, HIGHLIGHTS, NEXT_HIGHLIGHT, END_HIGHLIGHTS, SIDES, CAMERA, REPLAY, HELP }
enum Kind { PAUSE, BREAK, RESULT }
enum Part { RECORD, TIMELINE, RATINGS, WINS, ATTACK }
# PES's pages over each panel, the one it opens with first (its pictures: pause three, full time four; INF: half-time's).
const PARTS_OF := {Kind.PAUSE: [Part.RECORD, Part.WINS, Part.ATTACK], Kind.BREAK: [Part.RECORD, Part.WINS, Part.ATTACK, Part.TIMELINE],
		Kind.RESULT: [Part.RATINGS, Part.WINS, Part.ATTACK, Part.TIMELINE]}
const FILMS_OF := {Part.RECORD: "record", Part.TIMELINE: "timeline", Part.RATINGS: "ratings", Part.WINS: "wins", Part.ATTACK: "attack"}
const TEXT_ATTACK_SHARE := 0x2320027  # "%d％"
const WIN_MARK := "pauseMenu_plot"
const RATINGS_SHOWN := 11  # men of each side on the ratings' page; the film has a place for each side by turns

const Records := preload("res://match/hud/pes_match_records.gd")

const STATS := "stats"
const PANEL := "general/pauseMenu"
const ICON := "general/matchMenuIcon_tex/matchMenuIcon_%s"
const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const LICENCE_FILM := "resultTeamRecord%s"  # by PesMatchHud.LICENCES; the European Championship's two have one
const TEXTURES_OF_LICENCE := "licence/licenceTexture%s"

const SIDES: Array[String] = ["home", "away"]
const LEFT_RIGHT: Array[String] = ["left", "right"]
# The rows of PES's statistics (0x1404E1380, 0x1404EB2F0) and which of PesMatch.report()'s counts stand in each: one, or one with a part of it in brackets.
const TEXT_GOALS := 0xA0081
const TEXT_POSSESSION := 0xA0008
const ROWS := {0xA00BE: [0, 1], 0xA00BF: [2, 3], 0xA0090: [4], 0xA00BB: [5], 0xA00CC: [6, 7], 0xA0108: [8], 0xA00BA: [9], 0x3800C4: [10], 0xA007C: [11]}
const TEXT_WITH_PART := 0xB011F  # "%d (%d)"
const TEXT_PERCENT := "%d%%"
# What a period is called when it is over (0x1404E24B0), by PES's number of it.
const TEXT_PAUSE := 0xC0086
const TEXT_HALF_TIME := 0xB000C
const TEXT_FULL_TIME := 0x38012E
const TEXTS_OVER := {2: TEXT_HALF_TIME, 4: 0x1A016F, 6: 0xA010D}
const TEXT_AFTER_EXTRA_TIME := 0x38012D
const TEXTS_PARTS: Array[int] = [0x1A0247, 0xA0114, 0x1A00CF, 0x1A0241, 0x1A0240]  # by Part
# The headings between the periods in the course of the match (0x1404EBD10).
const TEXT_KICK_OFF := 0x12C0215
const TEXTS_BETWEEN: Array[int] = [0xB000C, 0x1A016F, 0xA010D]
const TEXT_MATCH_ENDS := 0x1A0174
const TEXT_MINUTE := 0xA0094
const TEXT_MINUTE_ADDED := 0xA00BD
const TEXT_OWN_GOAL := 0xA0009
const GOAL := 0
const CARD := 1

const TEXT_NEXT := {2: 0xA0115, 4: 0xA0113, 6: 0xA0113, 8: 0xB0124}  # what "go on" is called in a break: the second half, extra time, the shoot-out
const TEXT_HIGHLIGHTS := 0xB0016
const TEXT_SIDES := 0x1F9003D
const TEXT_REPLAY := 0xC001D  # INF: among the match pause's texts (0xC0086 "Pause Menu", 0xC0087 "Camera Settings")
const TEXT_HELP := 0x6C0030   # INF: the title of the page it opens
const TEXT_NEXT_HIGHLIGHT := 0x1B0000
const PAD_MENU := "\uE008"  # the pad's "≡"
const SONG_TICKS := 31 + 145  # the bar's way in (its film's frames), then 2,416 ms at 60 a second
const TEXTS := {What.GAME_PLAN: 0x100025, What.SYSTEM: 0x3A2000D, What.REMATCH: 0xC008B, What.TEAMS: 0x21001A, What.LEAVE: 0x3A20039, What.RECORDS: 0xA0040,
		What.HIGHLIGHTS: TEXT_HIGHLIGHTS, What.SIDES: TEXT_SIDES, What.CAMERA: 0xC0087, What.REPLAY: TEXT_REPLAY, What.HELP: TEXT_HELP}
const ICONS_OF := {What.GO_ON: "proceed", What.GAME_PLAN: "gamePlan", What.SYSTEM: "generalSetting", What.REMATCH: "proceed",
		What.TEAMS: "toTeamSelect", What.LEAVE: "toTopmenu", What.RECORDS: "playerRecord", What.HIGHLIGHTS: "highlight", What.SIDES: "sideSetting",
		What.CAMERA: "cameraSetting", What.REPLAY: "replay", What.HELP: "operationList"}
# PES's buttons in its order (its pictures).
const CHOICES := {Kind.PAUSE: [What.SIDES, What.HELP, What.GAME_PLAN, What.REPLAY, What.CAMERA, What.SYSTEM, What.LEAVE],
		Kind.BREAK: [What.HIGHLIGHTS, What.RECORDS, What.GO_ON, What.GAME_PLAN, What.LEAVE],
		Kind.RESULT: [What.HIGHLIGHTS, What.RECORDS, What.REMATCH, What.TEAMS, What.LEAVE]}
const BUTTONS := {3: "pauseMenuSelect3", 4: "pauseMenuSelect4", 5: "pauseMenuSelect4", 6: "pauseMenuSelect4",
		7: "pauseMenuSelect4"}  # 3 and any other number (0x1404E61FB)
const COUNT_LABELS := 5  # the film has "setNumChoices_1" to "_5", and "_more"
const BUTTONS_SHOWN := 5  # whole, from the chosen places of PES's picture; INF: the row moves on when the cursor passes them
const BUTTON_PLACES := 9  # the film's clips c_button_0 to c_button_8
const AWAY := Vector2(0, 100000)  # a place without a button shows nothing, as in PES's picture
const FIRST_CHOSEN := {Kind.PAUSE: What.GAME_PLAN, Kind.BREAK: What.GO_ON, Kind.RESULT: What.REMATCH}
const FIRST_BUTTON := 2  # the film's clip c_button_2 is the first that shows
# INF: by PES's picture of its pause menu.
const STATS_SCALE := 0.786  # the heights of the film's boxes
const STATS_SCORE_SCALE := 2.14
const TITLE_SCALE := 0.88
const TIME_SCALE := 0.8
const SCORE_SCALE := 1.9
const EVENTS_SHOWN := 5  # rows of the course's film

var emblem := ""  # the competition's, on the statistics; "": none
var has_sides := false  # Select Sides is a page of the menus before a match: without them the pause has no button for it
var _match: Object  # PesMatch
var _team: Callable       # a side's number of its team
var _team_name: Callable
var _kind := Kind.PAUSE
var _statistics := false  # the full picture's, before the panel
var _page := 0  # of PARTS_OF
var _at := 0
var _first_button := 0  # the choice in the first whole place
var _first_event := 0
var _first_rating := 0
var _licence := ""
var _watching := false  # PES's highlights play under the foot
var _song_ticks := 0    # until PES's bar with the song's name leaves

## of: PesMatch. team: the number of a side's team; team_name: its name.
func setup(library: PesLibrary, of: Object, team: Callable, team_name: Callable) -> Error:
	_match = of
	_team = team
	_team_name = team_name
	var err := _open_films(library)
	if err == OK:
		err = _menu.add_film("info", FOLDER % PANEL, "pauseMenuInfo")
	if err != OK:
		return err
	_menu.add_film("record", FOLDER % PANEL, "pauseMenu_teamRecord")
	_menu.add_film("timeline", FOLDER % PANEL, "pauseMenu_timeline")
	_menu.add_film("ratings", FOLDER % PANEL, "pauseMenu_playerStats")
	_menu.add_film("wins", FOLDER % PANEL, "pauseMenu_ballWinning")
	_menu.add_film("attack", FOLDER % PANEL, "pauseMenu_attackingArea")
	for i in 2 * RATINGS_SHOWN:
		_menu.add_film_in("ratings", "loaderSwf_cmnIconMOM", "choice_%d" % i, "ratings/mom_%d" % i, FOLDER % Records.MOM, "cmnIconMOM", false)
	for film: String in [BUTTONS[3], BUTTONS[4]]:
		_menu.add_film(film, FOLDER % PANEL, film)
	_menu.add_film("footer", FOLDER % COMPOSITE, "cmnFooter")
	_menu.add_film("bgm", FOLDER % "system/cmnPartsHud", "cmnBgmBar")
	_menu.show_film("bgm", false)
	return OK

## PES names the song that begins under its highlights: the bar flies in, stays 2,416 ms and leaves (0x140E7E9D0).
func show_song(title: String, artist: String) -> void:
	if not _watching:
		return
	_menu.show_film("bgm", true)
	_menu.play("bgm", "bgmBar_frameIn")
	_menu.set_text("bgm", "title", title, LEFT, 1.0, PES, "title", _colours[WHITE])
	_menu.set_text("bgm", "artist", artist, RIGHT, 1.0, PES, "artist", _colours[WHITE])
	_song_ticks = SONG_TICKS

func _tick() -> void:
	if _song_ticks > 0:
		_song_ticks -= 1
		if _song_ticks == 0:
			_menu.play("bgm", "bgmBar_frameOut")

## statistics: the full picture first, as after a period; PES comes back to the panel from its highlights.
func open(kind: Kind, statistics := true) -> void:
	_kind = kind
	if statistics:
		_at = _choices().find(FIRST_CHOSEN[kind])
		_first_button = 0
	_page = 0
	_first_event = 0
	_first_rating = 0
	_watching = false
	_song_ticks = 0
	_menu.show_film("bgm", false)
	_statistics = statistics and kind != Kind.PAUSE and _open_statistics()
	_show_panel(not _statistics)
	_menu.play("footer", "frameInProceed")
	visible = true

func close() -> void:
	visible = false

## PES's highlights: only their two buttons stand, at the foot.
func watch_highlights() -> void:
	_watching = true
	_statistics = false
	_show_panel(false)
	_fill_footer([[PAD_MENU, TEXT_RETURN, _return], [PAD_CONFIRM, TEXT_NEXT_HIGHLIGHT, _confirm]])
	visible = true

func _part() -> Part:
	return PARTS_OF[_kind][_page]

func _choices() -> Array:
	return CHOICES[_kind].filter(func(what: What) -> bool: return what != What.SIDES or has_sides)

func _buttons() -> String:
	return BUTTONS[_choices().size()]

func _title(hud: Dictionary) -> int:
	if _kind == Kind.PAUSE:
		return TEXT_PAUSE
	if _kind == Kind.RESULT and _extra_time():
		return TEXT_AFTER_EXTRA_TIME
	return TEXTS_OVER.get(int(hud["period"]), TEXT_FULL_TIME)

func _extra_time() -> bool:
	return _match.report()["events"].any(func(e: Dictionary) -> bool: return e["period"] > 1)

# A side's words in a row of the statistics.
func _value(report: Dictionary, text: int, side: int) -> String:
	if text == TEXT_POSSESSION:
		return TEXT_PERCENT % report["possession"][side]
	var counts: PackedInt32Array = report["counts"][side]
	var of: Array = ROWS[text]
	return str(counts[of[0]]) if of.size() == 1 else _lists.text(TEXT_WITH_PART) % [counts[of[0]], counts[of[1]]]

# --- the statistics over the picture

func _open_statistics() -> bool:
	var hud: Dictionary = _match.hud()
	var licence: String = PesMatchHud.LICENCES[mini(hud["licence"], PesMatchHud.EURO2 - 1)]
	if licence != _licence:
		if _menu.add_textures(FOLDER % (TEXTURES_OF_LICENCE % licence)) != OK \
				or _menu.add_film(STATS, FOLDER % ("licence/" + LICENCE_FILM % licence), LICENCE_FILM % licence) != OK:
			return false
		_licence = licence
	_menu.show_film(STATS, true)
	_menu.play(STATS, "frameInProceed")
	_menu.set_text(STATS, "result", _lists.text(_title(hud)), CENTRE, STATS_SCALE, MATCH_BOLD, "", _colours[WHITE])
	_menu.play(STATS, "emblemCompe_usual", "emblemCompe")
	_menu.set_picture(STATS, "emblemCompe", emblem)
	var report: Dictionary = _match.report()
	for side in 2:
		_menu.set_text(STATS, "teamName_" + LEFT_RIGHT[side], _team_name.call(side), CENTRE, STATS_SCALE, MATCH_BOLD, "", _colours[WHITE])
		_menu.set_picture(STATS, "emblem_" + LEFT_RIGHT[side], CREST % _team.call(side))
	var rows: Array = [TEXT_GOALS, TEXT_POSSESSION] + ROWS.keys()
	for i in rows.size():
		var row := "c_item_%d" % i
		if rows[i] == TEXT_GOALS:  # the score, large and without a word (0x1404E13F0)
			for side in 2:
				_menu.set_text(STATS, "value" + SIDES[side].capitalize(), str(hud["sides"][side]["score"]), CENTRE, STATS_SCORE_SCALE, MATCH_BOLD, row, _colours[WHITE])
			continue
		_menu.set_text(STATS, "itemName", _lists.text(rows[i]), CENTRE, 1.0, PES, row, _colours[WHITE])
		for side in 2:
			_menu.set_text(STATS, "value" + SIDES[side].capitalize(), _value(report, rows[i], side), CENTRE, 1.0, PES, row, _colours[WHITE])
	_fill_footer([[PAD_CONFIRM, TEXT_CONFIRM, _confirm]])
	return true

# --- the panel

func _show_panel(on: bool) -> void:
	if not _licence.is_empty() and on:
		_menu.show_film(STATS, false)
	var choices := _choices()
	for film: String in [BUTTONS[3], BUTTONS[4]]:
		_menu.show_film(film, on and film == _buttons())
	_menu.show_film("info", on)
	for part: Part in FILMS_OF:
		_menu.show_film(FILMS_OF[part], on and _part() == part)
	if not on:
		return
	_menu.play(_buttons(), "ready_off", "groupButton")
	_menu.play(_buttons(), "setNumChoices_%d" % choices.size() if choices.size() <= COUNT_LABELS else "setNumChoices_more", "buttonGroup_0")
	_menu.play(_buttons(), "scroll_stop")
	for film: String in FILMS_OF.values():
		_menu.play(film, "show")
	_fill_info()
	_fill_part()
	_fill_buttons()
	_fill_footer([[PAD_CONFIRM, TEXT_CONFIRM, _confirm]] + ([[PAD_RETURN, TEXT_RETURN, _return]] if _kind == Kind.PAUSE else []))

func _fill_info() -> void:
	var hud: Dictionary = _match.hud()
	var report: Dictionary = _match.report()
	_menu.set_text("info", "matchState", _lists.text(_title(hud)), CENTRE, TITLE_SCALE, MATCH_BOLD, "", _colours[WHITE])
	_menu.set_text("info", "time", "%d:%02d" % [hud["minute"], hud["second"]], CENTRE, TIME_SCALE, MATCH_BOLD, "", _colours[WHITE])
	_menu.play("info", "aggregate_off", "agreegate")
	var shoot_out: Array = report["shoot_out"]
	_menu.play("info", "pkScore_off" if shoot_out.is_empty() else "pkScore_on", "scoreTime")
	for side in 2:
		_menu.set_picture("info", "emblem_" + SIDES[side], CREST % _team.call(side))
		_menu.set_text("info", "teamName_" + SIDES[side], _team_name.call(side), CENTRE, 1.0, PES, "", _colours[WHITE])
		_menu.set_text("info", "score_" + SIDES[side], str(hud["sides"][side]["score"]), CENTRE, SCORE_SCALE, MATCH_BOLD, "", _colours[WHITE])
		if not shoot_out.is_empty():
			_menu.set_text("info", "pkScore_" + SIDES[side], str(shoot_out[side]), CENTRE, 1.0, PES, "", _colours[WHITE])

func _fill_part() -> void:
	_menu.play("info", "LR_on", "listHeader")
	_menu.set_text("info", "listHeader_L1", PAD_LEFT, CENTRE, 1.0, PES, "listHeader", _colours[WHITE])
	_menu.set_text("info", "listHeader_R1", PAD_RIGHT, CENTRE, 1.0, PES, "listHeader", _colours[WHITE])
	_menu.set_text("info", "listHeader", _lists.text(TEXTS_PARTS[_part()]), CENTRE, 1.0, PES, "listHeader", _colours[WHITE])
	match _part():
		Part.TIMELINE: _fill_timeline()
		Part.RATINGS: _fill_ratings()
		Part.WINS: _fill_wins()
		Part.ATTACK: _fill_attack()
		_: _fill_record()

func _fill_record() -> void:
	var report: Dictionary = _match.report()
	var rows: Array = [TEXT_POSSESSION] + ROWS.keys()
	for i in rows.size():
		var row := "choice_%d" % i
		_menu.set_text("record", "teamRecord_item", _lists.text(rows[i]), CENTRE, 1.0, PES, row, _colours[WHITE])
		for side in 2:
			_menu.set_text("record", "teamRecord_value_" + SIDES[side], _value(report, rows[i], side), CENTRE, 1.0, PES, row, _colours[WHITE])

# PES's "Ball Winning Areas" (0x1404EECE0, 0x1404EEE50): where each side won the ball, its own goal below.
func _fill_wins() -> void:
	var won: Array = _match.report()["won"]
	for side in 2:
		var places := PackedVector2Array()
		for at: Vector2 in won[side]:  # along the pitch, across it
			places.append(Vector2(at.y, 1.0 - at.x))
		_menu.set_marks("wins", "area", "choice_%d" % side, WIN_MARK, places)

# PES's "Attacking Areas" (0x1404EE590): the share of each third, the largest in the stronger letters.
func _fill_attack() -> void:
	var shares: Array = _match.report()["attack"]
	for side in 2:
		var most := 0
		for share: int in shares[side]:
			most = maxi(most, share)
		for third in 3:
			var box := "choice_%d/d_percent_%d" % [side, third]
			var share: int = shares[side][third]
			_menu.play("attack", "percentText_normal" if share and share == most else "percentText_weak", box)
			_menu.set_text("attack", "value", _lists.text(TEXT_ATTACK_SHARE) % share, CENTRE, 1.0, PES, box, _colours[WHITE])

# PES's "Player Ratings" (0x1404ECA50): both sides beside each other, in the records' order.
func _fill_ratings() -> void:
	var records: Array = _match.records()
	_first_rating = clampi(_first_rating, 0, maxi(0, maxi(records[0].size(), records[1].size()) - RATINGS_SHOWN))
	_menu.clear_fields("ratings")
	for i in 2 * RATINGS_SHOWN:
		var row := "choice_%d" % i
		var men: Array = records[i % 2]
		var n := _first_rating + i / 2
		var man: Dictionary = men[n] if n < men.size() else {}
		_menu.show_film("ratings/mom_%d" % i, not man.is_empty())
		if man.is_empty():
			continue
		_menu.set_text("ratings", "stats_uniformNumber", str(man["shirt"]), RIGHT, 1.0, PES, row, _colours[WHITE])
		_menu.set_text("ratings", "stats_playerName", man["name"], LEFT, 1.0, PES, row, _colours[WHITE])
		_menu.set_text("ratings", "stats_rating", Records.rating(man, _match.over()), RIGHT, 1.0, PES, row, _colours[WHITE])
		_menu.play("ratings/mom_%d" % i, "MOM_on" if _match.over() and man["man_of_the_match"] and man["rating"] > 0.0 else "MOM_off")

# The headings and events of the match so far, as PES lists them (0x1404EBD10).
func _course() -> Array:
	var period: int = _match.hud()["period"]
	var events: Array = _match.report()["events"]
	var rows: Array = [TEXT_KICK_OFF]
	for part in 4:
		rows.append_array(events.filter(func(e: Dictionary) -> bool: return e["period"] == part))
		if part < TEXTS_BETWEEN.size() and period >= 2 * part + 2 and (part == 0 or period < 8 or _extra_time()):
			rows.append(TEXTS_BETWEEN[part])
	if period >= 10:
		rows.append(TEXT_MATCH_ENDS)
	return rows

func _fill_timeline() -> void:
	var rows := _course()
	_first_event = clampi(_first_event, 0, maxi(0, rows.size() - EVENTS_SHOWN))
	_menu.clear_fields("timeline")
	for i in EVENTS_SHOWN:
		var row := "choice_%d" % i
		var n := _first_event + i
		if n >= rows.size():
			_menu.play("timeline", "timeline_none", row)
			_menu.play("timeline", "line_none", row)
			continue
		_menu.play("timeline", "line_first" if n == 0 else "line_last" if n == rows.size() - 1 else "line_default", row)
		if rows[n] is int:
			_menu.play("timeline", "timeline_text", row)
			_menu.set_text("timeline", "timeline_text", _lists.text(rows[n]), CENTRE, 1.0, PES, row, _colours[WHITE])
		else:
			_menu.play("timeline", "timeline_event", row)
			_fill_event(row, rows[n])

# The film has a clip for either side in a row and shows one: what is said of the row goes to both.
func _fill_event(row: String, event: Dictionary) -> void:
	_menu.play("timeline", "eventSide_" + SIDES[event["side"]], row)
	var time := _lists.text(TEXT_MINUTE) % event["minute"] if event["added"] == 0 else _lists.text(TEXT_MINUTE_ADDED) % [event["minute"], event["added"]]
	_menu.set_text("timeline", "timeline_time", time, CENTRE, 1.0, PES, row, _colours[WHITE])
	var other: String = _lists.text(TEXT_OWN_GOAL) if event["own_goal"] else event["other"]
	var kind: String = {GOAL: "goalAssist" if other else "goal", CARD: "cardRed" if event["red"] else "cardYellow"}.get(event["kind"], "memberChange")
	_menu.play("timeline", "eventType_" + kind, row)
	var align := RIGHT if event["side"] == 0 else LEFT
	_menu.set_text("timeline", "playerName_0", event["name"], align, 1.0, PES, row, _colours[WHITE])
	_menu.set_text("timeline", "playerName_1", other, align, 1.0, PES, row, _colours[WHITE])

func _fill_buttons() -> void:
	var choices := _choices()
	var film := _buttons()
	var first := clampi(_first_button, maxi(0, _at - BUTTONS_SHOWN + 1), mini(_at, maxi(0, choices.size() - BUTTONS_SHOWN)))
	if first != _first_button:
		_menu.play(film, "scroll_left" if first > _first_button else "scroll_right")
		_first_button = first
	for place in BUTTON_PLACES:
		var button := "c_button_%d" % place
		var i := place - FIRST_BUTTON + _first_button
		var there := i >= 0 and i < choices.size()
		_menu.move_clip(film, button, Vector2.ZERO if there else AWAY, "buttonGroup_1")
		if not there:
			continue
		var text: int = TEXT_NEXT.get(int(_match.hud()["period"]), TEXT_NEXT[2]) if choices[i] == What.GO_ON else TEXTS[choices[i]]
		_menu.play(film, "cursorOver" if i == _at else "cursorOut", button)
		_menu.set_text(film, "itemName", _lists.text(text), CENTRE, 1.0, PES, button, _colours[CHOSEN if i == _at else DARK])
		_menu.set_sheet(film, "loaderTex", FOLDER % (ICON % ICONS_OF[choices[i]]), button)

# --- keys and mouse

func _move(across: int, down: int) -> void:
	if _statistics:
		return
	if across:
		_go_to(posmod(_at + across, _choices().size()))
	elif _part() == Part.TIMELINE:
		_first_event += down
		_fill_timeline()
	elif _part() == Part.RATINGS:
		_first_rating += down
		_fill_ratings()

func _go_to(button: int) -> void:
	if button != _at:
		_at = button
		sounded.emit(SOUND_MOVE)
		_fill_buttons()

func _press_other(key: Key) -> bool:
	if key not in [KEY_PAGEUP, KEY_PAGEDOWN] or _statistics:
		return false
	_turn_part(1 if key == KEY_PAGEDOWN else -1)
	return true

func _turn_part(by: int) -> void:
	_page = posmod(_page + by, PARTS_OF[_kind].size())
	sounded.emit(SOUND_PAGE)
	_show_panel(true)

func _confirm() -> void:
	sounded.emit(SOUND_CONFIRM)
	if _watching:
		chosen.emit(What.NEXT_HIGHLIGHT)
		return
	if _statistics:
		_statistics = false
		_show_panel(true)
	else:
		var what: What = _choices()[_at]
		if what in [What.GAME_PLAN, What.SYSTEM, What.RECORDS, What.SIDES, What.CAMERA, What.HELP]:
			step_aside()
		chosen.emit(what)

func _return() -> void:
	if _watching:
		sounded.emit(SOUND_RETURN)
		chosen.emit(What.END_HIGHLIGHTS)
	elif _kind == Kind.PAUSE:
		sounded.emit(SOUND_RETURN)
		chosen.emit(What.GO_ON)

func _button_under(at: Vector2) -> int:
	for i in _choices().size():
		var place := FIRST_BUTTON + i - _first_button
		if place >= 0 and place < BUTTON_PLACES and _menu.box_of(_buttons(), "rect", "c_button_%d" % place).has_point(at):
			return i
	return -1

func _point(at: Vector2) -> void:
	var button := _button_under(at)
	# a cut-off button is taken by a click only: under a resting pointer the row would slide on and on
	if not _statistics and button >= 0 and button - _first_button in range(BUTTONS_SHOWN):
		_go_to(button)

func _click_at(at: Vector2) -> void:
	if _statistics:
		_confirm()
	elif _button_under(at) >= 0:
		_go_to(_button_under(at))
		_confirm()
	elif _menu.box_of("info", "listHeader_L1", "listHeader").has_point(at):
		_turn_part(-1)
	elif _menu.box_of("info", "listHeader_R1", "listHeader").has_point(at):
		_turn_part(1)

func _turn_wheel(by: int) -> void:
	_move(0, by)
