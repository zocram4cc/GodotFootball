extends Node3D
## The rigid objects of the scene PES is playing, where PES puts them: the players' tunnel, staff that stands still.
## Animated ones (flags, camera crews) are not drawn yet.

const CPK_PREFIX := "cpk_dat/"
const PLATFORM_DIR := "#Win/"

var _library: PesLibrary
var _models := {}  # PES's model path -> its Node3D, or null when the install lacks it
var _builder := PesModelBuilder.new()

func setup(library: PesLibrary) -> void:
	_library = library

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

func _model(path: String) -> Node3D:
	if not _models.has(path):
		var file := path.trim_prefix(CPK_PREFIX)
		var model: Node3D = _builder.build_model(_library, file.get_base_dir().path_join(PLATFORM_DIR) + file.get_file(), "")
		if model == null:
			push_warning("no model of a scene's object: %s" % path)
		else:
			add_child(model)
		_models[path] = model
	return _models[path]
