extends SceneTree
## system.conf through Godot (PesSystemFile, match/hud/pes_system_settings.gd): the first start makes it, and a menu's change stands
## in it afterwards with the user's lines as they were. Exit 0/1.

const Settings := preload("res://match/hud/pes_system_settings.gd")

class Scene:
	extends Node
	var volume := -1.0
	func set_volume(_categories: Array, level: float) -> void:
		volume = level

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var path := OS.get_cache_dir().path_join("pes_system_file_test_%d.conf" % OS.get_process_id())
	var first := PesSystemFile.new()
	check(first.open(path), OK, "the first start makes the file")
	check(first.value("crowd"), "15", "with PES's own volumes")
	var mine := FileAccess.get_file_as_string(path).replace("crowd                 15", "crowd                 4 ") + "# my own note\n"
	FileAccess.open(path, FileAccess.WRITE).store_string(mine)

	var file := PesSystemFile.new()
	check(file.open(path), OK, "it opens")
	check(file.problems(), PackedStringArray(), "and reads without a word")
	var settings := Settings.new()
	var scene := Scene.new()
	settings._scene = scene
	settings._file = file
	settings._change({"setting": "crowd", "at": 9})
	check(scene.volume, 9.0 / 15.0, "the change counts at once")
	check(FileAccess.get_file_as_string(path), mine.replace("crowd                 4 ", "crowd                 9 "), "its value alone is rewritten")
	check(FileAccess.file_exists(path + ".new"), false, "nothing is left beside it")
	DirAccess.remove_absolute(path)
	settings.free()
	scene.free()
	quit(1 if failures else 0)
