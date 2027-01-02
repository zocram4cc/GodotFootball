extends RefCounted
## PES's popup screens over its match: goal, title, big score, card, injury, substitution, statistics, message. PES's own screens decide
## which is up, what it plays and what it says (PesMatch.popups()); this keeps PesHud's movies the same. docs/ports/pes-port-MatchHud.md 7.

const PICTURE := "common/render/symbol/flag/%s.png"
const FILE := "common/render/%s"
# PES puts these into the place of its statistics box (0x140D90A90 and 0x1420F29A0 return 7, game2d_stats), and the winners banner (row 5) into one that is
# written another way; the others have their own.
# The films hold no stop, so a clip PES never plays runs to its last label. PES darkens the shoot-out's left lamps itself and leaves the right ones to this
# (0x1420EAA50; both rows are grey in the game at 0-0). ponytail: PesHud rests such clips on their first picture; only this film shows the difference.
const RUN_OUT := {"game2d_pkScore": "lamp_off"}
const PLACES := {"game2dCompeWinner": "game2d_compeWinner", "game2d_card": "game2d_stats", "game2d_memberChange": "game2d_stats", "game2d_goal": "game2d_stats",
		"game2dReplay": "game2d_replay"}
const NEW_TICKS := 4  # a screen whose last label is older than this was up before we looked

var _hud: PesHud
var _match: PesMatch
var _sources: Array
var _played := {}  # by movie: the frame of the last label played
var _unknown := {}
var _frame := -1
# PES's "Toggle Display" (0x1420EBB47 turns a byte of its own for button 28, which the pads' short table lacks): the replay bar stands or not.
var replay_bar_hidden := false
var stadium_name := ""  # of a stadium pack that is played in; PES's card knows only the stadium it stands in for

## sources: pairs of the containers a movie and its place are looked for in, the first that has both.
func setup(hud: PesHud, of: PesMatch, sources: Array) -> void:
	_hud = hud
	_match = of
	_sources = sources
	for source: Array in sources:  # read now: the first screen of one stopped the picture while it was
		for container: String in source:
			_hud.preload(container)

func update() -> void:
	var frame := _match.frame_number()
	if frame == _frame:
		return
	_frame = frame
	var up := {}
	for screen: Dictionary in _match.popups():
		var movie: String = screen["movie"]
		if movie == "game2dReplay" and replay_bar_hidden:
			continue
		if _played.has(movie) or _add(movie):
			up[movie] = true
			_show(movie, screen)
	for movie: String in _played.keys():
		if not up.has(movie):
			_hud.remove_screen(movie)
			_played.erase(movie)

func _add(movie: String) -> bool:
	if _unknown.has(movie):
		return false
	for source: Array in _sources:
		if _hud.add_screen(source[0], movie, source[1], PLACES.get(movie, movie)) == OK:
			_played[movie] = -1
			if RUN_OUT.has(movie):
				_hud.play(movie, RUN_OUT[movie])
			return true
	_unknown[movie] = true
	push_warning("PES shows %s, which the HUD's files do not place" % movie)
	return false

func _show(movie: String, screen: Dictionary) -> void:
	var before: int = _played[movie]
	for label: Dictionary in screen["labels"]:
		if label["frame"] > before:
			_hud.play(movie, label["label"], label["in"])
			_played[movie] = maxi(_played[movie], label["frame"])
	if before < 0 and _played[movie] < _frame - NEW_TICKS:
		_hud.finish(movie)
	_hud.clear_fields(movie)
	for field: Dictionary in screen["fields"]:
		if field["picture"]:
			_hud.set_picture(movie, field["name"], PICTURE % field["text"], field["in"])
		elif field["file"]:
			_hud.set_picture(movie, field["name"], FILE % field["text"], field["in"])
		else:
			var text: String = field["text"]
			if field["name"] == "text_save":  # the replay bar's "X Save Replay  <times>": nothing is saved here, so only the times stand
				text = text.substr(text.find("  ") + 2)
			elif field["name"] == "stadiumName" and not stadium_name.is_empty():
				text = stadium_name
			_hud.set_text(movie, field["name"], text, field["align"], field["scale"], field["font"], field["in"], field["colour"])
