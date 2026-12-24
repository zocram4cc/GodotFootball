extends "res://match/match.gd"
## PES's own match: every man, his pose and the ball come from PES's code (PesMatch, apps/pes_match), and this scene draws them. Which 22
## men play comes from the match too: a PES player number is his team's number times 100 plus his own.
## Args (after `--`): --pes21-root DIR --pes-state DIR [--pes-program FILE] [--pes-image FILE] (else $PES_EXE)
##   [--home TEAM --away TEAM] two teams of the install, by PES's numbers; [--seed N] the same match again
## [--home-kit N --away-kit N] [--edit-save FILE] [--ball ID] [--stadium N] [--follow MAN (0-24)] [--follow-scale S] [--camera-pose ...] as match.gd.
## --debug: the debug overlay from the start (F3 switches it). F1: the coaches' keys. --coach-log FILE: where the match writes the coaches' orders
## (else user://coach_orders.txt); --coach-play FILE: gives such a file's orders again.

const DEFAULT_PROGRAM := "res://../build/apps/pes_match"
const TEAM_ID_FACTOR := 100
const PLAYERS := 22  # then the referee and his two assistants
const REFEREE := 22
const SIDE := 11
# PES's FieldInfo +0x00 and +0x08 (docs/ports/pes-port-MatchInfo.md, G+0x2AA8): the lines' outer edges.
const PITCH_HALF_LENGTH_M := 52.56
const PITCH_HALF_WIDTH_M := 34.06
const COACH_LOG := "user://coach_orders.txt"
const MAX_LAG_TICKS := 3  # a slower machine plays slower; it does not try to catch up

var pes_match: PesMatch
var _nets: Array[ArrayMesh] = []  # the goal at -x first
var _stadium_parts: Array[Node3D] = []  # stadium, pitch, crowd: hidden while a scene plays in a set of its own
var _scene_objects := preload("res://match/pes_scene_objects.gd").new()
var _ids := PackedInt32Array()
var _dressed: Array[Array] = []  # what each man was built from: _dress()
var _hud: PesMatchHud
var _sound := preload("res://match/audio/pes_audio.gd").new()
# PES's wipe (fade::Wipe, docs/ports/pes-port-MatchCamera.md 11). ponytail: a cup has a film of its own there; this is PES's default one.
const WIPE_FILM := "movie/fade/WEPESwipe_hd.usm"
const WIPE_FILM_FPS := 60.0
const WIPE_COVERS_FROM := 6  # the film's picture from which the kept one goes: *(*0x1437F5CF8 + 0x10) + 0x24
const WIPE_GOES_S := 0.5  # what a replay asks for (0x1420B2B70); ponytail: the kick-off asks for 1.0, and the frame does not say
var _kept: TextureRect  # the picture PES keeps on the screen while it changes the scene
var _kept_amount := 0.0
var _wipe: TextureRect
var _wipe_film: PesMovie
var _wipe_start_s := 0.0

func _ready() -> void:
	if args.is_empty():
		args = _parse_args(OS.get_cmdline_user_args())
	var image := String(args.get("pes-image", OS.get_environment("PES_EXE")))
	if not args.has("pes21-root") or not args.has("pes-state") or image.is_empty():
		push_error("usage: -- --pes21-root DIR --pes-state DIR [--pes-image FILE, else $PES_EXE]")
		get_tree().quit(2)
		return
	library = PesLibrary.new()
	if library.open(args["pes21-root"]) != OK \
			or (args.has("edit-save") and library.load_edit_save(args["edit-save"]) != OK):
		get_tree().quit(1)
		return
	# The program inherits them (apps/pes_match_coach.hpp).
	OS.set_environment("PES_COACH_LOG", String(args.get("coach-log", ProjectSettings.globalize_path(COACH_LOG))))
	if args.has("coach-play"):
		OS.set_environment("PES_COACH_PLAY", String(args["coach-play"]))
	pes_match = PesMatch.new()
	if not _start_match():
		get_tree().quit(1)
		return
	args["home-team"] = pes_match.man_id(0) / TEAM_ID_FACTOR
	args["away-team"] = pes_match.man_id(SIDE) / TEAM_ID_FACTOR
	_build_players()
	var men := get_child_count()
	_build_stadium()
	preload("res://match/pes_grass.gd").new().start(self)
	_add_audience()
	for node in get_children().slice(men):
		if node is Node3D:
			_stadium_parts.append(node)
			for net in ["goal2L_net.fmdl", "goal2R_net.fmdl"]:
				for member in node.find_children("*", "Node3D", true, false):
					if str(member.get_meta("pes_member", "")).ends_with(net):  # the placement, and the model in it: one mesh
						_nets.append(member.find_children("*", "MeshInstance3D", true, false)[0].mesh)
						break
	add_child(_scene_objects)
	_scene_objects.setup(library)
	_camera = $Camera3D
	_set_fixed_camera()
	_setup_lighting()
	if not _build_ball():
		get_tree().quit(1)
		return
	_add_hud()
	var overlay := preload("res://match/hud/pes_debug_overlay.gd").new()
	add_child(overlay)
	overlay.setup(pes_match, args.has("debug"))
	var coach := preload("res://match/hud/pes_coach.gd").new()
	add_child(coach)
	coach.setup(pes_match)
	_sound.start(self)
	_add_kept_picture()
	_show_frame(0.0)

func _start_match() -> bool:
	var program := String(args.get("pes-program", ProjectSettings.globalize_path(DEFAULT_PROGRAM)))
	var image := String(args.get("pes-image", OS.get_environment("PES_EXE")))
	var options := PackedStringArray()
	for option: String in ["home", "away", "seed"]:
		if args.has(option):
			options.append_array(["--" + option, String(args[option])])
	if pes_match.start(library, program, args["pes-state"], image, options) == OK:
		return true
	push_error("PES's match did not start")
	return false

func _process(delta: float) -> void:
	if pes_match == null:
		return
	_accumulator = minf(_accumulator + delta, MAX_LAG_TICKS * TICK_S)
	while _accumulator >= TICK_S:
		if pes_match.step() != OK:
			# ponytail: the translated code still lacks parts of PES, and the program stops where it meets one; until it does not, the match starts over.
			push_error("PES's match ended after frame %d; starting over" % pes_match.frame_number())
			if not _start_match():
				pes_match = null
				return
		_accumulator -= TICK_S
		_audience_cues(_sound.logic_frame())
	_show_frame(_accumulator / TICK_S)
	_update_audience(delta)
	if _hud:
		_hud.update(delta, _accumulator / TICK_S)

# PES's own stadium for this match; --stadium N draws another one, in which PES's scene cameras stand wrong.
func _stadium_id() -> int:
	return int(args.get("stadium", pes_match.stadium()))

# PES's crowd on the stadium's seats; its colours are the two kits', and PES's goal gets both sides reacting.
var _crowd: PesAudienceBuilder
var _crowd_clock := 0.0

func _add_audience() -> void:
	var sides: Array = pes_match.hud()["sides"]
	var colours := PackedColorArray([sides[0]["first_colour"], sides[0]["second_colour"],
			sides[1]["first_colour"], sides[1]["second_colour"]])
	_crowd = PesAudienceBuilder.new()
	var crowd: Node3D = _crowd.build(library, _stadium_id(), colours)
	if crowd == null:
		push_warning("no PES crowd for stadium %d" % _stadium_id())
		_crowd = null
		return
	print("crowd: %d people" % crowd.get_meta("people"))
	add_child(crowd)

func _update_audience(delta: float) -> void:
	if _crowd == null:
		return
	_crowd_clock += delta
	_crowd.update(_crowd_clock)

# The sound cues of one logic frame: PES's crowd animation is set off by the same names.
func _audience_cues(cues: PackedStringArray) -> void:
	if _crowd == null:
		return
	for cue in cues:
		_crowd.cue(cue)

func _add_hud() -> void:
	_hud = PesMatchHud.new()
	add_child(_hud)
	if _hud.setup(library, pes_match, Vector2(PITCH_HALF_LENGTH_M, PITCH_HALF_WIDTH_M)) != OK:
		push_error("PES's HUD did not load")
		_hud.queue_free()
		_hud = null

func _show_frame(alpha: float) -> void:
	if _on_pes_camera() and pes_match.kept_picture() > 0.0 and _kept_amount == 0.0:
		_keep_picture()  # before anything moves: it is the last frame's
	for i in pes_match.man_count():
		if pes_match.man_id(i) != 0 and _dress(i) != _dressed[i]:  # 0: PES has nobody there now, as while it sets a new match's men up
			_replace_player(i)
		players[i].visible = pes_match.man_present(i)
		players[i].global_position = pes_match.man_position(i, alpha)
		players[i].rotation.y = pes_match.man_heading(i, alpha)
		pes_match.pose(i, _skeletons[i], alpha)
	ball.global_position = pes_match.ball_position(alpha)
	ball.quaternion = pes_match.ball_rotation(alpha)
	for net in _nets.size():
		pes_match.shape_net(_nets[net], net, alpha)
	_scene_objects.show_frame(pes_match.scene_objects())
	for part in _stadium_parts:
		part.visible = pes_match.stadium_shown()
	ball.visible = pes_match.stadium_shown() and pes_match.ball_known()
	_show_camera(alpha)

func _on_pes_camera() -> bool:
	return not _fixed_pose and not args.has("follow")

func _show_camera(alpha: float) -> void:
	if _fixed_pose:
		return
	if args.has("follow"):
		var p: Vector3 = players[int(args["follow"])].global_position
		_camera.look_at_from_position(p + FOLLOW_OFFSET * float(args.get("follow-scale", 1.0)), p + Vector3.UP * FOLLOW_TARGET_HEIGHT_M)
	else:
		pes_match.place_camera(_camera, alpha)
		_show_kept_picture(pes_match.kept_picture(), alpha)

func _add_kept_picture() -> void:
	var layer := CanvasLayer.new()
	layer.layer = 0  # below the score and the clock
	_kept = TextureRect.new()
	_kept.set_anchors_preset(Control.PRESET_FULL_RECT)
	_kept.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_kept.visible = false
	add_child(layer)
	layer.add_child(_kept)
	_wipe = TextureRect.new()
	_wipe.set_anchors_preset(Control.PRESET_FULL_RECT)
	_wipe.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_wipe.visible = false
	layer.add_child(_wipe)
	_wipe_film = PesMovie.new()
	if _wipe_film.open(library, WIPE_FILM) == OK:
		_wipe.texture = _wipe_film.texture()
	else:
		_wipe_film = null

# The 3D picture alone: PES's 2D screens go on over the kept one, so they must not stand in it as well. The scene is still the last frame's
# and is drawn once more without what lies over it.
func _keep_picture() -> void:
	_wipe.visible = false
	var over := get_children().filter(func(node: Node) -> bool: return node is CanvasLayer and node.visible)
	for layer: CanvasLayer in over:
		layer.visible = false
	RenderingServer.force_draw(false)
	_kept.texture = ImageTexture.create_from_image(get_viewport().get_texture().get_image())
	for layer: CanvasLayer in over:
		layer.visible = true

func _show_kept_picture(amount: float, alpha: float) -> void:
	var now_s: float = (pes_match.frame_number() + alpha) * TICK_S
	if amount == 0.0 and _kept_amount == 1.0 and _wipe_film:  # a cross-fade passes what lies between; a wipe hands over to its film
		_wipe_film.rewind()
		_wipe_start_s = now_s
		_wipe.visible = true
	_kept_amount = amount
	if _wipe.visible:
		var film_s := now_s - _wipe_start_s
		_wipe.visible = film_s >= 0.0 and _wipe_film.show(int(film_s * WIPE_FILM_FPS))
		if film_s >= 0.0:
			amount = clampf(1.0 - (film_s - WIPE_COVERS_FROM / WIPE_FILM_FPS) / WIPE_GOES_S, 0.0, 1.0)
	_kept.visible = amount > 0.0
	_kept.modulate.a = amount

func _build_players() -> void:
	for i in pes_match.man_count():
		_ids.append(pes_match.man_id(i))
		_dressed.append(_dress(i))
		_add_player(i)

# Who stands in a place and in what: another match may bring the same man in another kit.
func _dress(i: int) -> Array:
	if i >= PLAYERS:
		return [pes_match.man_id(i), pes_match.official_kit()]
	return [pes_match.man_id(i), pes_match.man_kit(i), pes_match.man_number(i)]

# Another man took the place (a substitution), or a new match began.
func _replace_player(i: int) -> void:
	_ids[i] = pes_match.man_id(i)
	_dressed[i] = _dress(i)
	players[i].queue_free()
	_add_player(i)

func _add_player(i: int) -> void:
	var body := _build_official(i) if i >= PLAYERS else _build_player(i)
	if body == null:
		push_error("man %d failed to build" % _ids[i])
		body = Node3D.new()
	add_child(body)
	var skeleton: Skeleton3D = body.get_node_or_null("Skeleton")
	pes_match.rest_hands(skeleton, i > REFEREE)
	if i < players.size():
		players[i] = body
		_skeletons[i] = skeleton
	else:
		players.append(body)
		_skeletons.append(skeleton)

func _build_official(i: int) -> Node3D:
	return PesCharacterBuilder.new().build_official(library, _ids[i], pes_match.official_kit(), i != REFEREE)

# Kit, looks, number and name as PES's match holds them.
func _build_player(i: int) -> Node3D:
	var kit := int(args.get("home-kit" if i < SIDE else "away-kit", pes_match.man_kit(i)))
	var team := _ids[i] / TEAM_ID_FACTOR
	var number := pes_match.man_number(i)
	var print_name := pes_match.man_name(i)
	var keeper := pes_match.man_keeper(i)
	library.set_appearance(pes_match.man_look(i))
	var body: Node3D = PesCharacterBuilder.new().build_player(library, team, kit, _ids[i], number, print_name, keeper)
	if body == null:
		# ponytail: no face pack, neither his own nor the one his record names: PES makes this face from his edit data (Montage), which has
		# no builder yet (docs/ports/pes-port-ManDetails.md 3); a team mate's stands in for it.
		var mates := _team_faces(team)
		if not mates.is_empty():
			body = PesCharacterBuilder.new().build_player(library, team, kit, mates[i % mates.size()], number, print_name, keeper)
	return body
