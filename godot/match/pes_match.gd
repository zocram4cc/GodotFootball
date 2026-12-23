extends "res://match/match.gd"
## PES's own match: every man, his pose and the ball come from PES's code (PesMatch, apps/pes_match), and this scene draws them. Which 22
## men play comes from the match too: a PES player number is his team's number times 100 plus his own.
## Args (after `--`): --pes21-root DIR --pes-state DIR [--pes-program FILE] [--pes-image FILE] (else $PES_EXE)
## [--home-kit N --away-kit N] [--edit-save FILE] [--ball ID] [--stadium N] [--follow PLAYER_INDEX] [--camera-pose ...] as match.gd.
## ponytail: the officials are not drawn (no builder for their models yet).

const DEFAULT_PROGRAM := "res://../build/apps/pes_match"
const TEAM_ID_FACTOR := 100
const PLAYERS := 22
const SIDE := 11
const MAX_LAG_TICKS := 3  # a slower machine plays slower; it does not try to catch up

var pes_match: PesMatch
var _ids := PackedInt32Array()
var _kept: TextureRect  # the picture PES keeps on the screen while it changes the scene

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
	if not _build_ball():
		get_tree().quit(1)
		return
	_show_frame(0.0)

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
	_show_frame(_accumulator / TICK_S)

func _show_frame(alpha: float) -> void:
	for i in PLAYERS:
		if pes_match.man_id(i) != _ids[i]:
			_replace_player(i)
		players[i].visible = pes_match.man_present(i)
		players[i].global_position = pes_match.man_position(i, alpha)
		players[i].rotation.y = pes_match.man_heading(i, alpha)
		pes_match.pose(i, _skeletons[i], alpha)
	ball.global_position = pes_match.ball_position(alpha)
	_show_camera(alpha)

func _show_camera(alpha: float) -> void:
	if _fixed_pose:
		return
	if args.has("follow"):
		var p: Vector3 = players[int(args["follow"])].global_position
		_camera.look_at_from_position(p + FOLLOW_OFFSET, p + Vector3.UP * FOLLOW_TARGET_HEIGHT_M)
	else:
		pes_match.place_camera(_camera, alpha)
		_show_kept_picture(pes_match.kept_picture())

func _show_kept_picture(amount: float) -> void:
	if _kept == null:
		var layer := CanvasLayer.new()
		layer.layer = 0  # below the score and the clock
		_kept = TextureRect.new()
		_kept.set_anchors_preset(Control.PRESET_FULL_RECT)
		_kept.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		_kept.visible = false
		add_child(layer)
		layer.add_child(_kept)
	if amount > 0.0 and not _kept.visible:
		# The viewport still holds the last drawn frame, the one from before the change.
		_kept.texture = ImageTexture.create_from_image(get_viewport().get_texture().get_image())
	_kept.visible = amount > 0.0
	_kept.modulate.a = amount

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
