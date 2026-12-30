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

const TACTICS := """  attacking style     Counter Attack
  build up            Short-pass
  attacking area      Centre
  positioning         Flexible
  defensive style     Frontline Pressure
  containment area    Centre
  pressuring          Aggressive
  support range       4
  defensive line      6
  compactness         5
  numbers in attack   many
  numbers in defence  many
  fluid formation     off
  attack 1            off
  attack 2            off
  defence 1           off
  defence 2           off
  formation   kick-off   = kick-off   = kick-off
"""

const SET_PIECES := """set pieces   long free kick -, short free kick -, 2nd taker -, left corner -, right corner -, penalty -, captain -, join attack - - -
auto         substitutions off, offside trap off, change preset tactics off, change attack/defence level off, lineup select off
"""

# The smallest team file that reads.
func empty_team(number: int, pes: int) -> String:
	var text := "version v1alpha1\nkind team\nteam %d \"A\" short \"A\" pes %d\nmodels pes %d\nplayers\n" % [number, pes, pes]
	for preset in range(1, 4):
		text += "preset %d\n%s" % [preset, TACTICS]
		for place in range(1, 12):
			text += "    %d   CMF  52  %d\n" % [place, place]
	return text + SET_PIECES

func _initialize() -> void:
	var path := OS.get_cache_dir().path_join("pes_system_file_test_%d.conf" % OS.get_process_id())
	OS.set_environment("PES_SAVES", path + ".none")  # no PES save: the first start's file is the same on every PC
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

	var edit := path.get_basename()
	DirAccess.make_dir_recursive_absolute(edit.path_join("teams"))
	var one := edit.path_join("teams/711.team")
	FileAccess.open(one, FileAccess.WRITE).store_string(empty_team(711, 2017))
	FileAccess.open(edit.path_join("teams/701.team"), FileAccess.WRITE).store_string(empty_team(701, 2021))
	check(file.team_models(edit), {701: 21, 711: 17}, "whose models each team of an EDIT folder wears")
	check(file.team_models(one), {711: 17}, "and the team of a single file")
	check(file.team_models(edit.path_join("nothing")), {}, "none, where there is no file")
	for gone in ["teams/711.team", "teams/701.team", "teams", ""]:
		DirAccess.remove_absolute(edit.path_join(gone))
	settings.free()
	scene.free()
	quit(1 if failures else 0)
