extends Node3D
## PES's own match: every man, his pose and the ball come from PES's code (PesMatch, apps/pes_match), and this scene draws them. Which 22
## men play comes from the match too: a PES player number is his team's number times 100 plus his own.
## With a state that holds no match it opens PES's menus before one (match/hud/pes_match_menu.gd), and again after each match.
## Args (after `--`): --pes21-root DIR [--pes-state DIR] (else $PES_STATE, else PES's own start makes one) [--pes-program FILE]
##   [--home TEAM --away TEAM] two teams of the install, by PES's numbers, without the menus; [--seed N] the same match again;
##   [--minutes N] [--extra-time 0|1] [--shoot-out 0|1] the match's length and what follows a draw
##   [--system FILE] the settings no option gives (docs/system-file.md); else system.conf of --edit FOLDER, else of the user's folder
##   [--home-looks ROOT] [--away-looks ROOT] that side's faces, kits, boots and gloves from a PES 2014 to 2017 install at ROOT
## [--home-kit N --away-kit N] [--stadium N] [--ball N] [--night 0|1] and the other settings of MATCH_OPTIONS [--edit-save FILE] [--follow MAN (0-24)] [--follow-scale S]
## [--camera-pose px,py,pz,fx,fy,fz,fovdeg]: pins the camera there. --still N: the match stands from its frame N on, the picture goes on (its exposure settles).
## --debug: the debug overlay from the start (F3 switches it). F1: the coaches' keys. F2: the menus for another match. Space: ends the walk-in. --next-match "FRAME HOME AWAY": orders it
## then, for tests and captures. --coach-log FILE: where the match also writes the coaches' orders; --coach-play FILE: gives such a file's orders again.
## Every match played is written to a file in user://matches, the newest 20 (docs/match-file.md). --repeat FILE: plays such a file's match again.

const TICK_S := 1.0 / 54.0      # one of PES's logic frames
const BALL_PACK_FORMAT := "Asset/model/ball/ball%03d/#Win/ball.fpk"
const PITCH_SURROUND_M := 120.0
# Only used when the install ships no such stadium: a mid green mean of the
# common turf map (docs/re/pes-re-pitch-grass.md 5.3).
const PITCH_SURROUND_ALBEDO := Color(0.22, 0.42, 0.18)
const FACE_DIR := "Asset/model/character/face/real/"
const FOLLOW_OFFSET := Vector3(4.0, 2.2, 6.0)  # inspection camera, metres from the followed player
const FOLLOW_TARGET_HEIGHT_M := 1.0
const DEFAULT_PROGRAM := "res://../build/apps/pes_match"
const OWN_PROGRAM := "res://../build/apps/pes_match_emulate"  # plays from a state PES's own start made: it holds the start's functions
const STATE := "user://pes_start"
const STATE_MAKER := "res://../tools/pes21_import/make_state.py"
const STATE_MARK := "imports.txt"  # in every state it made
const TEAM_ID_FACTOR := 100
const FIRST_PACK_FACE := 70000  # PES's own players lie below; a pack's teams start at 701, their men at 70101
const PLAYERS := 22  # then the referee and his two assistants
const REFEREE := 22
const SIDE := 11
const LOOKS_OPTIONS: PackedStringArray = ["home-looks", "away-looks"]
const FILE_OPTIONS: PackedStringArray = ["home-file", "away-file"]
const PATH_KEYS: Array[String] = ["pes21-root", "edit", "stadium-packs", "stadium-pack"]
const SYSTEM_FILE := "user://system.conf"
# PES's FieldInfo +0x00 and +0x08 (docs/ports/pes-port-MatchInfo.md, G+0x2AA8): the lines' outer edges.
const PITCH_HALF_LENGTH_M := 52.56
const PITCH_HALF_WIDTH_M := 34.06
const NO_MATCH_IN_STATE := 3  # pes_match --teams
const GLASS_LAYER := -1
const CURTAIN_LAYER := 80  # above PES's HUD, below our own lists
const MATCHES := "user://matches"  # the match files, beside system.conf
const NO_TASK := -1
const OWN_LIGHT := "OwnLight"  # the node of a stadium's precomputed light
const LOADING_PICTURES_A_SECOND := 30
# A picture takes in at most this many of PES's frames: enough for real time down to 27 pictures a second. Behind that, or when PES has
# not finished its next frame, the match runs late: the picture holds the last frame, and nothing is waited for or caught up. A film
# (--write-movie) is not watched as it is made: there each picture waits for its frames, and the same match makes the same film.
const MAX_STEPS_PER_PICTURE := 2

var args := {}
var library: PesLibrary
var system := PesSystemFile.new()
var _side_libraries: Array[PesLibrary] = [null, null]  # home's, away's: the older install an option names for that side, else null
var _models := {}  # team number: the PES version its models come from, as the team files say
var _older := {}  # a version: the library of its install, or PES 2021's when there is none
var pes_match: PesMatch
var players: Array[Node3D] = []
var ball: Node3D  # the match's ball
var _scene_balls: Array[Node3D] = []  # a scene's own, drawn as the match's is
var _ball_id := -1  # the ball it was built from
var _skeletons: Array[Skeleton3D] = []
var _camera: Camera3D
var _fixed_pose := false
var _accumulator := 0.0
var _nets: Array[ArrayMesh] = []  # the goal at -x first
@onready var _exposure: PesPostEffect = $Camera3D.compositor.compositor_effects.filter(func(effect: CompositorEffect) -> bool: return effect is PesPostEffect)[0]
var _air: Node3D  # under the camera: what falls between it and the pitch
var _glow: Node3D  # of the stadium's lamps
var _lamp_shadows: PesLampShadows  # by night
var _glass: CanvasLayer  # over the picture, below everything 2D: PES's vignette
var _stadium_parts: Array[Node3D] = []  # stadium, pitch, crowd: hidden while a scene plays in a set of its own
var _stadium_for: Array = []  # what they were built from: _surroundings()
var _scene_objects := preload("res://match/pes_scene_objects.gd").new()
var _screens: Node  # pes_screens.gd, of a stadium with screens
var _own_faces: Array[int] = []  # PES's own players, looked up when first needed
var _dressed: Array[Array] = []  # what each man was built from: _dress()
var _hud: PesMatchHud
var _hud_added := false
var _menu: Object  # PES's menus before a match; null when they cannot be shown
var _in_menu := false  # PES's match stands still meanwhile
var _filming := OS.has_feature("movie")
var _report := preload("res://match/hud/pes_match_report.gd").new()  # PES's screens at a break and after the match
var _records := preload("res://match/hud/pes_match_records.gd").new()  # PES's individual match records
var _plan := preload("res://match/hud/pes_game_plan.gd").new()
var _help := preload("res://match/hud/pes_help.gd").new()  # PES's page Help, from the pause
const StartTrouble := preload("res://match/pes_start_trouble.gd")
const PlanOffer := preload("res://match/hud/pes_plan_offer.gd")
var _offer: PlanOffer  # the plan made in the menu for the match to come
var _settings := preload("res://match/hud/pes_system_settings.gd").new()
var turf_on := true
var _break_answered := false  # PES takes some frames to go on
var _highlights := false      # PES shows them; it comes back to the break's panel
enum Replay { NONE, ASKED, SHOWN }
var _pause_replay := Replay.NONE  # the pause's Replay: the pause comes back when PES has shown it
var _order := ""  # of the menus; none when the match came from the command line, which nobody need watch
var _later_matches := 0  # ordered after the first one
var _curtain := CanvasLayer.new()  # black until the match stands
var _black := ColorRect.new()
var _loading_page := preload("res://match/hud/pes_loading_page.gd").new()  # over it
var _uncovers := false  # the match stands, and the two are going: the page first, then the black
var _black_goes_s := 0.0
var _loading := false  # PES loads the ordered match and sends no pictures; the scene does not wait for one
var _old_gone := true  # the match before it has left PES's frames
var _task := NO_TASK  # a thread builds something of what stands behind the loading page
var _sky_task := NO_TASK  # a second one works out the sky's table meanwhile
var _built: Variant  # what it built; the thread's until the task is done
var _players_pacing := []  # the vsync mode and most pictures a second to go back to after the loading page; empty outside it
var _sound := preload("res://match/audio/pes_audio.gd").new()
# PES's wipe (fade::Wipe, docs/ports/pes-port-MatchCamera.md 11). ponytail: a cup has a film of its own there; this is PES's default one.
const WIPE_FILM := "movie/fade/WEPESwipe_hd.usm"
const WIPE_FILM_FPS := 60.0
const WIPE_COVERS_FROM := 6  # the film's picture from which the kept one goes: *(*0x1437F5CF8 + 0x10) + 0x24
const BLACK_GOES_S := 0.5  # INF: by PES's pictures, 0.7 s apart
const WIPE_GOES_S := 0.5  # what a replay asks for (0x1420B2B70); ponytail: the kick-off asks for 1.0, and the frame does not say
var _kept: TextureRect  # the picture PES keeps on the screen while it changes the scene
var _kept_copy := Texture2DRD.new()
var _kept_size := Vector3.ZERO
var _kept_amount := 0.0
var _stands := {}  # node of a stand, a block of the crowd or a hoarding -> its meshes, each with how it throws shadows; none when none does
var _stands_shown := PackedInt32Array()
var _wipe: TextureRect
var _wipe_film: PesMovie
var _wipe_start_s := 0.0

func _ready() -> void:
	set_process(false)  # until everything stands
	if args.is_empty():
		args = _parse_args(OS.get_cmdline_user_args())
	_read_system_file()
	if not args.has("pes-state"):
		args["pes-state"] = OS.get_environment("PES_STATE")
	var made_here := String(args["pes-state"]).is_empty()
	if made_here:
		args["pes-state"] = ProjectSettings.globalize_path(STATE)
	var trouble := StartTrouble.of(String(args.get("pes21-root", "")), "" if made_here else String(args["pes-state"]), _program(made_here))
	if not trouble and made_here:
		trouble = await _make_state()
	if trouble:
		_tell(trouble)
		return
	library = PesLibrary.new()
	if library.open(args["pes21-root"]) != OK:
		_tell("PES 2021's data cannot be read from this folder:\n%s" % args["pes21-root"])
		return
	if args.has("edit-save") and library.load_edit_save(args["edit-save"]) != OK:
		_tell("This edit save cannot be read:\n%s" % args["edit-save"])
		return
	for side in 2:
		var root := String(args.get(LOOKS_OPTIONS[side], ""))
		if root.is_empty():
			continue
		elif side == 1 and root == String(args.get(LOOKS_OPTIONS[0], "")):
			_side_libraries[side] = _side_libraries[0]
		else:
			_side_libraries[side] = PesLibrary.new()
			if _side_libraries[side].open_older(root, library) != OK:
				_tell("This older PES cannot be read:\n%s" % root)
				return
	if args.has("repeat"):
		var told: Array = []
		if OS.execute(_program(), [args["pes-state"], _exe(), "--repeat", str(args["repeat"]), "--check"], told, true) != 0:
			var lines := String(told[0]).strip_edges().split("\n")
			_tell("The match cannot be played again:\n%s" % lines[-1])
			return
	# The program inherits them (apps/pes_match_coach.hpp).
	if args.has("coach-log"):
		OS.set_environment("PES_COACH_LOG", String(args["coach-log"]))
	if args.has("coach-play"):
		OS.set_environment("PES_COACH_PLAY", String(args["coach-play"]))
	pes_match = PesMatch.new()
	_add_curtain()
	_sound.start(self)
	add_child(_settings)
	if _settings.setup(library, self, system) != OK:
		push_error("PES's list of settings did not load")
	_settings.sounded.connect(_sound.menu_sound)
	add_child(_plan)
	if _plan.setup(library) != OK:
		push_error("PES's game plan did not load")
	_plan.layer = _plan.UPPER_LAYER
	_plan.sounded.connect(_sound.menu_sound)
	_settings.apply_all()
	add_child(_loading_page)
	if _loading_page.setup(library) != OK:
		push_error("PES's loading page did not load")
	_loading_page.gone.connect(_uncover)
	var listed := _add_menu()
	if listed != 0 and listed != NO_MATCH_IN_STATE:
		_tell(StartTrouble.told_by(_program(), args["pes-state"], _exe()))
		return
	if listed == NO_MATCH_IN_STATE and not args.has("home") and not args.has("repeat"):
		if _menu == null:
			_tell("PES 2021's menus did not load from this folder:\n%s" % args["pes21-root"])
			return
		_menu.open(0, 0)
		_take_order(await _menu.chosen)
		_report.emblem = _menu.competition_emblem()
		await RenderingServer.frame_post_draw  # black, before the start holds the picture: a menu left standing seems to lose keys
	if _menu:
		_menu.chosen.connect(_play_next)
		_menu.left.connect(_leave_menu)
	if not _start_match():
		_tell("The match program did not start:\n%s" % _program())
		return
	add_child(_scene_objects)
	_scene_objects.setup(library)  # it loads every shader, which must be done before a thread builds
	_loading_page.open()
	_pace_for_loading(true)
	await _loading_page.stands  # PES loads meanwhile
	await _build_players()
	_camera = $Camera3D
	_set_fixed_camera()
	await _build_surroundings()
	ball = Node3D.new()
	add_child(ball)
	_build_ball()
	await _add_pages()
	var overlay := preload("res://match/hud/pes_debug_overlay.gd").new()
	add_child(overlay)
	overlay.setup(pes_match, args.has("debug"), _key("key-debug", KEY_F3))
	var coach := preload("res://match/hud/pes_coach.gd").new()
	add_child(coach)
	coach.setup(pes_match, system)
	var replay_pad := preload("res://match/pes_replay_pad.gd").new()
	add_child(replay_pad)
	replay_pad.setup(pes_match, _key, _replay_is_steered)
	replay_pad.display_toggled.connect(func() -> void:
		if _hud:
			_hud.toggle_replay_bar())
	_add_kept_picture()
	_show_frame(0.0)
	set_process(true)

func set_match_camera(order: String) -> void:
	if pes_match and pes_match.frame_number() > 0:
		pes_match.order(order)

func _tell(trouble: String) -> void:
	var page := StartTrouble.new()
	add_child(page)
	page.tell(trouble)

func _name_of_team(side: int) -> String:
	return _menu.team_name(_team(side)) if _menu else pes_match.hud()["sides"][side]["team"]

# PES's pages over a match that stands still.
func _add_pages() -> void:
	await _behind_page(_set_up_pages)
	add_child(_report)
	_report.sounded.connect(_sound.menu_sound)
	_sound.highlights.song.connect(_report.show_song)
	_report.chosen.connect(_leave_report)
	_settings.left.connect(_report.come_back)
	_plan.left.connect(_report.come_back)
	add_child(_records)
	_records.sounded.connect(_sound.menu_sound)
	_records.left.connect(_report.come_back)
	add_child(_help)
	_help.sounded.connect(_sound.menu_sound)
	_help.left.connect(_report.come_back)
	_settings.apply_all()
	if _players_pacing:  # still behind the loading page: apply_all() has put the player's own pacing back
		_players_pacing = []
		_pace_for_loading(true)

func _set_up_pages() -> void:
	if _report.setup(library, pes_match, _team, _name_of_team) != OK:
		push_error("PES's pages over a match did not load")
	if _help.setup(library) != OK:
		push_error("PES's Help page did not load")
	if _records.setup(library, pes_match, _team, _name_of_team) != OK:
		push_error("PES's individual records did not load")

# Whether the loading page hides what is built, so that a thread may build it. Not in a film, whose pictures are counted.
func _page_hides() -> bool:
	return not _filming and _curtain.visible and not _uncovers

func _task_done() -> void:
	while not WorkerThreadPool.is_task_completed(_task):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_task_completion(_task)
	_task = NO_TASK

# A thread gets Godot's renderer for a texture only between the main thread's holds of it, and with vsync the main thread holds it while it waits
# for the screen: a stadium's textures then took a picture each. With fewer pictures a second the main thread sleeps between two instead, and lets go of it.
func _pace_for_loading(on: bool) -> void:
	if _filming or on != _players_pacing.is_empty():
		return
	if on:
		_players_pacing = [DisplayServer.window_get_vsync_mode(), Engine.max_fps]
		Engine.max_fps = LOADING_PICTURES_A_SECOND
	else:
		DisplayServer.window_set_vsync_mode(_players_pacing[0])
		Engine.max_fps = _players_pacing[1]
		_players_pacing = []

# Does `work` and gives what it gives. While the loading page is up a thread does it, so that the page's ball goes on turning, and the match takes
# no step until it has. One thing at a time: a group of threads that built the men hung the quit that came while they ran (branch Smoothness-wip).
# Without the page, and in a film, whose pictures are counted, it is done at once.
func _behind_page(work: Callable) -> Variant:
	if not _page_hides():
		return work.call()
	_task = WorkerThreadPool.add_task(func() -> void: _built = work.call(), false, "PES loading")
	await _task_done()
	var built: Variant = _built
	_built = null
	return built

func _add_curtain() -> void:
	_black.color = Color.BLACK
	_black.set_anchors_preset(Control.PRESET_FULL_RECT)
	_curtain.layer = CURTAIN_LAYER
	_curtain.add_child(_black)
	add_child(_curtain)

func _cover() -> void:
	_uncovers = false
	_black.modulate.a = 1.0
	_curtain.visible = true
	_loading_page.open()
	_pace_for_loading(true)

func _uncover() -> void:
	_black_goes_s = BLACK_GOES_S

func _program(own_start := false) -> String:
	own_start = own_start or FileAccess.file_exists(String(args["pes-state"]).path_join(STATE_MARK))
	var ours := OWN_PROGRAM if own_start else DEFAULT_PROGRAM
	if OS.has_feature("windows"):
		ours = ours.replace("/build/", "/build-windows/") + ".exe"
	return String(args.get("pes-program", ProjectSettings.globalize_path(ours)))

## PES's own start, which leaves the state every match begins from; at once when the last one is newer than the saves. "" or what went wrong.
func _make_state() -> String:
	var maker := OS.create_process("python" if OS.has_feature("windows") else "python3", [ProjectSettings.globalize_path(STATE_MAKER), args["pes21-root"], args["pes-state"],
			"--program", _program(true)])
	if maker < 0:
		return "PES's start needs Python 3, which was not found."
	var notice := StartTrouble.new()
	add_child(notice)
	notice.wait_for("PES 2021 starts for the first time, or your saves have changed.\nThis takes about a minute.")
	while OS.is_process_running(maker):
		await get_tree().process_frame
	notice.queue_free()
	return "" if OS.get_process_exit_code(maker) == 0 else "PES's own start failed; this file says how far it came:\n%s.log" % args["pes-state"]

func _exe() -> String:
	return String(args["pes21-root"]).path_join(StartTrouble.EXE)

func _add_menu() -> int:
	var listed: Array = []
	var asked: Array = [args["pes-state"], _exe(), "--menu"]
	for option in ["home-file", "away-file"]:
		if args.has(option):
			asked.append_array(["--" + option, str(args[option])])
	var result := OS.execute(_program(), asked, listed)
	if result != 0 and result != NO_MATCH_IN_STATE:
		return result
	_menu = preload("res://match/hud/pes_match_menu.gd").new()
	_menu.sides = _plan.sides
	_menu.sides_left.connect(_report.come_back)
	add_child(_menu)
	_menu.sounded.connect(_sound.menu_sound)
	_menu.visibility_changed.connect(func() -> void: _sound.menu_music(_menu.visible and not _menu.sides_alone))
	_menu.system_asked.connect(_settings.open)  # its camera button asks for that page alone
	_menu.plan_asked.connect(_offer_plan)
	_plan.left.connect(_menu.come_back)
	_settings.left.connect(_menu.come_back)
	var err: Error = _menu.setup(library, listed[0], system, _kept_choices(), _stadium_packs())
	if err != OK:
		push_error("PES's menus did not load: %s" % error_string(err))
		_menu.queue_free()
		_menu = null
	return result

# The game plan before the match: PES's own of these teams, or what was made of it a moment ago.
func _offer_plan() -> void:
	var teams := _menu.teams() as Array[int]
	var rolled: int = randi() if _offer == null or _offer.teams != teams else _offer.condition_seed
	var run: PackedStringArray = PackedStringArray([args["pes-state"], _exe(), args["pes21-root"], "--plan", "--home", str(teams[0]), "--away", str(teams[1]),
			"--condition-seed", str(rolled)])
	if args.has("freehand"):  # system.conf or the command line; the menu's row comes after and counts
		run.append_array(["--freehand", str(args["freehand"])])
	run.append_array(_menu.plan_options())
	if args.has("edit"):
		run.append_array(["--edit", str(args["edit"])])
	if _offer == null or _offer.teams != teams or _offer.run != run:
		var plans := func(orders: Array[String]) -> Array:
			var words := run.duplicate()
			for order: String in orders:
				words.append_array(["--order", order])
			return PesMatch.plans(_program(), words)
		var orders: Array[String] = _offer.orders if _offer and _offer.teams == teams else ([] as Array[String])
		var sides: Array = plans.call(orders)
		if sides.is_empty():
			push_error("the match program gives no plans")
			_menu.come_back()
			return
		_offer = PlanOffer.new(teams.duplicate(), sides, _menu.kit_colours(), plans)
		_offer.orders = orders
		_offer.run = run
		_offer.condition_seed = rolled
	_plan.look_at(_offer, func(side: int) -> int: return teams[side], func(side: int) -> String: return _menu.team_name(teams[side]))
	_plan.open(0)

# After "match": they count from its kick-off.
func _give_planned_orders() -> void:
	if _offer and _offer.teams == ([int(args["home"]), int(args["away"])] as Array[int]):
		for order in _offer.orders:
			pes_match.order(order)
	_offer = null

# "match HOME AWAY NAME VALUE ...": the next start of the program gets them.
func _take_order(order: String) -> void:
	_order = order
	var words := order.split(" ")
	args["home"] = words[1]
	args["away"] = words[2]
	args.erase("stadium-pack")
	for i in range(3, words.size() - 1, 2):
		args[words[i]] = words[i + 1].uri_decode()
	args.erase("condition-seed")
	if _offer and _offer.teams == ([int(words[1]), int(words[2])] as Array[int]):
		args["condition-seed"] = str(_offer.condition_seed)  # the men as the game plan showed them

# Every match is the first of its program's run, so that its match file repeats it (docs/match-file.md). The loading page hides the start.
func _play_next(order: String) -> void:
	_report.emblem = _menu.competition_emblem() if _menu else ""
	_take_order(order)
	args.erase("repeat")
	_later_matches += 1
	_loading = true
	_old_gone = false
	_cover()
	_stadium_for = []  # it is built anew, and lit: the menus' men have a light of their own
	if not _start_match():
		pes_match = null
		_tell("The match program did not start:\n%s" % _program())
		return
	_run_match(true)

# seen: its picture stays while it stands still.
func _run_match(on: bool, seen := false) -> void:
	_in_menu = not on
	get_viewport().disable_3d = not on and not seen
	_sound.pause(not on)
	if _hud:
		_hud.visible = on

func _open_menu() -> void:
	_run_match(false)
	_menu.open(_team(0), _team(1), not pes_match.over())

# The menus open over play only: in a scene or a replay the button skips it, as in PES.
func _open_pause() -> void:
	if not pes_match.play_camera():
		pes_match.order("skip")
		return
	_run_match(false, true)
	_report.has_sides = _menu != null
	_report.open(_report.Kind.PAUSE)

func _leave_report(what: int) -> void:
	match what:
		_report.What.SYSTEM: _settings.open()
		_report.What.CAMERA: _settings.open(_settings.CAMERA_PAGE)
		_report.What.SIDES: _menu.open_sides()
		_report.What.RECORDS: _records.open()
		_report.What.HELP: _help.open(int(_settings.camera_order().get_slice(" ", 1)))
		_report.What.HIGHLIGHTS:
			_highlights = true
			_break_answered = true
			_run_match(true)
			pes_match.order("highlights")
			_report.watch_highlights()
			_sound.highlights.play(true)
		_report.What.NEXT_HIGHLIGHT:
			pes_match.order("highlights next")
		_report.What.END_HIGHLIGHTS:
			pes_match.order("highlights end")
			_sound.highlights.play(false)
			_report.close()
		_report.What.REPLAY:
			_report.close()
			_run_match(true)
			pes_match.order("replay")
			_pause_replay = Replay.ASKED
		_report.What.GAME_PLAN:
			_plan.look_at(pes_match, _team, _name_of_team)
			_plan.open(0)
		_report.What.GO_ON:
			if _in_menu:
				_run_match(true)
			else:
				pes_match.order("continue")
				_break_answered = true
			_report.close()
		_report.What.REMATCH:
			_report.close()
			_play_next(_order if _order else "match %d %d" % [_team(0), _team(1)])
		_:
			_report.close()
			_run_match(false)
			_menu.open(_team(0), _team(1))

func _leave_menu() -> void:
	_run_match(true)
	_setup_lighting()

# The pause comes back behind PES's replay of the play. A scene that begins before the replay does takes its place.
func _return_from_replay() -> void:
	if pes_match.replays():
		_pause_replay = Replay.SHOWN
	elif _pause_replay == Replay.SHOWN:
		_pause_replay = Replay.NONE
		_open_pause()
	elif not pes_match.play_camera():
		_pause_replay = Replay.NONE

# In a goal's replay, and in the pause's, the controller and PES's keys are PES's (pes_replay_pad.gd).
func _replay_is_steered() -> bool:
	return pes_match != null and pes_match.replays() and not (_in_menu or _loading or _highlights or _report.is_up())

# A controller's button for a cutscene's end, and the one for the pause.
func _unhandled_input(event: InputEvent) -> void:
	if event is not InputEventJoypadButton or not event.pressed or pes_match == null or _in_menu or _loading or _still_building() or _report.is_up():
		return
	if event.button_index == JOY_BUTTON_A:
		pes_match.order("skip")
	elif event.button_index == JOY_BUTTON_START and _team(0) != 0:
		_open_pause()

func _unhandled_key_input(event: InputEvent) -> void:
	var key := event as InputEventKey
	if key == null or not key.pressed or key.echo or pes_match == null:
		return
	if key.physical_keycode == _key("key-skip", KEY_SPACE):
		pes_match.order("skip")
	elif _in_menu or _loading or _still_building() or _report.is_up():
		return
	elif key.physical_keycode == _key("key-pause", KEY_ESCAPE) and _team(0) != 0:
		_open_pause()
	elif key.physical_keycode == _key("key-menu", KEY_F2) and _menu and pes_match.play_camera():
		_open_menu()

# Whether pages and parts of the match scene are still missing: nothing may open over it.
func _still_building() -> bool:
	return _task != NO_TASK or not is_processing()

# system.conf: --system FILE, else beside the teams of --edit FOLDER, else in the user's own folder. What no option gives is taken
# from it (option, then file, then PES's own).
func _read_system_file() -> void:
	var path := String(args.get("system", ""))
	if path.is_empty():
		var folder := String(args.get("edit", ""))
		path = folder.path_join("system.conf") if not folder.is_empty() else ProjectSettings.globalize_path(SYSTEM_FILE)
	if system.open(path) != OK:
		push_warning("%s cannot be read or made; the defaults count" % path)
		return
	for line in system.problems():
		push_warning("%s, %s" % [path, line])
	for key in MATCH_OPTIONS + PackedStringArray(PATH_KEYS):
		var said := system.value(key)
		if not args.has(key) and not said.is_empty():
			args[key] = said
	for option in ["edit"] + Array(FILE_OPTIONS):  # a single file goes before the folder
		if args.has(option):
			_models.merge(system.team_models(args[option]), true)

# Whose models a man of this side and team wears: the install an option names, else the one of the version his team's file says.
func _looks_library(side: int, team: int) -> PesLibrary:
	if _side_libraries[side] != null:
		return _side_libraries[side]
	var version: int = _models.get(team, 21)
	if version == 21:
		return library
	if not _older.has(version):
		_older[version] = library
		var root := system.value("pes%d-root" % version)
		var older := PesLibrary.new()
		if root.is_empty():
			push_warning("no folder of PES 20%d under 'paths' in system.conf; its teams are drawn from PES 2021" % version)
		elif older.open_older(root, library) != OK:
			push_warning("PES 20%d cannot be read from %s; its teams are drawn from PES 2021" % [version, root])
		else:
			_older[version] = older
	return _older[version]

func _key(name: String, otherwise: Key) -> Key:
	var said := system.value(name)
	return otherwise if said.is_empty() else OS.find_keycode_from_string(said)

# What the file says of the match menu's rows.
func _kept_choices() -> Dictionary:
	var kept := {}
	for key in MATCH_OPTIONS:
		var said := system.value(key)
		if not said.is_empty():
			kept[key] = int(said)
	kept["stadium-pack"] = system.value("stadium-pack")
	return kept

# --- what the player's settings are for (pes_system_settings.gd)

func set_volume(categories: Array, level: float) -> void:
	_sound.set_volume(categories, level)

func show_hud_parts(parts: Array, on: bool) -> void:
	for part: String in parts if _hud else []:
		if on:
			_hud.hidden.erase(part)
		else:
			_hud.hidden[part] = true

func show_obscurance(on: bool) -> void:
	for effect: CompositorEffect in $Camera3D.compositor.compositor_effects:
		if effect is PesSsaoEffect:
			effect.enabled = on

func show_shadows(_on: bool) -> void:
	if _stadium_for:
		_setup_lighting()

func show_turf(on: bool) -> void:
	turf_on = on

func _team(side: int) -> int:
	return pes_match.man_id(side * SIDE) / TEAM_ID_FACTOR

# The stadium, its boards and the crowd follow the match PES plays: where, whose home, in which colours.
func _surroundings() -> Array:
	return [_stadium_id(), pes_match.night(), pes_match.weather(), pes_match.season(), _team(0), _team(1), _crowd_kits()]

func _build_surroundings() -> void:
	if _team(0) == 0 or _team(1) == 0:  # no match, or PES still sets its men up
		_old_gone = true
		return
	if not _old_gone or _surroundings() == _stadium_for:
		return
	_stadium_for = _surroundings()
	args["home-team"] = _team(0)
	args["away-team"] = _team(1)
	for part in _stadium_parts:
		remove_child(part)
		part.queue_free()
	_stadium_parts.clear()
	_nets.clear()
	_crowd = null
	_staff = null
	if _page_hides():  # most of what lighting the stadium takes, and it needs nothing of the stadium or the renderer
		_sky_task = WorkerThreadPool.add_task($PesLighting.prepare.bind(library, _stadium_id(), pes_match.weather()), false, "PES sky")
	var before := get_children()  # not their number: what is queued to be freed goes while a thread builds
	await _build_stadium()
	preload("res://match/pes_grass.gd").new().start(self)
	await _add_audience()
	await _add_staff()
	for node in get_children().filter(func(child: Node) -> bool: return child not in before):
		if node is Node3D:
			_stadium_parts.append(node)
			for net in ["goal2L_net.fmdl", "goal2R_net.fmdl"]:
				for member in node.find_children("*", "Node3D", true, false):
					if str(member.get_meta("pes_member", "")).ends_with(net):  # the placement, and the model in it: one mesh
						_nets.append(member.find_children("*", "MeshInstance3D", true, false)[0].mesh)
						break
	_find_stands()
	if _sky_task != NO_TASK:
		_task = _sky_task
		_sky_task = NO_TASK
		await _task_done()
	_setup_lighting()
	_add_weather()
	_loading = false

func _add_weather() -> void:
	if _air:
		_air.queue_free()
		_glow.queue_free()
		_glass.queue_free()
	_air = Node3D.new()
	_glass = CanvasLayer.new()
	_glass.layer = GLASS_LAYER
	_camera.add_child(_air)
	add_child(_glass)
	_glow = Node3D.new()
	add_child(_glow)
	var placed: Array = PesEffects.placement(library, _stadium_id(), pes_match.weather(), pes_match.night()).get("placed", [])
	if _pack.get("old_number", 0):  # its floodlights are not where those of the stadium are that it stands in for
		placed = placed.filter(func(effect: Dictionary) -> bool: return not effect.has("lamps"))
	preload("res://effects/effect_entries.gd").build_entries(_air, _glass, library, placed)
	var sun: Node3D = $PesLighting.get_node_or_null("Sun") if pes_match.night() == 0 and pes_match.weather() == 0 else null
	preload("res://effects/lamp_glow.gd").build(_glow, library, placed, _stadium_id(), sun.global_basis.z if sun else Vector3.ZERO)

# What the scene hands on to the match program as it stands.
const MATCH_OPTIONS: PackedStringArray = ["home", "away", "seed", "minutes", "extra-time", "shoot-out", "stadium", "ball", "night", "weather", "season",
		"grass", "pitch", "level", "injuries", "all-styles", "freehand", "substitutions", "extra-substitutions", "home-condition", "away-condition", "referee", "assistant-1", "assistant-2", "home-kit", "away-kit",
		"condition-seed", "edit", "home-file", "away-file", "entrance-scene", "entrance-cup", "entrance-stage", "ending-scene", "ending-cup", "ending-stage"]

# The player's own stadiums.
func _stadium_packs() -> Array:
	var folder := String(args.get("stadium-packs", ""))
	if folder.is_empty() and args.has("edit"):
		folder = String(args["edit"]).path_join("stadiums")
	return library.stadium_packs(folder) if not folder.is_empty() else []

var _pack := {}  # the one of them that is played in

func _lay_stadium() -> void:
	_pack = {}
	var name := String(args.get("stadium-pack", "")) if not args.has("repeat") else ""  # a match file says PES's number alone
	if not name.is_empty():
		var found := _stadium_packs().filter(func(pack: Dictionary) -> bool: return pack["name"] == name)
		if found.is_empty():
			push_warning("no stadium pack named '%s'; PES's own stadium stands" % name)
		else:
			_pack = found[0]
			args["stadium"] = str(_pack["slot"])
	if library.lay_stadium(_pack) != OK:
		_pack = {}
	if _hud:
		_hud.name_stadium(_pack.get("name", ""))

func _start_match() -> bool:
	_lay_stadium()
	var options := PackedStringArray()
	if args.has("repeat"):  # everything comes from the file
		options = ["--repeat", str(args["repeat"])]
	else:
		for option in MATCH_OPTIONS:
			if args.has(option):  # a given seed: the next match takes the next one, or a rematch would be the same match
				options.append_array(["--" + option, str(int(args[option]) + _later_matches if option == "seed" else args[option])])
		if not _filming:  # a film is nobody's match
			options.append_array(["--record", ProjectSettings.globalize_path(MATCHES)])
	if pes_match.start(library, _program(), args["pes-state"], _exe(), options) != OK:
		push_error("PES's match did not start")
		return false
	if not args.has("repeat"):  # a repeat has the file's orders
		pes_match.order(_settings.camera_order())
		if not _filming:  # in a film nobody goes on from a break
			pes_match.order("breaks wait")
		if _order:
			_give_planned_orders()
	return true

func _process(delta: float) -> void:
	if pes_match == null or _in_menu:
		return
	_accumulator += delta
	if _task != NO_TASK:
		return
	for taken in MAX_STEPS_PER_PICTURE:
		if args.has("still") and pes_match.frame_number() >= int(args["still"]):
			break
		if _accumulator < TICK_S or not pes_match.frame_waits() and (_loading or not _filming):
			break
		if pes_match.step() != OK:
			if pes_match.frame_number() == 0:
				pes_match = null
				_tell("The match program ended before its first picture; the terminal says why.")
				return
			# ponytail: the translated code still lacks parts of PES, and the program stops where it meets one; until it does not, the match starts over.
			push_error("PES's match ended after frame %d; starting over" % pes_match.frame_number())
			if not _start_match():
				pes_match = null
				return
		if args.has("next-match"):
			var next := String(args["next-match"]).split(" ")
			if pes_match.frame_number() >= int(next[0]):
				args.erase("next-match")
				_play_next("match %s %s" % [next[1], next[2]])
		_accumulator -= TICK_S
		_audience_cues(_sound.logic_frame())
	_accumulator = minf(_accumulator, TICK_S)  # what is left over is not caught up: the match runs late by it
	if not _hud_added and pes_match.frame_number() > 0:  # the first frame names the scoreboard's licence
		_add_hud()
		if _task != NO_TASK:
			return
	if _curtain.visible and not _uncovers and not _stadium_for.is_empty() and _men_stand():
		_uncovers = true
		_loading_page.close()
		_pace_for_loading(false)
	if _black_goes_s > 0.0:
		_black_goes_s -= delta
		_black.modulate.a = maxf(_black_goes_s / BLACK_GOES_S, 0.0)
		_curtain.visible = _black_goes_s > 0.0
		_uncovers = _curtain.visible
	var waits: bool = (pes_match.at_break() or pes_match.over()) and not _loading
	_break_answered = _break_answered and waits
	if _highlights:
		if waits and not _break_answered:  # PES is back at the break
			_highlights = false
			_sound.highlights.play(false)
			_report.open(_report.Kind.RESULT if pes_match.over() else _report.Kind.BREAK, false)
	elif waits != (_report.is_up() or _break_answered):
		if waits:
			_report.open(_report.Kind.RESULT if pes_match.over() else _report.Kind.BREAK)
		else:
			_report.close()
	_build_surroundings()
	if _task != NO_TASK:
		return
	_build_ball()
	_show_frame(_accumulator / TICK_S)
	_update_audience(delta)
	if _hud:
		_hud.update(delta, _accumulator / TICK_S)
	if _pause_replay != Replay.NONE:  # behind the picture, so the pause stands over the match and not over the replay
		_return_from_replay()

func _stadium_id() -> int:
	return pes_match.stadium()

# The stewards, coaches, cameramen and their things round the pitch; a stadium without the packs has none.
var _staff: PesStaff

func _add_staff() -> void:
	_staff = await _behind_page(_build_staff.bind(_stadium_id(), pes_match.banner_teams(), pes_match.banner_colours(), pes_match.banner_slogans()))
	if _staff == null:
		return
	print("staff: %d placed" % _staff.get_meta("placed"))
	print("banners: %d walls" % _staff.get_meta("banners", 0))
	add_child(_staff)

func _build_staff(stadium_id: int, teams: PackedInt32Array, colours: PackedColorArray, slogans: PackedInt32Array) -> PesStaff:
	var staff := PesStaff.new()
	if not staff.build(library, stadium_id):
		staff.free()
		return null
	staff.add_banners(library, stadium_id, teams, colours, slogans)
	return staff

# PES's crowd on the stadium's seats; its colours are the two kits', and PES's goal gets both sides reacting.
var _crowd: PesAudienceBuilder
var _crowd_clock := 0.0

# The kits whose shirts the supporters wear: home team and kit, away team and kit.
func _crowd_kits() -> PackedInt32Array:
	return PackedInt32Array([_team(0), pes_match.man_kit(0), _team(1), pes_match.man_kit(SIDE)])

func _add_audience() -> void:
	var builder := PesAudienceBuilder.new()
	var crowd: Node3D = await _behind_page(builder.build.bind(library, _stadium_id(), pes_match.season(), pes_match.weather(), _crowd_kits()))
	if crowd == null:
		push_warning("no PES crowd for stadium %d" % _stadium_id())
		return
	_crowd = builder
	print("crowd: %d people" % crowd.get_meta("people"))
	add_child(crowd)

func _update_audience(delta: float) -> void:
	_crowd_clock += delta  # the staff's clock too
	if _crowd != null:
		_crowd.view(_camera.get_camera_projection()[0][0])
		_crowd.update(_crowd_clock)

# The sound cues of one logic frame: PES's crowd animation is set off by the same names.
func _audience_cues(cues: PackedStringArray) -> void:
	if _crowd == null:
		return
	for cue in cues:
		_crowd.cue(cue)

func _add_hud() -> void:
	_hud_added = true
	_hud = await _behind_page(_build_hud)
	_hud.name_stadium(_pack.get("name", ""))
	if _hud:
		add_child(_hud)

func _build_hud() -> PesMatchHud:
	var hud := PesMatchHud.new()
	if hud.setup(library, pes_match, Vector2(PITCH_HALF_LENGTH_M, PITCH_HALF_WIDTH_M)) != OK:
		push_error("PES's HUD did not load")
		hud.free()
		return null
	return hud

func _show_frame(alpha: float) -> void:
	if _on_pes_camera() and pes_match.kept_picture() > 0.0 and _kept_amount == 0.0:
		_keep_picture()  # before anything moves: it is the last frame's
	_dress_men()
	for i in pes_match.man_count():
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
	_scene_objects.show_frame(pes_match, alpha)
	for part in _stadium_parts:
		part.visible = pes_match.stadium_shown()
	_show_stands()
	if _staff:
		_staff.update(_crowd_clock, ball.global_position, pes_match.scene_hidden())
	ball.visible = pes_match.stadium_shown() and pes_match.ball_known() and pes_match.ball_shown()
	_show_scene_balls(alpha)
	_show_camera(alpha)
	if is_instance_valid(_screens):
		_screens.update(pes_match.screens(), [_team(0), _team(1)] as Array[int])
	if _lamp_shadows:
		_lamp_shadows.update(_skeletons, _camera)
	_exposure.in_scene = pes_match.scene_exposure()
	if _air:
		_air.visible = pes_match.stadium_shown()
		# PES hides the lamps' light with the parts of the stands the camera has no use for (effect_config.xml's floor and dir, the mask 0x141A2AFD0 takes).
		# ponytail: who works that mask out is not read. PES's captures say: every light in the walk-in, none before the match's own camera.
		_glow.visible = _air.visible and not pes_match.play_camera()
		_air.global_basis = Basis(Vector3.UP, _camera.global_rotation.y)  # rain falls down, however the camera looks

# The stands, the crowd on them and the hoardings PES draws for its camera: not the near side in play. What it leaves out still throws its shadow.
func _show_stands() -> void:
	var now: PackedInt32Array = pes_match.stands()
	if now == _stands_shown:
		return
	_stands_shown = now
	for stand: Node3D in _stands:
		var shown: bool = pes_match.stand_shown(stand.get_meta("pes_stand"))
		if _stands[stand].is_empty():
			stand.visible = shown
			continue
		for mesh: GeometryInstance3D in _stands[stand]:
			var casts: GeometryInstance3D.ShadowCastingSetting = _stands[stand][mesh]
			var for_shadow: bool = casts != GeometryInstance3D.SHADOW_CASTING_SETTING_OFF and pes_match.hidden_stands_cast()
			mesh.visible = shown or for_shadow
			mesh.cast_shadow = casts if shown else GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY

# Every part with a side of the pitch, and its meshes with how they throw shadows.
func _find_stands() -> void:
	_stands.clear()
	_stands_shown = PackedInt32Array()
	for part in _stadium_parts:
		for stand: Node3D in part.find_children("*", "Node3D", true, false):
			if not stand.has_meta("pes_stand"):
				continue
			var meshes := {}
			for mesh: GeometryInstance3D in stand.find_children("*", "GeometryInstance3D", true, false) + ([stand] if stand is GeometryInstance3D else []):
				meshes[mesh] = mesh.cast_shadow
			var casts := func(kind: GeometryInstance3D.ShadowCastingSetting) -> bool: return kind != GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			_stands[stand] = meshes if meshes.values().any(casts) else {}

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
	_kept.material = ShaderMaterial.new()
	_kept.material.shader = preload("res://shaders/pes_kept_picture.gdshader")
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
# and is drawn once more without what lies over it. The graphics card copies it: reading it back held the picture up for 40 ms.
func _keep_picture() -> void:
	_wipe.visible = false
	var over := get_children().filter(func(node: Node) -> bool: return node is CanvasLayer and node.visible)
	for layer: CanvasLayer in over:
		layer.visible = false
	RenderingServer.force_draw(false)
	var device := RenderingServer.get_rendering_device()
	var view := RenderingServer.texture_get_rd_texture(get_viewport().get_texture().get_rid())
	var format := device.texture_get_format(view)
	var size := Vector3(format.width, format.height, 1)
	if _kept_size != size:
		_free_kept()
		format.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT
		_kept_copy.texture_rd_rid = device.texture_create(format, RDTextureView.new())
		_kept_size = size
	device.texture_copy(view, _kept_copy.texture_rd_rid, Vector3.ZERO, Vector3.ZERO, size, 0, 0, 0, 0)
	_kept.texture = _kept_copy
	for layer: CanvasLayer in over:
		layer.visible = true

func _free_kept() -> void:
	var rid := _kept_copy.texture_rd_rid
	if rid.is_valid():
		_kept.texture = null
		_kept_copy.texture_rd_rid = RID()
		RenderingServer.get_rendering_device().free_rid(rid)
		_kept_size = Vector3.ZERO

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
		if not _wipe.visible:
			_wipe_film.rewind()  # so that the next wipe finds its first pictures decoded
		if film_s >= 0.0:
			amount = clampf(1.0 - (film_s - WIPE_COVERS_FROM / WIPE_FILM_FPS) / WIPE_GOES_S, 0.0, 1.0)
	_kept.visible = amount > 0.0
	_kept.material.set_shader_parameter("cover", amount)

func _build_players() -> void:
	for i in pes_match.man_count():
		var place := Node3D.new()
		add_child(place)
		players.append(place)
		_skeletons.append(null)
		_dressed.append([])
	await _dress_men()

# Who stands in a place and in what: another match may bring the same man in another kit.
func _dress(i: int) -> Array:
	if i >= PLAYERS:
		return [pes_match.man_id(i), pes_match.official_kit()]
	return [pes_match.man_id(i), pes_match.man_kit(i), pes_match.man_number(i), pes_match.man_captain(i)]

# Every man PES names stands as he is: what the curtain waits for.
func _men_stand() -> bool:
	for i in PLAYERS:
		if pes_match.man_id(i) == 0 or _dress(i) != _dressed[i]:
			return false
	return true

# Another man took a place (a substitution), or a new match began.
# While the loading page is up, those PES has named are built behind it, one after the other in one task.
# ponytail: else built in the picture that needs him, 0.15-0.5 s: a substitution in a match stops the picture that long.
func _dress_men() -> void:
	var men := range(pes_match.man_count()).filter(  # 0: PES has nobody there now, as while it sets a new match's men up
			func(i: int) -> bool: return pes_match.man_id(i) != 0 and _dress(i) != _dressed[i])
	if men.is_empty():
		return
	if _filming and _curtain.visible and not _uncovers:
		men = men.slice(0, 1)  # a film's pictures are counted: one man a picture, as ever
	var dresses := men.map(_dress)
	var bodies: Array = await _behind_page(_build_men.bind(men))
	for k in men.size():
		_stand_man(men[k], bodies[k], dresses[k])

func _build_men(men: Array) -> Array:
	return men.map(func(i: int) -> Node3D: return _build_official(i) if i >= PLAYERS else _build_player(i))

func _stand_man(i: int, body: Node3D, dress: Array) -> void:
	if body == null:
		push_error("man %d failed to build" % pes_match.man_id(i))
		body = Node3D.new()
	players[i].queue_free()
	add_child(body)
	players[i] = body
	_skeletons[i] = body.get_node_or_null("Skeleton")
	pes_match.rest_hands(_skeletons[i], i > REFEREE)
	_dressed[i] = dress

func _build_official(i: int) -> Node3D:
	return PesCharacterBuilder.new().build_official(library, pes_match.man_id(i), pes_match.official_kit(), i != REFEREE)

# Kit, looks, number and name as PES's match holds them.
func _build_player(i: int) -> Node3D:
	var kit := pes_match.man_kit(i)
	var id := pes_match.man_id(i)
	var team := id / TEAM_ID_FACTOR
	var number := pes_match.man_number(i)
	var print_name := pes_match.man_name(i)
	var keeper := pes_match.man_keeper(i)
	var captain := pes_match.man_captain(i)
	var side_library := _looks_library(i / SIDE, team)
	side_library.set_appearance(pes_match.man_look(i))
	var body: Node3D = PesCharacterBuilder.new().build_player(side_library, team, kit, id, number, print_name, keeper, -1, captain)
	if body == null and side_library == library:
		# ponytail: no face pack and no hair PES's rule names for his record (docs/re/pes-re-face.md 8): another man's face
		# stands in for his.
		if _own_faces.is_empty():
			_own_faces = _faces("").filter(func(id: int) -> bool: return id < FIRST_PACK_FACE)
		if not _own_faces.is_empty():
			body = PesCharacterBuilder.new().build_player(library, team, kit, id, number, print_name, keeper, _own_faces[id % _own_faces.size()], captain)
	return body

func _exit_tree() -> void:
	for task: int in [_sky_task, _task]:  # left or quit while it still builds
		if task != NO_TASK:
			preload("res://match/pes_scene_objects.gd").wait_for(task)
	if _task != NO_TASK:
		for built: Variant in _built if _built is Array else [_built]:  # the men come together
			if built is Node:
				built.free()
	for page: Node in [_report, _records]:  # set up by a thread, or not at all, and not yet in the tree
		if not page.is_inside_tree():
			page.free()
	_free_kept()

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
	$PesLighting.setup(library, _stadium_id(), pes_match.weather(), pes_match.night(), pes_match.season(), int(args.get("hour", -1)), int(args.get("minute", 0)))
	if not _settings.on("shadows"):
		for light: Light3D in $PesLighting.find_children("*", "Light3D", true, false):
			light.shadow_enabled = false
	if _lamp_shadows:
		_lamp_shadows.free()
		_lamp_shadows = null
	if pes_match.night() and _settings.on("shadows"):
		_lamp_shadows = PesLampShadows.new()
		add_child(_lamp_shadows)
		_lamp_shadows.start(library)

# The match's own ball; another match may bring another.
func _build_ball() -> void:
	var id := pes_match.ball_id()
	if id < 0 or id == _ball_id or pes_match.frame_number() == 0:
		return
	_ball_id = id
	var model: Node3D = PesModelBuilder.new().build_model(library, BALL_PACK_FORMAT % id, "")
	if model == null:
		push_error("the install has no model of ball %d" % id)
		return
	for old in ball.get_children():
		old.queue_free()
	ball.add_child(model)
	for extra in _scene_balls:  # of the old ball
		extra.queue_free()
	_scene_balls.clear()

# A scene's own balls (in a scorer's hands, on the spot, at a kicker's foot), where PES draws them. They are the match's ball to look at.
func _show_scene_balls(alpha: float) -> void:
	var places: Array = pes_match.scene_balls(alpha)
	while _scene_balls.size() < places.size():
		var another: Node3D = ball.duplicate()
		add_child(another)
		_scene_balls.append(another)
	for i in _scene_balls.size():
		_scene_balls[i].visible = i < places.size()
		if i < places.size():
			_scene_balls[i].transform = places[i]

# PES's own stadium: its scene, its pitch, both goals with their nets and the
# corner flags, each model where PES's fox2 places it (pes::LoadStadiumScene).
# The builder fails only when the install has no such stadium.
func _build_stadium() -> void:
	var stadium_id := _stadium_id()
	var builder := PesModelBuilder.new()
	var stadium: Node3D = await _behind_page(_load_stadium.bind(builder, stadium_id, pes_match.weather(), pes_match.night() != 0, pes_match.season()))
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
	_exposure.shows_on_screens = false
	_screens = null
	if stadium.has_meta("pes_screens"):
		_screens = preload("res://match/pes_screens.gd").new()
		stadium.add_child(_screens)
		_screens.setup(library, stadium_id, stadium.get_meta("pes_screens"), _exposure)
	var light := stadium.get_node_or_null(OWN_LIGHT)
	if light:
		light.work_out([_program(), args["pes-state"], _exe(), args["pes21-root"]])

# The stadium with its light, not yet in the tree.
func _load_stadium(builder: PesModelBuilder, stadium_id: int, weather: int, night: bool, season: int) -> Node3D:
	var stadium: Node3D = builder.build_stadium(library, stadium_id, weather, night, int(args["home-team"]))
	if stadium == null:
		return null
	builder.light_stadium(stadium, PackedByteArray())  # the open sky, until the stadium's own light is there
	if builder.has_own_light(stadium):
		var light: Node = preload("res://match/pes_stadium_light.gd").new()
		light.name = OWN_LIGHT
		stadium.add_child(light)
		light.read(stadium, stadium_id, night, season, weather, _pack)
	return stadium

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
