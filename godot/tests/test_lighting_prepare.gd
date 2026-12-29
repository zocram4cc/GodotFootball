extends SceneTree
## The sky's table may be worked out beforehand, in a thread (PesLighting.prepare): what was prepared for one weather is not the sky of another.
## Exit 0 pass, 1 fail, 77 skipped.

const SKIP := 77
const STADIUM := 33

var failures := 0


func check(cond: bool, what: String) -> void:
	if not cond:
		failures += 1
		printerr("FAIL: ", what)


# The table of the sky a fresh PesLighting hangs, after preparing for `prepared` weather (none: -1).
func sky(library: PesLibrary, weather: int, prepared: int) -> PackedByteArray:
	var scene := Node3D.new()
	var environment := WorldEnvironment.new()
	environment.name = "WorldEnvironment"
	environment.environment = Environment.new()
	scene.add_child(environment)
	var light := PesLighting.new()
	scene.add_child(light)
	root.add_child(scene)
	if prepared >= 0:
		light.prepare(library, STADIUM, prepared)
	check(light.setup(library, STADIUM, weather, 0, 1, 14, 0), "the lighting is set up")
	var material := environment.environment.sky.sky_material as ShaderMaterial
	var table := (material.get_shader_parameter("sky_table") as Texture2D).get_image().get_data()
	scene.free()
	return table


func _init() -> void:
	var install := OS.get_environment("PES21_ROOT")
	if install.is_empty():
		print("SKIP: PES21_ROOT not set")
		quit(SKIP)
		return
	var library := PesLibrary.new()
	check(library.open(install) == OK, "library opens")

	var dry := sky(library, 0, -1)
	var wet := sky(library, 1, -1)
	check(not dry.is_empty() and dry != wet, "rain has a sky of its own")
	check(sky(library, 1, 1) == wet, "the prepared sky is the one setup works out")
	check(sky(library, 1, 0) == wet, "a sky prepared for dry weather is not rain's")
	quit(1 if failures > 0 else 0)
