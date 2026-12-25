class_name PesLampShadows
extends Node
## The men's shadows on the grass in lamp light, PES's way (docs/render/pes-render-PlanarShadow.md): each man flattened onto the ground away from four lamps.

const LAYER := 1 << 19
const LAMPS: Array[Vector3] = [Vector3(-60, 60, -50), Vector3(60, 60, -50), Vector3(-60, 60, 50), Vector3(60, 60, 50)]
const LIGHT_FACTOR := "Asset/model/bg/modelShadow/#windx11/light_factor.ftex"
const BODIES_PIXELS := 2048  # a quarter for each lamp
const LIGHT_PIXELS := 1024
const GRASS_HALF_M := Vector2(80, 40)  # PES's light factor covers no more
const BEYOND_VIEW_M := 4.0  # a man outside the picture whose shadow falls into it
const AREA_STEP_M := 2.0  # the area keeps its size while the camera moves a little, so the shadows do not swim
const FAR_M := 200.0
const BLUR_M := 0.12  # provisional: PES blurs by pixels of the screen, with numbers not found yet

var _bodies := SubViewport.new()
var _light := SubViewport.new()
var _blur := ShaderMaterial.new()
var _materials: Array[ShaderMaterial] = []

func start(library: PesLibrary) -> void:
	var factor := library.load_texture(LIGHT_FACTOR)
	if factor == null:
		push_warning("no lamp shadows: the install lacks ", LIGHT_FACTOR)
		return
	for lamp in LAMPS.size():
		var material := ShaderMaterial.new()
		material.shader = preload("res://shaders/pes_lamp_shadow_body.gdshader")
		material.set_shader_parameter("lamp", lamp)
		material.set_shader_parameter("lamp_place", LAMPS[lamp])
		material.set_shader_parameter("light_factor", factor)
		_materials.append(material)
	var camera := Camera3D.new()
	camera.cull_mask = LAYER
	camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	camera.size = 2.0 * FAR_M
	camera.far = 2.0 * FAR_M
	camera.environment = Environment.new()
	camera.environment.background_mode = Environment.BG_COLOR
	camera.environment.background_color = Color.BLACK
	_picture(_bodies, BODIES_PIXELS)
	_bodies.add_child(camera)
	camera.look_at_from_position(Vector3(0, FAR_M, 0), Vector3.ZERO, Vector3.FORWARD)
	_picture(_light, LIGHT_PIXELS)
	_light.disable_3d = true
	_blur.shader = preload("res://shaders/pes_lamp_shadow_blur.gdshader")
	_blur.set_shader_parameter("bodies", _bodies.get_texture())
	var sheet := ColorRect.new()
	sheet.size = Vector2(LIGHT_PIXELS, LIGHT_PIXELS)
	sheet.material = _blur
	_light.add_child(sheet)
	RenderingServer.global_shader_parameter_set(&"pes_lamp_shadow", _light.get_texture())

func _exit_tree() -> void:
	RenderingServer.global_shader_parameter_set(&"pes_lamp_shadow_area", Vector4.ZERO)

func _picture(viewport: SubViewport, pixels: int) -> void:
	viewport.size = Vector2i(pixels, pixels)
	viewport.use_hdr_2d = true  # numbers, no colours
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(viewport)

## Called once a picture, after the camera and the men have their places.
func update(skeletons: Array, camera: Camera3D) -> void:
	if _materials.is_empty():
		return
	for skeleton in skeletons:
		if skeleton and skeleton.has_meta("shadow_bodies"):
			_give_shadow(skeleton)
	var area := _ground_in_view(camera)
	RenderingServer.global_shader_parameter_set(&"pes_lamp_shadow_area", area)
	_blur.set_shader_parameter("reach", Vector2(BLUR_M / area.z, BLUR_M / area.w) * 0.5)

func _give_shadow(skeleton: Skeleton3D) -> void:
	for body in skeleton.get_meta("shadow_bodies"):
		for material in _materials:
			var shadow := MeshInstance3D.new()
			shadow.mesh = body[0]
			shadow.skin = body[1]
			shadow.material_override = material
			shadow.layers = LAYER
			shadow.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			skeleton.add_child(shadow)
			shadow.skeleton = NodePath("..")
	skeleton.remove_meta("shadow_bodies")

func _ground_in_view(camera: Camera3D) -> Vector4:
	var size := camera.get_viewport().get_visible_rect().size
	var seen := Rect2(Vector2(camera.global_position.x, camera.global_position.z), Vector2.ZERO)
	var first := true
	for corner in [Vector2.ZERO, Vector2(size.x, 0), Vector2(0, size.y), size]:
		var ray := camera.project_ray_normal(corner)
		var reach := FAR_M if ray.y >= 0.0 else minf(-camera.global_position.y / ray.y, FAR_M)
		var hit := camera.global_position + ray * reach
		var at := Vector2(hit.x, hit.z)
		seen = Rect2(at, Vector2.ZERO) if first and camera.global_position.y > 0.0 and ray.y < 0.0 else seen.expand(at)
		first = false
	seen = seen.grow(BEYOND_VIEW_M)
	var low := seen.position.clamp(-GRASS_HALF_M, GRASS_HALF_M)
	var high := seen.end.clamp(-GRASS_HALF_M, GRASS_HALF_M)
	low = (low / AREA_STEP_M).floor() * AREA_STEP_M
	high = (high / AREA_STEP_M).ceil() * AREA_STEP_M
	var half := ((high - low) * 0.5).max(Vector2(AREA_STEP_M, AREA_STEP_M))
	var middle := (low + high) * 0.5
	return Vector4(middle.x, middle.y, half.x, half.y)
