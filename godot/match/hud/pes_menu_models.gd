extends Node
## The two men PES shows beside its match menu and on its strips page: one of each side's ten outfield men (0x140C542A0), in the chosen strip, in
## one of PES's menu poses, under the light PES has for them (docs/re/pes-re-prematch-menu.md 6).

const MOTION := "common/demo/anime/FoxAnim/Interface/match_%s.gani"
const POSES: Array[Array] = [["home06", "home07", "home08", "home09", "home10", "home11"], ["away06", "away07", "away08", "away09", "away10", "away11"]]
const MENU_RIG := -1  # PesLighting's number for it
const PICTURE := Vector2i(1380, 1080)  # the rectangle the match menu's film has for one
const FOV_DEG := 20.0
const DISTANCE_M := 5.2
const HEIGHT_M := 0.98

class Man:
	var viewport := SubViewport.new()
	var body: Node3D
	var worn := []
	var pose := PesAnimation.new()
	var clock := 0.0

var _library: PesLibrary
var _men: Array[Man] = []
var _picks: Array[Dictionary] = [{}, {}]  # by side: the team, and which of its men

func setup(library: PesLibrary) -> void:
	_library = library

func _add_stage() -> Man:
	var man := Man.new()
	man.viewport.size = PICTURE
	man.viewport.own_world_3d = true
	man.viewport.transparent_bg = true
	man.viewport.msaa_3d = Viewport.MSAA_4X
	add_child(man.viewport)
	var world := WorldEnvironment.new()
	world.name = "WorldEnvironment"
	world.environment = Environment.new()
	man.viewport.add_child(world)
	var camera := Camera3D.new()
	camera.name = "Camera3D"
	camera.fov = FOV_DEG
	camera.compositor = Compositor.new()
	camera.compositor.compositor_effects = [PesPostEffect.new()]
	man.viewport.add_child(camera)
	camera.position = Vector3(0, HEIGHT_M, DISTANCE_M)
	var light := PesLighting.new()
	light.name = "PesLighting"
	man.viewport.add_child(light)
	light.setup(_library, MENU_RIG, 0, 0, 0, -1, 0)
	world.environment.background_mode = Environment.BG_CLEAR_COLOR
	return man

## men: the side's eleven, the keeper first.
func wear(side: int, team: int, kit: int, men: Array) -> void:
	if _men.is_empty():
		_men = [_add_stage(), _add_stage()]
	if _picks[side].get("team") != team:
		# ponytail: PES weighs the ten by a rating of theirs (0x142710248); here each is as likely.
		_picks[side] = {"team": team, "man": men[randi_range(1, men.size() - 1)] if men.size() > 1 else {"number": team * 100 + 1, "shirt": 1, "look": "-", "name": ""}}
		_men[side].pose.load(_library, MOTION % POSES[side].pick_random())
	var man := _men[side]
	var number: int = _picks[side]["man"]["number"]
	if man.worn == [number, kit]:
		return
	man.worn = [number, kit]
	if man.body:
		man.body.queue_free()
	var look: String = _picks[side]["man"]["look"]
	if look != "-":
		_library.set_appearance(look.hex_decode())
	man.body = PesCharacterBuilder.new().build_player(_library, team, kit, number, _picks[side]["man"]["shirt"], _picks[side]["man"]["name"], false)
	if man.body:
		man.viewport.add_child(man.body)

func _process(delta: float) -> void:
	for man in _men:
		if man.body and man.pose.length_seconds() > 0.0:
			man.clock += delta
			man.pose.apply(man.body.get_node("Skeleton"), fmod(man.clock, man.pose.length_seconds()), false)

func picture(side: int) -> Texture2D:
	return _men[side].viewport.get_texture() if side < _men.size() and _men[side].body else null

func clear() -> void:
	for man in _men:
		man.viewport.queue_free()
	_men.clear()
	_picks = [{}, {}]
