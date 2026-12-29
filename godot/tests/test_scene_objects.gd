extends SceneTree
## A scene's metal (cups, stands) mirrors PES's baked probes, not Godot's run-time ones; what is not metal stays with Godot's.
## A scene's mats and arches wear the two teams' crests, not the stand-ins their models come with.
## Exit 0 pass, 1 fail, 77 skipped.

const SKIP := 77
const STADIUM := 33
const PROP := "cpk_dat/common/demo/prop/%s/%s.fpk"
const CUP_SKELETON := "cpk_dat/common/demo/anime/FoxAnim/FixDemo/CharacterAssets/cup_int_hi_render_skel.ask"
const ARCH := "cpk_dat/common/demo/fixdemoobj/tunnelarch_afc_cl/tunnelarch_afc_cl.fpk"
const BLIN_STAND := "cpk_dat/common/demo/fixdemoobj/cupstand_uefa_cl/cupstand_uefa_cl.fpk"

var failures := 0


func check(cond: bool, what: String) -> void:
	if not cond:
		failures += 1
		printerr("FAIL: ", what)


func _init() -> void:
	var install := OS.get_environment("PES21_ROOT")
	if install.is_empty():
		print("SKIP: PES21_ROOT not set")
		quit(SKIP)
		return
	var library := PesLibrary.new()
	check(library.open(install) == OK, "library opens")
	var light := PesLighting.new()
	root.add_child(light)
	light.setup(library, STADIUM, 0, 0, 1, 14, 0)
	var probes := light.find_children("*", "ReflectionProbe", false, false)
	check(not probes.is_empty(), "the stadium has probes")
	var objects: Node3D = preload("res://match/pes_scene_objects.gd").new()
	root.add_child(objects)
	objects.setup(library)

	# A cup that stands and one a skeleton moves: metal all over.
	for kind: Array in [[PROP % ["cup_club_south_hi", "cup_club_south_hi"], ""], [PROP % ["cup_int_hi", "cup_int_hi"], CUP_SKELETON]]:
		var model: Node3D = objects._build(kind)
		var meshes := [] if model == null else model.find_children("*", "MeshInstance3D", true, false)
		check(not meshes.is_empty(), "%s has meshes" % kind[0])
		for mesh: MeshInstance3D in meshes:
			check((mesh.get_active_material(0) as ShaderMaterial).get_shader_parameter("baked_mirror") == true, "%s mirrors PES's probes" % mesh.name)
			for probe: ReflectionProbe in probes:
				check(probe.reflection_mask & mesh.layers == 0, "%s leaves %s out" % [probe.name, mesh.name])
		if model != null:
			model.free()

	objects._stand([ARCH, ""], objects._build([ARCH, ""]))  # stood before the teams are known
	objects._show_crests([701, 711])
	var worn := {}
	for mesh: MeshInstance3D in objects._models[[ARCH, ""]][0].find_children("*", "MeshInstance3D", true, false):
		var material := mesh.get_active_material(0) as ShaderMaterial
		var picture := material.get_shader_parameter("Base_Tex_SRGB") as Texture2D
		worn[material.resource_name] = picture.resource_name if picture != null else ""
	for side: Array in [["symbol_home_ab", 701], ["symbol_away_ab", 711]]:
		check(worn.get(side[0]) == objects.CREST % side[1], "%s wears team %d's crest, not %s" % [side[0], side[1], worn.get(side[0])])
	check(not str(worn.get("iron_j")).begins_with("common/render/symbol"), "the arch itself keeps its picture")

	var stand: Node3D = objects._build([BLIN_STAND, ""])
	var painted := [] if stand == null else stand.find_children("*", "MeshInstance3D", true, false)
	check(not painted.is_empty(), "the stand has meshes")
	for mesh: MeshInstance3D in painted:
		check((mesh.get_active_material(0) as ShaderMaterial).get_shader_parameter("baked_mirror") != true, "%s is not metal" % mesh.name)
		for probe: ReflectionProbe in probes:
			check(probe.reflection_mask & mesh.layers != 0, "%s still mirrors %s" % [probe.name, mesh.name])
	if stand != null:
		stand.free()
	quit(1 if failures > 0 else 0)
