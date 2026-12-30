extends Node
## The two men PES shows beside its match menu and on its strips page: one of each side's ten outfield men (0x140C542A0), in the chosen strip, in PES's
## own menu poses, before its own cameras, under the light it has for them (docs/re/pes-re-prematch-menu.md 6).

const MOTION := "common/demo/anime/FoxAnim/Interface/%s.gani"
# By side. The match menu has six poses, each with a camera of its own; the strips page has one.
const POSES: Array[String] = ["match_home%02d", "match_away%02d"]
const FIRST_POSE := 6
const POSE_COUNT := 6
const CAMERAS: Array[int] = [2, 8]
const STRIP_POSES: Array[String] = ["uniselect_home_02", "uniselect_away_02"]
const STRIP_CAMERAS: Array[int] = [18, 19]
const CAMERA_TABLE := 0x142C6D5C4  # a row: the view's angle in degrees, 0, the eye, what it looks at, 0
const CAMERA_WORDS := 9
const FILM_ASPECT := 16.0 / 9.0  # the angle lies across a picture of this shape, whatever shape the man's has (0x1423E1D70)
const PES_HEIGHT_CM := 180  # of a man at the size of his model (0x1406EB210)
const CM := 0.01  # metres
const MENU_RIG := -1  # PesLighting's numbers of their light
const STRIPS_RIG := -2
const PICTURE := Vector2i(1380, 1080)  # the rectangle the match menu's film has for one
const STRIP_PICTURE := Vector2i(341, 675)

const FACE := "Asset/model/character/face/real/%d/"

# An official's picture on the settings page: head and shoulders, in place of the ball's.
const OFFICIAL_PICTURE := Vector2i(512, 512)
const OFFICIAL_KIT := "common/character0/model/character/uniform/team/referee/referee_DEF_1.bin"
const OFFICIAL_EYE := Vector3(0.45, 1.65, 2.4)
const OFFICIAL_LOOKS_AT := Vector3(0, 1.6, 0)
const OFFICIAL_FOV_DEG := 18.0

const NO_TASK := -1

class Man:
	var viewport := SubViewport.new()
	var camera := Camera3D.new()
	var light := PesLighting.new()
	var body: Node3D
	var worn := []
	var pose: PesAnimation
	var clock := 0.0

var _library: PesLibrary
var _lists: PesMatchLists
var _stages := {}  # by "on the strips page", side: a Man. A picture of each size keeps a viewport of its own: PesPostEffect's follow the first one's
var _official: Man
var _official_light := NO_TASK
var _picks: Array[Dictionary] = [{}, {}]  # by side: the team, which of its men, which of the poses

func setup(library: PesLibrary, lists: PesMatchLists) -> void:
	_library = library
	_lists = lists

func _add_stage(side: int, on_strips: bool) -> Man:
	var man := _new_stage(STRIP_PICTURE if on_strips else PICTURE)
	_light(man, STRIPS_RIG if on_strips else MENU_RIG)
	_stages[[on_strips, side]] = man
	return man

func _new_stage(size: Vector2i) -> Man:
	var man := Man.new()
	man.viewport.size = size
	man.viewport.own_world_3d = true
	man.viewport.transparent_bg = true
	man.viewport.msaa_3d = Viewport.MSAA_4X
	add_child(man.viewport)
	var world := WorldEnvironment.new()
	world.name = "WorldEnvironment"
	world.environment = Environment.new()
	man.viewport.add_child(world)
	man.camera.name = "Camera3D"
	man.camera.compositor = Compositor.new()
	man.camera.compositor.compositor_effects = [PesPostEffect.new()]
	man.viewport.add_child(man.camera)
	man.light.name = "PesLighting"
	man.viewport.add_child(man.light)
	return man

# The light puts a sky behind him, which a menu has none of.
func _light(man: Man, rig: int) -> void:
	man.light.setup(_library, rig, 0, 0, 0, -1, 0)
	var environment: Environment = man.viewport.get_node("WorldEnvironment").environment
	environment.background_mode = Environment.BG_CLEAR_COLOR
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_DISABLED

## Has a thread work out most of the officials' light, some 0.9 s, before the first of them is asked for.
func expect_official() -> void:
	if _official == null:
		_official = _new_stage(OFFICIAL_PICTURE)
		_official_light = WorkerThreadPool.add_task(_official.light.prepare.bind(_library, STRIPS_RIG, 0), false, "PES officials' light")

func _official_lit() -> void:
	if _official_light != NO_TASK:
		WorkerThreadPool.wait_for_task_completion(_official_light)
		_official_light = NO_TASK

## The official of this number as he stands there; null when he cannot be built.
func official(id: int) -> Texture2D:
	expect_official()
	_official_lit()
	if _official.pose == null:
		_light(_official, STRIPS_RIG)
		_official.camera.fov = OFFICIAL_FOV_DEG
		_official.camera.look_at_from_position(OFFICIAL_EYE, OFFICIAL_LOOKS_AT)
		_official.pose = PesAnimation.new()
		_official.pose.load(_library, MOTION % STRIP_POSES[0])
	if _official.worn != [id]:
		_official.worn = [id]
		if _official.body:
			_official.body.queue_free()
		_official.body = PesCharacterBuilder.new().build_official(_library, id, OFFICIAL_KIT, false)
		if _official.body:
			_official.viewport.add_child(_official.body)
			_official.pose.apply(_official.body.get_node("Skeleton"), 0.0, false)
	return _official.viewport.get_texture() if _official.body else null

## The side's man for a page, the strips' or the match menu, as a picture that moves; null when he cannot be built. men: the side's eleven, the keeper first.
func picture(side: int, team: int, kit: int, men: Array, on_strips: bool) -> Texture2D:
	var man: Man = _stages.get([on_strips, side])
	if man == null:
		man = _add_stage(side, on_strips)
	for stage: Array in _stages:
		_stages[stage].viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS if stage[0] == on_strips else SubViewport.UPDATE_DISABLED
	if _picks[side].get("team") != team:
		_picks[side] = {"team": team, "pose": randi() % POSE_COUNT, "man": _one_of(men, team)}
	var who: Dictionary = _picks[side]["man"]
	if man.pose == null or man.worn.is_empty() or man.worn[0] != team:
		_stand(man, side, on_strips, who["height"])
	if man.worn != [team, who["number"], kit]:
		man.worn = [team, who["number"], kit]
		_dress(man, team, kit, who)
	return man.viewport.get_texture() if man.body else null

# ponytail: PES weighs the ten by a rating of theirs (0x142710248); here each is as likely. One without a face pack has none to show yet (ManDetails.md 3).
func _one_of(men: Array, team: int) -> Dictionary:
	var ten := men.slice(1)
	var faced := ten.filter(func(m: Dictionary) -> bool: return not _library.list(FACE % m["number"]).is_empty())
	if faced.is_empty():
		faced = ten
	return faced.pick_random() if not faced.is_empty() else {"number": team * 100 + 1, "shirt": 1, "height": PES_HEIGHT_CM, "look": "-", "name": ""}

func _dress(man: Man, team: int, kit: int, who: Dictionary) -> void:
	if man.body:
		man.body.queue_free()
	if who["look"] != "-":
		_library.set_appearance(who["look"].hex_decode())
	man.body = PesCharacterBuilder.new().build_player(_library, team, kit, who["number"], who["shirt"], who["name"], false)
	if man.body:
		man.body.scale = Vector3.ONE * who["height"] / PES_HEIGHT_CM
		man.viewport.add_child(man.body)

func _stand(man: Man, side: int, on_strips: bool, height: int) -> void:
	var pose: int = _picks[side]["pose"]
	man.pose = PesAnimation.new()
	man.pose.load(_library, MOTION % (STRIP_POSES[side] if on_strips else POSES[side] % (FIRST_POSE + pose)))
	man.clock = 0.0
	var number := STRIP_CAMERAS[side] if on_strips else CAMERAS[side] + pose
	var row := _lists.words(CAMERA_TABLE + CAMERA_WORDS * 4 * number, CAMERA_WORDS).to_byte_array().to_float32_array()
	man.camera.fov = rad_to_deg(2.0 * atan(tan(deg_to_rad(row[0]) / 2.0) / FILM_ASPECT))
	var raised := Vector3(0, (height - PES_HEIGHT_CM) * CM, 0)  # the camera goes with the man's height (0x140DDDF35)
	man.camera.look_at_from_position(Vector3(row[2], row[3], row[4]) + raised, Vector3(row[5], row[6], row[7]) + raised)

func _process(delta: float) -> void:
	for man: Man in _stages.values():
		if man.body and man.viewport.render_target_update_mode == SubViewport.UPDATE_ALWAYS:
			man.clock += delta
			var length := man.pose.length_seconds()  # 0 for the strips page's, which are still
			man.pose.apply(man.body.get_node("Skeleton"), fmod(man.clock, length) if length > 0.0 else 0.0, false)

func _exit_tree() -> void:
	_official_lit()

func clear() -> void:
	for man: Man in _stages.values():
		man.viewport.queue_free()
	_stages.clear()
	if _official:
		_official_lit()
		_official.viewport.queue_free()
		_official = null
	_picks = [{}, {}]
