class_name PesMatchHud
extends CanvasLayer
## PES's in-match HUD over PES's own match: the scoreboard, the two name plates and the radar, from PES's own movies, font and layout
## (PesHud), fed with what PES's HUD shows (PesMatch.hud()). docs/ports/pes-port-MatchHud.md.

const STAGE := Vector2(1920, 1080)  # the size PES lays its HUD out for
const MOVIE_HZ := 60.0
const FONTS := {0: "common/menu/font/pes_fnt.bin", 21: "common/menu/font/matchBold_fnt.bin",
		29: "common/menu/font/numMatch_fnt.bin", -1: "common/menu/font/ext_fnt.bin"}  # by PES's number; -1: the pad's buttons, in any font's text
const GENERAL := "common/menu/general/game2d%s.bin"
const LICENCE := "common/menu/licence/game2d%s%s.bin"
const TEXTURES := "common/menu/licence/licenceTexture%s.bin"
# PES's scoreboards, by its number for them (0x1420C1FF0). 0 is its own.
const LICENCES: Array[String] = ["Pes", "Ucl", "England", "France", "Italy", "Spain", "Brazil", "Euro", "Euro2"]
const EURO2 := 8  # it shares the layout, the textures and the titles of EURO
const SCORE := "game2d_score"
const RADAR := "game2d_rader"
const RADAR_PLACE := "game2d_rader_bottom"  # where the radar of the captured match lies; PES's user can choose the left or the right
const PLATES: Array[String] = ["game2d_namePlateLeft", "game2d_namePlateRight"]
const TAGS := "tags"  # the names over the men in control
const LEFT_PLATE := 0
const RIGHT_PLATE := 1
const SIDES: Array[String] = ["home", "away"]
const LEFT := 0
const CENTRE := 1
const RIGHT := 2
const SCORE_TEXT_SCALE := 0.688  # the movies' own settings for their texts, read from PES's live text nodes
const PLATE_TEXT_SCALE := 0.5
# PES's triangle over a man in control (model2D::ModelCursor): its picture, 27 of a name node's pixels shown at 0.75.
const MARKER := "Asset/model/game2d/d2_cursor_a/sourceimages/tga/#windx11/d2_cursor_a_alp_nomip.ftex"
const MARKER_SIZE := 20.25
const TAG_TEXT_SCALE := 0.35  # PES draws the names over the men into textures of 256 x 42 and shows those 162 x 26 large
const DIGIT := "MatchPlate_texFont_digit%d"
const MAX_CARDS := 4
const TACTICS: Array[String] = ["d_tactics_up", "d_tactics_down", "d_tactics_left", "d_tactics_right"]
const CREST := "common/render/symbol/flag/e_%06d_r.png"
const TEAM_ID_FACTOR := 100  # a player's number is his team's number times this plus his own
const MEN := 22

var hidden := {}  # the parts the player does not want: movies, TAGS
var _match: PesMatch
var _hud := PesHud.new()
var _marker: Texture2D
var _markers: Array[Rect2] = []
var _marker_colours := PackedColorArray()
var _popups := preload("res://match/hud/pes_match_popups.gd").new()
var _half_pitch: Vector2
var _canvas := Node2D.new()
var _frames := 0.0
var _shown := {}
var _digits := -1
var _is_over := false

## half_pitch: half the pitch's length and width in metres.
func setup(library: PesLibrary, of: PesMatch, half_pitch: Vector2) -> Error:
	_match = of
	_half_pitch = half_pitch
	var licence: int = of.hud()["licence"]
	var shared := LICENCES[7 if licence == EURO2 else licence]
	var layout := LICENCE % [shared, "Layout"]
	var general := GENERAL % ""
	var general_layout := GENERAL % "Layout"
	_hud.open(library)
	_marker = library.load_texture(MARKER)
	var err := OK
	for number: int in FONTS:
		if err == OK:
			err = _hud.add_font(number, FONTS[number])
	if err == OK:
		err = _hud.add_textures(TEXTURES % shared)
	if err == OK:
		err = _hud.add_screen(general, RADAR, general_layout, RADAR_PLACE)
	for plate in PLATES:
		if err == OK:
			err = _hud.add_screen(general, plate, general_layout, plate)
	if err == OK:
		err = _hud.add_screen(LICENCE % [LICENCES[licence], ""], SCORE, layout, SCORE)
	if err != OK:
		return err
	# A pack can put PES's own pictures into another competition's textures and leave that one's banner, which then finds none of its own (4cc's England).
	var winners := "Pes" if _hud.has_image("hudTexPes_plate_1") else shared
	# Enter holds the titles before the match (match card, commentators, line-ups), Pk the shoot-out's, CompeWinner a ceremony's, Replay PES's replay bar.
	_popups.setup(_hud, of, [[LICENCE % [LICENCES[licence], ""], layout], [general, general_layout], [LICENCE % [shared, "Enter"], layout], [LICENCE % [shared, "Pk"], layout],
			[LICENCE % [winners, "CompeWinner"], layout], [GENERAL % "Replay", general_layout]])
	_hud.play(SCORE, "title_pes")
	_hud.play(SCORE, "scoreTime_losstime_off")
	_hud.play(SCORE, "scoreTime_aggregate_off")
	_hud.play(SCORE, "scoreTime_time_show")
	_canvas.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR  # without the smaller mipmaps, as PES: they blur the letters
	_canvas.draw.connect(_draw_hud)
	add_child(_canvas)
	for i in PLATES.size():
		_hud.play(PLATES[i], "tacticsBalloon_off")
	update(0.0)
	for movie: String in [SCORE, RADAR] + PLATES:
		_hud.finish(movie)
	return OK

func toggle_replay_bar() -> void:
	_popups.replay_bar_hidden = not _popups.replay_bar_hidden

func name_stadium(name: String) -> void:
	_popups.stadium_name = name

# alpha: how far the picture is from the match's last frame but one to its last.
func update(delta: float, alpha := 1.0) -> void:
	var now := _match.hud()
	_show(SCORE, now["score_shown"])
	_show(RADAR, now["radar_shown"])
	_update_clock(now)
	for i in SIDES.size():
		_update_side(i, now["sides"][i])
	_update_plate(LEFT_PLATE, now["left_team"], now["sides"])
	_update_plate(RIGHT_PLATE, now["right_team"], now["sides"])
	_update_radar(now["sides"])
	for i in SIDES.size():
		var side: Dictionary = now["sides"][i]
		_hud.set_tag(SIDES[i], side["man_name"] if side["tag_shown"] and not hidden.has(TAGS) else "", _match.tag_place(i, alpha) * STAGE, TAG_TEXT_SCALE)
	_markers.clear()
	_marker_colours = _match.marker_colours()
	var size := Vector2(MARKER_SIZE, MARKER_SIZE)
	for i in _marker_colours.size():
		_markers.append(Rect2(_match.marker_place(i, alpha) - size / 2, size))
	_popups.update()
	_frames = minf(_frames + delta * MOVIE_HZ, MOVIE_HZ)
	_hud.advance(int(_frames))
	_frames -= int(_frames)
	_canvas.queue_redraw()

func _show(movie: String, on: bool) -> void:
	on = on and not hidden.has(movie)
	if not _shown.has(movie):  # a movie rests on its first frame, where everything is there
		_hud.play(movie, "show" if on else "off")
	elif on != _shown[movie]:
		_hud.play(movie, "show" if on else "hide")
	_shown[movie] = on

func _update_clock(now: Dictionary) -> void:
	var minute: int = now["minute"]
	var second: int = now["second"]
	var digits := 3 if minute >= 100 else 2 if minute >= 10 else 1
	if digits != _digits:
		_digits = digits
		_hud.play(SCORE, "time_disit_%d" % digits)
		_hud.play(SCORE, "lossTime_disit_%d" % digits)
	if now["over"] != _is_over:
		_is_over = now["over"]
		_hud.play(SCORE, "scoreTime_losstime_show" if _is_over else "scoreTime_losstime_shortHide")
		_hud.play(SCORE, "scoreTime_time_hide" if _is_over else "scoreTime_time_show")
	var shown := [minute / 100, minute / 10 % 10, minute % 10, second / 10, second % 10]
	const OVER_CLIPS := ["losstime_min_02", "losstime_min_01", "losstime_min_00", "losstime_sec_01", "losstime_sec_00"]
	for i in shown.size():
		var image: String = "" if i < 3 - digits else DIGIT % shown[i]
		_hud.set_image(SCORE, "numbers_%d" % i, image)
		_hud.set_image(SCORE, OVER_CLIPS[i], image)
	_hud.set_text(SCORE, "losstime", "+%d" % now["added_min"] if _is_over else "", CENTRE, 1.0)

func _update_side(i: int, side: Dictionary) -> void:
	var name := SIDES[i]
	_hud.set_text(SCORE, "teamScore_" + name, str(side["score"]), CENTRE, SCORE_TEXT_SCALE)
	_hud.set_text(SCORE, "teamName_" + name, side["team"], CENTRE, SCORE_TEXT_SCALE)
	_hud.set_colour(SCORE, "firstTeamColor_" + name, side["first_colour"])
	_hud.set_colour(SCORE, "secondTeamColor_" + name, side["second_colour"])
	_play_once(SCORE, "cardNum_" + name, "cardNum_%s%d" % [name, mini(side["cards"], MAX_CARDS)])

# team: whose man the plate shows. PES exchanges the plates with the ends.
func _update_plate(place: int, team: int, sides: Array) -> void:
	var plate := PLATES[place]
	var side: Dictionary = sides[team]
	var number_of_team: int = _match.man_id(team * MEN / SIDES.size()) / TEAM_ID_FACTOR
	if _shown.get(plate + "team") != number_of_team:
		_shown[plate + "team"] = number_of_team
		_shown.erase(plate + "level")
		_shown.erase(plate + "tactics")
		_hud.set_picture(plate, "emblem", CREST % number_of_team)
	_show(plate, side["plate_shown"])
	var number: int = side["man_number"]
	_hud.set_text(plate, "uniformNumber", str(number) if number >= 0 else "", CENTRE, PLATE_TEXT_SCALE)
	_hud.set_text(plate, "playerName", side["man_name"], LEFT if place == LEFT_PLATE else RIGHT, PLATE_TEXT_SCALE)
	_hud.set_gauge(plate, "gaugeUpper", side["stamina"], side["stamina_colour"])
	_play_once(plate, "yellowCard", "yellowCard_on" if side["plate_card"] else "yellowCard_off")
	_update_tactics(plate, side)

# As 0x1420FBF20 and 0x1420FBFD0: a change runs its transition and lights the plate once.
func _update_tactics(plate: String, side: Dictionary) -> void:
	var level: int = side["attack_level"]
	var was: int = _shown.get(plate + "level", level)
	if was != level or not _shown.has(plate + "level"):
		_shown[plate + "level"] = level
		_hud.play(plate, "attackDefenceLevel_%d" % level if was == level else "attackDefenceLevel_%d_%d" % [was, level])
		_hud.play(plate, "attackDefenceLevelChange_off" if was == level else "attackDefenceLevelChange_show")
	var on: int = side["tactics"]
	var had: int = _shown.get(plate + "tactics", on)
	if had != on or not _shown.has(plate + "tactics"):
		_shown[plate + "tactics"] = on
		for t in TACTICS.size():
			var now := on >> t & 1
			var label := ("on" if now else "off") if now == had >> t & 1 else "show" if now else "hide"
			_hud.play(plate, "tactics_" + label, TACTICS[t])
		_hud.play(plate, "tacticsChange_off" if had == on else "tacticsChange_show")

# A label is played when it changes, not while it stays.
func _play_once(movie: String, what: String, label: String) -> void:
	if _shown.get(movie + what) != label:
		_shown[movie + what] = label
		_hud.play(movie, label)

func _update_radar(sides: Array) -> void:
	var places := PackedVector2Array()
	var colours := PackedColorArray()
	for man in MEN:
		if _match.man_present(man):
			places.append(_on_radar(_match.man_position(man, 1.0)))
			colours.append(sides[man * SIDES.size() / MEN]["radar_colour"])
	_hud.set_dots(RADAR, places, colours, _on_radar(_match.ball_position(1.0)))

func _on_radar(place: Vector3) -> Vector2:
	return Vector2(place.x, place.z) / _half_pitch

func _draw_hud() -> void:
	var window := _canvas.get_viewport_rect().size
	var scale := minf(window.x / STAGE.x, window.y / STAGE.y)
	var stage := Transform2D(0.0, Vector2(scale, scale), 0.0, (window - STAGE * scale) / 2.0)
	if _marker:
		_canvas.draw_set_transform_matrix(stage)
		for i in _markers.size():
			_canvas.draw_texture_rect(_marker, _markers[i], false, _marker_colours[i])
		_canvas.draw_set_transform_matrix(Transform2D())
	_hud.draw(_canvas.get_canvas_item(), stage)
