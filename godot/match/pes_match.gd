extends Node3D
## PES's own match: every man, his pose and the ball come from PES's code (PesMatch, apps/pes_match), and this scene draws them. Which 22
## men play comes from the match too: a PES player number is his team's number times 100 plus his own.
## Args (after `--`): --pes21-root DIR --pes-state DIR [--pes-program FILE] [--pes-image FILE] (else $PES_EXE)
##   [--home TEAM --away TEAM] two teams of the install, by PES's numbers; [--seed N] the same match again;
##   [--minutes N] [--extra-time 0|1] [--shoot-out 0|1] the match's length and what follows a draw
## [--home-kit N --away-kit N] [--edit-save FILE] [--ball ID] [--stadium N] [--follow MAN (0-24)] [--follow-scale S]
## [--camera-pose px,py,pz,fx,fy,fz,fovdeg]: pins the camera there.
## --debug: the debug overlay from the start (F3 switches it). F1: the coaches' keys. F2: the next match. Space: ends the walk-in. --next-match "FRAME HOME AWAY": orders it
## then, for tests and captures. --coach-log FILE: where the match writes the coaches' orders
## (else user://coach_orders.txt); --coach-play FILE: gives such a file's orders again.

const TICK_S := 1.0 / 54.0      # one of PES's logic frames
# ponytail: PES picks the default ball from the user's settings
# (pes-re-officials-ball.md 1); ball001, the first vanilla ball, until that is read.
const DEFAULT_BALL_ID := 1
const BALL_PACK_FORMAT := "Asset/model/ball/ball%03d/#Win/ball.fpk"
const PITCH_SURROUND_M := 120.0
# Only used when the install ships no such stadium: a mid green mean of the
# common turf map (docs/re/pes-re-pitch-grass.md 5.3).
const PITCH_SURROUND_ALBEDO := Color(0.22, 0.42, 0.18)
const FACE_DIR := "Asset/model/character/face/real/"
const FOLLOW_OFFSET := Vector3(4.0, 2.2, 6.0)  # inspection camera, metres from the followed player
const FOLLOW_TARGET_HEIGHT_M := 1.0
const DEFAULT_PROGRAM := "res://../build/apps/pes_match"
const TEAM_ID_FACTOR := 100
const FIRST_PACK_FACE := 70000  # PES's own players lie below; a pack's teams start at 701, their men at 70101
const PLAYERS := 22  # then the referee and his two assistants
const REFEREE := 22
const SIDE := 11
# PES's FieldInfo +0x00 and +0x08 (docs/ports/pes-port-MatchInfo.md, G+0x2AA8): the lines' outer edges.
const PITCH_HALF_LENGTH_M := 52.56
const PITCH_HALF_WIDTH_M := 34.06
const NO_MATCH_IN_STATE := 3  # pes_match --teams
const CURTAIN_LAYER := 80  # above PES's HUD, below our own lists
const COACH_LOG := "user://coach_orders.txt"
const MAX_LAG_TICKS := 3  # a slower machine plays slower; it does not try to catch up

var args := {}
var library: PesLibrary
var pes_match: PesMatch
var players: Array[Node3D] = []
var ball: Node3D
var _skeletons: Array[Skeleton3D] = []
var _camera: Camera3D
var _fixed_pose := false
var _accumulator := 0.0
var _nets: Array[ArrayMesh] = []  # the goal at -x first
var _stadium_parts: Array[Node3D] = []  # stadium, pitch, crowd: hidden while a scene plays in a set of its own
var _stadium_for: Array = []  # what they were built from: _surroundings()
var _scene_objects := preload("res://match/pes_scene_objects.gd").new()
var _ids := PackedInt32Array()
var _own_faces: Array[int] = []  # PES's own players, looked up when first needed
var _dressed: Array[Array] = []  # what each man was built from: _dress()
var _hud: PesMatchHud
var _next: Object  # the list for the next match; null without the install's teams
var _curtain := CanvasLayer.new()  # black until the first match stands
var _loading := false  # PES loads the ordered match and sends no pictures; the scene does not wait for one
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
	set_process(false)  # until everything stands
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
	_add_curtain()
	if _add_next_match() == NO_MATCH_IN_STATE and not args.has("home"):
		_next.open()
		var teams: Array = await _next.chosen
		args["home"] = teams[0]
		args["away"] = teams[1]
	if _next:
		_next.chosen.connect(_play_next)
	if not _start_match():
		get_tree().quit(1)
		return
	_build_players()
	add_child(_scene_objects)
	_scene_objects.setup(library)
	_camera = $Camera3D
	_set_fixed_camera()
	_build_surroundings()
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
	set_process(true)

func _add_curtain() -> void:
	var black := ColorRect.new()
	black.color = Color.BLACK
	black.set_anchors_preset(Control.PRESET_FULL_RECT)
	_curtain.layer = CURTAIN_LAYER
	_curtain.add_child(black)
	add_child(_curtain)

func _program() -> String:
	return String(args.get("pes-program", ProjectSettings.globalize_path(DEFAULT_PROGRAM)))

func _image() -> String:
	return String(args.get("pes-image", OS.get_environment("PES_EXE")))

func _add_next_match() -> int:
	var teams: Array = []
	var result := OS.execute(_program(), [args["pes-state"], _image(), "--teams"], teams)
	if result != 0 and result != NO_MATCH_IN_STATE:
		push_warning("no list of teams for the next match")
		return result
	_next = preload("res://match/hud/pes_next_match.gd").new()
	add_child(_next)
	_next.setup(teams[0])
	return result

func _play_next(home: int, away: int) -> void:
	args["home"] = home  # should the program stop, it starts over with these
	args["away"] = away
	pes_match.order("match %d %d" % [home, away])
	_loading = true

func _unhandled_key_input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key and key.pressed and not key.echo and key.physical_keycode == KEY_SPACE and pes_match:
		pes_match.order("skip")

func _team(man: int) -> int:
	return pes_match.man_id(man) / TEAM_ID_FACTOR

# The stadium, its boards and the crowd follow the match PES plays: where, whose home, in which colours.
func _surroundings() -> Array:
	return [_stadium_id(), _team(0), _team(SIDE), _crowd_colours()]

func _build_surroundings() -> void:
	if _team(0) == 0 or _team(SIDE) == 0 or _surroundings() == _stadium_for:  # 0: no match, or PES still sets its men up
		return
	_stadium_for = _surroundings()
	_curtain.visible = false
	args["home-team"] = _team(0)
	args["away-team"] = _team(SIDE)
	_loading = false
	if _next:
		_next.stand_on(_team(0), _team(SIDE))
	for part in _stadium_parts:
		remove_child(part)
		part.queue_free()
	_stadium_parts.clear()
	_nets.clear()
	var before := get_child_count()
	_build_stadium()
	preload("res://match/pes_grass.gd").new().start(self)
	_add_audience()
	for node in get_children().slice(before):
		if node is Node3D:
			_stadium_parts.append(node)
			for net in ["goal2L_net.fmdl", "goal2R_net.fmdl"]:
				for member in node.find_children("*", "Node3D", true, false):
					if str(member.get_meta("pes_member", "")).ends_with(net):  # the placement, and the model in it: one mesh
						_nets.append(member.find_children("*", "MeshInstance3D", true, false)[0].mesh)
						break
	_setup_lighting()

# What the scene hands on to the match program as it stands.
const MATCH_OPTIONS: PackedStringArray = ["home", "away", "seed", "minutes", "extra-time", "shoot-out"]

func _start_match() -> bool:
	var options := PackedStringArray()
	for option in MATCH_OPTIONS:
		if args.has(option):
			options.append_array(["--" + option, str(args[option])])
	if pes_match.start(library, _program(), args["pes-state"], _image(), options) == OK:
		return true
	push_error("PES's match did not start")
	return false

func _process(delta: float) -> void:
	if pes_match == null:
		return
	_accumulator = minf(_accumulator + delta, MAX_LAG_TICKS * TICK_S)
	while _accumulator >= TICK_S:
		if _loading and not pes_match.frame_waits():
			_accumulator = 0.0
			break
		if pes_match.step() != OK:
			# ponytail: the translated code still lacks parts of PES, and the program stops where it meets one; until it does not, the match starts over.
			push_error("PES's match ended after frame %d; starting over" % pes_match.frame_number())
			if not _start_match():
				pes_match = null
				return
		if args.has("next-match"):
			var next := String(args["next-match"]).split(" ")
			if pes_match.frame_number() >= int(next[0]):
				args.erase("next-match")
				_play_next(int(next[1]), int(next[2]))
		_accumulator -= TICK_S
		_audience_cues(_sound.logic_frame())
	_build_surroundings()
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

func _crowd_colours() -> PackedColorArray:
	var sides: Array = pes_match.hud()["sides"]
	return PackedColorArray([sides[0]["first_colour"], sides[0]["second_colour"],
			sides[1]["first_colour"], sides[1]["second_colour"]])

func _add_audience() -> void:
	_crowd = PesAudienceBuilder.new()
	var crowd: Node3D = _crowd.build(library, _stadium_id(), _crowd_colours())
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
	_show_referee_props()
	ball.global_position = pes_match.ball_position(alpha)
	ball.quaternion = pes_match.ball_rotation(alpha)
	for net in _nets.size():
		pes_match.shape_net(_nets[net], net, alpha)
	_scene_objects.expect(pes_match.take_opened_cuts())
	_scene_objects.show_frame(pes_match.scene_objects())
	for part in _stadium_parts:
		part.visible = pes_match.stadium_shown()
	ball.visible = pes_match.stadium_shown() and pes_match.ball_known()
	_show_camera(alpha)

# Card, note, pen and whistle, when PES has the referee hold them.
func _show_referee_props() -> void:
	if REFEREE >= _skeletons.size() or _skeletons[REFEREE] == null:
		return
	var held := pes_match.referee_props()
	for mesh in _skeletons[REFEREE].get_children():
		if mesh.has_meta("prop"):
			mesh.visible = held & (1 << int(mesh.get_meta("prop"))) != 0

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
	var body: Node3D = null
	if _ids[i] != 0:
		body = _build_official(i) if i >= PLAYERS else _build_player(i)
	if body == null and _ids[i] != 0:
		push_error("man %d failed to build" % _ids[i])
	if body == null:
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
		# no builder yet (docs/ports/pes-port-ManDetails.md 3); a team mate's stands in for it, else one of PES's own players'.
		var faces := _faces(str(team))
		if faces.is_empty():  # nobody in his team has one
			if _own_faces.is_empty():
				_own_faces = _faces("").filter(func(id: int) -> bool: return id < FIRST_PACK_FACE)
			faces = _own_faces
		if not faces.is_empty():
			body = PesCharacterBuilder.new().build_player(library, team, kit, faces[i % faces.size()], number, print_name, keeper)
	return body

func _set_fixed_camera() -> void:
	if not args.has("camera-pose"):
		return
	var v := PackedFloat64Array()
	for s: String in String(args["camera-pose"]).split(","):
		v.append(float(s))
	if v.size() >= 7:
		_camera.look_at_from_position(Vector3(v[0], v[1], v[2]),
				Vector3(v[0], v[1], v[2]) + Vector3(v[3], v[4], v[5]), Vector3.UP)
		_camera.fov = v[6]
		_fixed_pose = true

func _setup_lighting() -> void:
	$PesLighting.setup(library, _stadium_id(), int(args.get("weather", 0)), int(args.get("time-zone", 0)), int(args.get("season", 0)), int(args.get("hour", -1)), int(args.get("minute", 0)))

func _build_ball() -> bool:
	ball = PesModelBuilder.new().build_model(library, BALL_PACK_FORMAT % int(args.get("ball", DEFAULT_BALL_ID)), "")
	if ball == null:
		push_error("ball model missing")
		return false
	add_child(ball)
	return true

# PES's own stadium: its scene, its pitch, both goals with their nets and the
# corner flags, each model where PES's fox2 places it (pes::LoadStadiumScene).
# The builder fails only when the install has no such stadium.
func _build_stadium() -> void:
	var stadium_id := _stadium_id()
	var builder := PesModelBuilder.new()
	var stadium: Node3D = builder.build_stadium(library, stadium_id, int(args.get("weather", 0)), int(args["home-team"]))
	if stadium == null:
		push_error("stadium %d missing from this install; fallback plane drawn" % stadium_id)
		var plane := PlaneMesh.new()
		plane.size = Vector2(PITCH_SURROUND_M, PITCH_SURROUND_M)
		var grass := StandardMaterial3D.new()
		grass.albedo_color = PITCH_SURROUND_ALBEDO
		plane.material = grass
		var ground := MeshInstance3D.new()
		ground.mesh = plane
		add_child(ground)
		return
	add_child(stadium)
	builder.light_stadium(stadium, PackedByteArray())
	if builder.has_own_light(stadium):
		var light: Node = preload("res://match/pes_stadium_light.gd").new()
		stadium.add_child(light)
		light.start(stadium, stadium_id, int(args.get("time-zone", 0)) != 0, int(args.get("season", 0)), int(args.get("weather", 0)),
				[_program(), args["pes-state"], _image(), args["pes21-root"]])

# One PES face per GF slot, in folder order: real/<team><NN>.
# ponytail: squad order and shirt numbers are not read yet (PES team/squad db).
# The players' numbers beginning like this that the install has a face pack for.
func _faces(number: String) -> Array[int]:
	var faces: Array[int] = []
	for path: String in library.list(FACE_DIR + number):
		var folder := path.trim_prefix(FACE_DIR).get_slice("/", 0)  # the officials' are "referee018"
		if path.ends_with("/face.fpk") and folder.is_valid_int() and not faces.has(int(folder)):
			faces.append(int(folder))
	faces.sort()
	return faces

func _parse_args(raw: PackedStringArray) -> Dictionary:
	var out := {}
	var i := 0
	while i < raw.size():
		var key := raw[i].trim_prefix("--")
		if i + 1 < raw.size() and not raw[i + 1].begins_with("--"):
			out[key] = raw[i + 1]
			i += 2
		else:
			out[key] = true
			i += 1
	return out
