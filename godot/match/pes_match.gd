extends "res://match/match.gd"
## PES's own match: every man, his pose and the ball come from PES's code (PesMatch, apps/pes_match), and this scene draws them. Which 22
## men play comes from the match too: a PES player number is his team's number times 100 plus his own.
## Args (after `--`): --pes21-root DIR --pes-state DIR [--pes-program FILE] [--pes-image FILE] (else $PES_EXE)
## [--home-kit N --away-kit N] [--edit-save FILE] [--ball ID] [--stadium N] [--follow PLAYER_INDEX] [--camera-pose ...] as match.gd.
## ponytail: the officials are not drawn (no builder for their models yet) and neither are PES's own cameras.

const DEFAULT_PROGRAM := "res://../build/apps/pes_match"
const TEAM_ID_FACTOR := 100
const PLAYERS := 22
const SIDE := 11
# PES's FieldInfo +0x00 and +0x08 (docs/ports/pes-port-MatchInfo.md, G+0x2AA8): the lines' outer edges.
const PITCH_HALF_LENGTH_M := 52.56
const PITCH_HALF_WIDTH_M := 34.06
const MAX_LAG_TICKS := 3  # a slower machine plays slower; it does not try to catch up

var pes_match: PesMatch
var _ids := PackedInt32Array()
var _hud: PesMatchHud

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
	pes_match = PesMatch.new()
	var program := String(args.get("pes-program", ProjectSettings.globalize_path(DEFAULT_PROGRAM)))
	if pes_match.start(library, program, args["pes-state"], image) != OK:
		push_error("PES's match did not start")
		get_tree().quit(1)
		return
	args["home-team"] = pes_match.man_id(0) / TEAM_ID_FACTOR
	args["away-team"] = pes_match.man_id(SIDE) / TEAM_ID_FACTOR
	_build_players()
	_build_stadium()
	_camera = $Camera3D
	_set_fixed_camera()
	_setup_lighting()
	_broadcast = PesBroadcastCamera.new()
	if _broadcast.load(library, PITCH_HALF_WIDTH_M, PITCH_HALF_LENGTH_M) != OK or not _build_ball():
		get_tree().quit(1)
		return
	_broadcast.reset(pes_match.ball_position(1.0))
	_add_hud()
	_show_frame(0.0, 0.0)

func _process(delta: float) -> void:
	if pes_match == null:
		return
	_accumulator = minf(_accumulator + delta, MAX_LAG_TICKS * TICK_S)
	while _accumulator >= TICK_S:
		if pes_match.step() != OK:
			push_error("PES's match ended after frame %d" % pes_match.frame_number())
			pes_match = null
			return
		_accumulator -= TICK_S
	_show_frame(_accumulator / TICK_S, delta)
	if _hud:
		_hud.update(delta)

func _add_hud() -> void:
	_hud = PesMatchHud.new()
	add_child(_hud)
	if _hud.setup(library, pes_match, Vector2(PITCH_HALF_LENGTH_M, PITCH_HALF_WIDTH_M)) != OK:
		push_error("PES's HUD did not load")
		_hud.queue_free()
		_hud = null

func _show_frame(alpha: float, delta: float) -> void:
	for i in PLAYERS:
		if pes_match.man_id(i) != _ids[i]:
			_replace_player(i)
		players[i].visible = pes_match.man_present(i)
		players[i].global_position = pes_match.man_position(i, alpha)
		players[i].rotation.y = pes_match.man_heading(i, alpha)
		pes_match.pose(i, _skeletons[i], alpha)
	ball.global_position = pes_match.ball_position(alpha)
	if _fixed_pose:
		return
	if args.has("follow"):
		var p: Vector3 = players[int(args["follow"])].global_position
		_camera.look_at_from_position(p + FOLLOW_OFFSET, p + Vector3.UP * FOLLOW_TARGET_HEIGHT_M)
	else:
		_broadcast.update(_camera, ball.global_position, delta)

func _build_players() -> void:
	for i in PLAYERS:
		_ids.append(pes_match.man_id(i))
		_add_player(i)

# Another man took the place (a substitution).
func _replace_player(i: int) -> void:
	_ids[i] = pes_match.man_id(i)
	players[i].queue_free()
	_add_player(i)

func _add_player(i: int) -> void:
	var kit := int(args.get("home-kit", 0)) if i < SIDE else int(args.get("away-kit", 1))
	var team := _ids[i] / TEAM_ID_FACTOR
	var body: Node3D = PesCharacterBuilder.new().build_player(library, team, kit, _ids[i])
	if body == null:
		# ponytail: PES makes this man's face from his edit data, which has no builder yet; a team mate's stands in for it.
		var mates := _team_faces(team)
		if not mates.is_empty():
			body = PesCharacterBuilder.new().build_player(library, team, kit, mates[i % mates.size()])
	if body == null:
		push_error("player %d failed to build" % _ids[i])
		body = Node3D.new()
	add_child(body)
	var skeleton: Skeleton3D = body.get_node_or_null("Skeleton")
	pes_match.rest_hands(skeleton)
	if i < players.size():
		players[i] = body
		_skeletons[i] = skeleton
	else:
		players.append(body)
		_skeletons.append(skeleton)
