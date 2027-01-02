extends Node
## The light of a stadium that brings precomputed light: PES's own solver works it out once for each stadium, time of day, season and weather
## (pes_match --stadium-light), beside the running match, and the result is kept for the next time. Until it is there the open sky lights the stands.

const FOLDER := "user://stadium_light_2"  # a new number whenever pes_match works the light out differently
const LOOK_EVERY_S := 0.5

var _path: String
var _stadium: Node3D
var _wanted: PackedStringArray  # pes_match's options that say which light
var _shown := false

## Takes the light already worked out, if there is one. The stadium need not stand in the tree yet, so a thread may do it.
func read(stadium: Node3D, stadium_id: int, night: bool, season: int, weather: int, pack: Dictionary) -> void:
	_stadium = stadium
	# ponytail: a stadium pack that changes under the same number keeps its old light; delete the folder then
	_path = FOLDER.path_join("st%03d%s_%s_%d_%s.light" % [stadium_id, "" if pack.is_empty() else "_" + String(pack["path"]).md5_text(), "night" if night else "day", season, "wet" if weather != 0 else "fine"])
	_wanted = PackedStringArray(["--stadium", str(stadium_id), "--night", str(int(night)), "--weather", str(weather), "--season", str(season)])
	if not pack.is_empty():
		_wanted.append_array(["--stadium-pack", pack["path"]])
	_shown = _show()

## In the tree: starts pes_match on a light that was missing, and shows it when it is done. `program` is pes_match's file and its first three
## arguments: state, image, PES folder.
func work_out(program: PackedStringArray) -> void:
	if _shown:
		return
	DirAccess.make_dir_recursive_absolute(FOLDER)
	OS.create_process(program[0], program.slice(1) + PackedStringArray(["--stadium-light", ProjectSettings.globalize_path(_path)]) + _wanted)
	var timer := Timer.new()
	add_child(timer)
	timer.timeout.connect(func() -> void: if _show(): timer.queue_free())
	timer.start(LOOK_EVERY_S)

func _show() -> bool:
	return FileAccess.file_exists(_path) and PesModelBuilder.new().light_stadium(_stadium, FileAccess.get_file_as_bytes(_path))
