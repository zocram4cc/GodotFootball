extends Node3D
## The objects of the scene PES is playing, where PES puts them: the players' tunnel, staff that stands still, and what a skeleton moves (the cup,
## flags, the press and its cameras).

const CREST := "common/render/symbol/flag/e_%06d_r_ll.png"
const CREST_MATERIALS: Array[String] = ["symbol_home", "symbol_away"]
const TEAM_ID_FACTOR := 100  # a man's number is his team's times this, and his place
const AWAY_MAN := 11
const CPK_PREFIX := "cpk_dat/"
const PLATFORM_DIR := "#Win/"
const NO_TASK := -1
const SHADERS := "res://shaders"
const METAL_SHADERS := "res://shaders/pes_ggx"  # PES's shading model 1: no colour of its own, only what it mirrors
const BAKED_MIRROR_LAYER := 1 << 18  # PesLighting's reflection probes leave it out

var _library: PesLibrary
var _shaders: Array[Shader] = []  # kept, so that the thread finds them loaded
var _teams := []  # whose crests hang
var _models := {}  # [PES's model path, its skeleton's or ""] -> as many of it as a scene has shown at once; none when the install lacks it
var _cuts := PackedStringArray()  # PES's cut files whose models are still to be built
var _task := NO_TASK  # a thread builds what one of them names
var _built := {}  # what it built so far; the thread's until it is done

func setup(library: PesLibrary) -> void:
	_library = library
	# A shader's first load in a thread waits for the main thread's queue, and the main thread may be waiting for that thread (_take_built): both for ever.
	var builder := PesModelBuilder.new()
	for file in ResourceLoader.list_directory(SHADERS):
		if file.ends_with(".gdshader"):
			_shaders.append(load(SHADERS.path_join(file)))
			builder.know_shader(_shaders.back())  # for copies of materials, which would else wait a picture each in a thread

## PES opens a scene's cut files seconds before it plays them: their models are built meanwhile.
func expect(cuts: PackedStringArray) -> void:
	_cuts.append_array(cuts)
	if _task != NO_TASK and WorkerThreadPool.is_task_completed(_task):
		_take_built()
	if _task == NO_TASK and not _cuts.is_empty():
		var cut := _cuts[0]
		_cuts.remove_at(0)
		_task = WorkerThreadPool.add_task(_build_cut.bind(cut, _models.duplicate()), false, "PES scene objects")

func show_frame(pes_match: PesMatch, alpha: float) -> void:
	_show_crests([pes_match.man_id(0) / TEAM_ID_FACTOR, pes_match.man_id(AWAY_MAN) / TEAM_ID_FACTOR])
	for models: Array in _models.values():
		for model: Node3D in models:
			model.visible = false
	var used := {}
	for object: Dictionary in pes_match.scene_objects(alpha):
		_place([object["model"], ""], object["transform"], used)
	var moved := pes_match.moved_objects(alpha)
	for i in moved.size():
		var model := _place([moved[i]["model"], moved[i]["skeleton"]], moved[i]["transform"], used)
		if model != null:
			pes_match.pose_scene_object(i, model.get_node("Pose"), alpha)

func _exit_tree() -> void:
	if _task != NO_TASK:
		_take_built()

# The next one of its kind that this frame has not used yet.
func _place(kind: Array, at: Transform3D, used: Dictionary) -> Node3D:
	if not _models.has(kind) and _task != NO_TASK:
		_take_built()
	if not _models.has(kind):
		_stand(kind, _build(kind))
	var models: Array = _models[kind]
	if models.is_empty():
		return null
	var n: int = used.get(kind, 0)
	used[kind] = n + 1
	if n == models.size():
		models.append(models[0].duplicate())
		add_child(models[n])
	var model: Node3D = models[n]
	model.transform = at
	model.visible = true
	return model

# A thread may itself be waiting for the renderer to make a texture, which this thread does: serve it until the task is done.
static func wait_for(task: int) -> void:
	while not WorkerThreadPool.is_task_completed(task):
		RenderingServer.force_sync()
	WorkerThreadPool.wait_for_task_completion(task)

func _take_built() -> void:
	wait_for(_task)
	_task = NO_TASK
	for kind: Array in _built:
		_stand(kind, _built[kind])
	_built = {}

func _stand(kind: Array, model: Node3D) -> void:
	if model != null:
		model.visible = false
		add_child(model)
		_hang_crests(model)
	_models[kind] = [] if model == null else [model]

# PES hangs the two teams' crests in its scenes' mats and arches (0x1419B1030): a mesh of the material "symbol_home..." wears the home
# team's, "symbol_away..." the away team's. The pictures the models come with are stand-ins ("DUMMY EMBLEM").
func _show_crests(teams: Array) -> void:
	if teams == _teams or teams.has(0):  # 0: PES has no man there yet
		return
	_teams = teams
	for models: Array in _models.values():
		for model: Node3D in models:
			_hang_crests(model)

func _hang_crests(model: Node3D) -> void:
	if _teams.is_empty():
		return
	for mesh: MeshInstance3D in model.find_children("*", "MeshInstance3D", true, false):
		var material := mesh.get_active_material(0) as ShaderMaterial
		for side in 2:
			if material != null and material.resource_name.begins_with(CREST_MATERIALS[side]):
				var crest := _library.load_texture(CREST % _teams[side])
				if crest == null:
					continue
				var own := material.duplicate() as ShaderMaterial  # the model's other copies may be another match's
				own.set_shader_parameter("Base_Tex_SRGB", crest)
				mesh.set_surface_override_material(0, own)

# In the thread.
func _build_cut(cut: String, known: Dictionary) -> void:
	for object: PackedStringArray in _library.cut_models(cut):
		var kind := [object[0], object[1]]
		if not known.has(kind) and not _built.has(kind):
			_built[kind] = _build(kind)

func _build(kind: Array) -> Node3D:
	var file: String = kind[0].trim_prefix(CPK_PREFIX)
	var pack := file.get_base_dir().path_join(PLATFORM_DIR) + file.get_file()
	var builder := PesModelBuilder.new()
	var model: Node3D = builder.build_model(_library, pack, "") if kind[1].is_empty() else builder.build_moved(_library, pack, kind[1].trim_prefix(CPK_PREFIX))
	if model == null:
		push_warning("no model of a scene's object: %s" % kind[0])
	else:
		_mirror_metal(model)
	return model

# PES lights every pixel from its baked probes. Godot's, rendered at run time, left a cup near black, so a scene's metal reads PES's.
func _mirror_metal(model: Node3D) -> void:
	for mesh: MeshInstance3D in model.find_children("*", "MeshInstance3D", true, false):
		var material := mesh.get_active_material(0) as ShaderMaterial
		if material != null and material.shader.resource_path.begins_with(METAL_SHADERS):
			material.set_shader_parameter("baked_mirror", true)
			mesh.layers = BAKED_MIRROR_LAYER
