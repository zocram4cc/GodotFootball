extends Node3D
## The rigid objects of the scene PES is playing, where PES puts them: the players' tunnel, staff that stands still.
## Animated ones (flags, camera crews) are not drawn yet.

const CPK_PREFIX := "cpk_dat/"
const PLATFORM_DIR := "#Win/"
const NO_TASK := -1

var _library: PesLibrary
var _models := {}  # PES's model path -> its Node3D, or null when the install lacks it
var _cuts := PackedStringArray()  # PES's cut files whose models are still to be built
var _task := NO_TASK  # a thread builds what one of them names
var _built := {}  # what it built so far; the thread's until it is done

func setup(library: PesLibrary) -> void:
	_library = library

## PES opens a scene's cut files seconds before it plays them: their models are built meanwhile.
func expect(cuts: PackedStringArray) -> void:
	_cuts.append_array(cuts)
	if _task != NO_TASK and WorkerThreadPool.is_task_completed(_task):
		_take_built()
	if _task == NO_TASK and not _cuts.is_empty():
		var cut := _cuts[0]
		_cuts.remove_at(0)
		_task = WorkerThreadPool.add_task(_build_cut.bind(cut, _models.duplicate()), false, "PES scene objects")

func show_frame(objects: Array) -> void:
	for model: Node3D in _models.values():
		if model != null:
			model.visible = false
	# ponytail: a model that a scene shows twice is drawn once; no scene seen so far does.
	for object: Dictionary in objects:
		var model := _model(object["model"])
		if model != null:
			model.transform = object["transform"]
			model.visible = true

func _exit_tree() -> void:
	if _task != NO_TASK:
		_take_built()

func _model(path: String) -> Node3D:
	if not _models.has(path) and _task != NO_TASK:
		_take_built()
	if not _models.has(path):
		_stand(path, _build(path))
	return _models[path]

func _take_built() -> void:
	# The thread may itself be waiting for the renderer to make a texture, which this thread does: serve it until the models stand.
	while not WorkerThreadPool.is_task_completed(_task):
		RenderingServer.force_sync()
	WorkerThreadPool.wait_for_task_completion(_task)
	_task = NO_TASK
	for path: String in _built:
		_stand(path, _built[path])
	_built = {}

func _stand(path: String, model: Node3D) -> void:
	if model != null:
		model.visible = false
		add_child(model)
	_models[path] = model

# In the thread.
func _build_cut(cut: String, known: Dictionary) -> void:
	for path in _library.cut_models(cut):
		if not known.has(path):
			_built[path] = _build(path)

func _build(path: String) -> Node3D:
	var file := path.trim_prefix(CPK_PREFIX)
	var model: Node3D = PesModelBuilder.new().build_model(_library, file.get_base_dir().path_join(PLATFORM_DIR) + file.get_file(), "")
	if model == null:
		push_warning("no model of a scene's object: %s" % path)
	return model
