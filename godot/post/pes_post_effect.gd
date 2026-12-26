class_name PesPostEffect
extends CompositorEffect
## The PES post chain on the colour buffer after the transparent pass
## (docs/re/pes-re-lighting.md Part C, docs/render/pes-render-grading-lut.md): eye adaptation, then
## PES's grading pair (the ColorCorrection_CubeLut stub and SdrDisplayMapping). PesLighting supplies
## the rig's values through configure(). Not applied, and open in the report: AA, sharpening and
## grain.

const SHADER_PATH := "res://post/pes_post.glsl"
const PASSES := ["reduce", "law", "compose", "screen"]
const PARAM_FLOATS := 10  # Params layout: see pes_post.glsl and pes_lighting.cpp
const PARAM_BYTES := 40
const COMPENSATION := 1  # in them
const PUSH_BYTES := 16    # two vec2 push constants
const REDUCE_TILE := 16   # reduce kernel's local size
const WORK_TILE := 8      # compose kernel's local size
const SCREEN_SIZE := Vector2i(480, 270)  # the picture for the stadium's screens
const LAW_THREADS := 256  # law kernel's local size, one group

## Whether the stadium has screens: they show the picture as pes_screen.
var shows_on_screens := false:
	set(on):
		shows_on_screens = on
		if on and _screen.is_valid():
			_hang_screen()

## PES keeps limits and a compensation of their own for its scenes.
var in_scene := false:
	set(value):
		if value == in_scene:
			return
		in_scene = value
		_take_params()
var exposure_ev := 0.0  ## of the picture some frames ago, to compare with PES's

var _rd: RenderingDevice
var _screen := RID()
var _screen_texture := Texture2DRD.new()
var _compiled := false
var _shader := {}
var _pipeline := {}
var _sets := {}
var _ev := RID()           # two EV slots; the read and write slot swap each frame
var _params_buf := RID()
var _params := PackedFloat32Array()  # one of the next two
var _play_params := PackedFloat32Array()
var _scene_params := PackedFloat32Array()
var _params_dirty := false
var _initial_ev := -14.0
var _ev_dirty := true
var _ev_read := 0
var _size := Vector2i.ZERO
var _color := RID()
var _partials := RID()
var _partial_count := 0
var _pixel_count := 0


func _init() -> void:
	effect_callback_type = EFFECT_CALLBACK_TYPE_POST_TRANSPARENT
	access_resolved_color = false
	access_resolved_depth = false
	_rd = RenderingServer.get_rendering_device()


## post: {"params": PackedFloat32Array(PARAM_FLOATS), "scene_params": the same for scenes, "initial_ev": float}. Resets the
## adaptation to the rig's initial exposure.
func configure(post: Dictionary) -> void:
	_play_params = post["params"]
	_scene_params = post["scene_params"]
	_take_params()
	_initial_ev = float(post["initial_ev"])
	_set_exposure(_initial_ev)
	_ev_dirty = true

func _take_params() -> void:
	_params = _scene_params if in_scene else _play_params
	_params_dirty = true


func _render_callback(effect_callback_type: int, render_data: RenderData) -> void:
	if effect_callback_type != EFFECT_CALLBACK_TYPE_POST_TRANSPARENT or _rd == null:
		return
	if _params.size() != PARAM_FLOATS:
		return
	var buffers := render_data.get_render_scene_buffers() as RenderSceneBuffersRD
	if buffers == null:
		return
	var size := buffers.get_internal_size()
	var color := buffers.get_color_layer(0)
	if size.x < 1 or size.y < 1 or not color.is_valid():
		return
	if not _compiled and not _compile():
		return
	_ensure_base()
	if size != _size or color != _color:
		_free_targets()
		_create_targets(size, color)
	if _params_dirty:
		_rd.buffer_update(_params_buf, 0, PARAM_BYTES, _params.to_byte_array())
		_params_dirty = false
	if _ev_dirty:
		_rd.buffer_update(_ev, 0, 8, PackedFloat32Array([_initial_ev, _initial_ev]).to_byte_array())
		_ev_dirty = false
		_ev_read = 0
	_run(size)


func _run(size: Vector2i) -> void:
	var ev_write := 1 - _ev_read
	var slots := Vector2(_ev_read, ev_write)
	var ext := Vector2(_pixel_count, _partial_count)
	var reduce_groups := Vector3i((size.x + REDUCE_TILE - 1) / REDUCE_TILE, (size.y + REDUCE_TILE - 1) / REDUCE_TILE, 1)
	var work_groups := Vector3i((size.x + WORK_TILE - 1) / WORK_TILE, (size.y + WORK_TILE - 1) / WORK_TILE, 1)
	var list := _rd.compute_list_begin()
	_pass(list, "reduce", reduce_groups, slots, ext)
	_rd.compute_list_add_barrier(list)
	_pass(list, "law", Vector3i(1, 1, 1), slots, ext)
	_rd.compute_list_add_barrier(list)
	_pass(list, "compose", work_groups, slots, ext)
	if shows_on_screens:
		_rd.compute_list_add_barrier(list)
		_pass(list, "screen", Vector3i((SCREEN_SIZE.x + WORK_TILE - 1) / WORK_TILE, (SCREEN_SIZE.y + WORK_TILE - 1) / WORK_TILE, 1),
				Vector2(size) / Vector2(SCREEN_SIZE), ext)
	_rd.compute_list_end()
	_ev_read = ev_write
	# Unlit materials need the exposure (pes_constant.gdshaderinc). It arrives some frames late; it moves slowly.
	_rd.buffer_get_data_async(_ev, _publish_exposure.bind(ev_write))


func _publish_exposure(evs: PackedByteArray, slot: int) -> void:
	_set_exposure.call_deferred(evs.decode_float(slot * 4))


# Unlit materials take the exposure out again; the lamps glow the stronger the brighter the day is, or they would drown in it (0x141A00DA0).
func _set_exposure(ev: float) -> void:
	const BRIGHT := 8192.0  # 2 ^ 13
	const DARK := 256.0  # 2 ^ 8
	const MOST_STRENGTH := 32.0
	var exposure := pow(2.0, ev + _params[COMPENSATION])
	exposure_ev = ev
	RenderingServer.global_shader_parameter_set(&"pes_exposure", exposure)
	var bright := clampf((1.0 / exposure - DARK) / (BRIGHT - DARK), 0.0, 1.0)  # rises with the light of the scene
	RenderingServer.global_shader_parameter_set(&"pes_lamp_strength", lerpf(1.0, MOST_STRENGTH, bright))


func _pass(list: int, pass_name: String, groups: Vector3i, slots: Vector2, ext: Vector2) -> void:
	_rd.compute_list_bind_compute_pipeline(list, _pipeline[pass_name])
	_rd.compute_list_bind_uniform_set(list, _sets[pass_name], 0)
	var push := PackedFloat32Array([slots.x, slots.y, ext.x, ext.y])
	_rd.compute_list_set_push_constant(list, push.to_byte_array(), PUSH_BYTES)
	_rd.compute_list_dispatch(list, groups.x, groups.y, groups.z)


func _compile() -> bool:
	var body := FileAccess.get_file_as_string(SHADER_PATH)
	if body.is_empty():
		push_error("PesPostEffect: missing %s" % SHADER_PATH)
		return false
	body = body.replace("#version 450\n", "")
	for pass_name: String in PASSES:
		var source := RDShaderSource.new()
		source.language = RenderingDevice.SHADER_LANGUAGE_GLSL
		source.source_compute = "#version 450\n#define PASS_%s\n%s" % [pass_name.to_upper(), body]
		var spirv := _rd.shader_compile_spirv_from_source(source)
		if not spirv.compile_error_compute.is_empty():
			push_error("PesPostEffect %s: %s" % [pass_name, spirv.compile_error_compute])
			return false
		var shader := _rd.shader_create_from_spirv(spirv)
		_shader[pass_name] = shader
		_pipeline[pass_name] = _rd.compute_pipeline_create(shader)
	_compiled = true
	return true


func _ensure_base() -> void:
	if _ev.is_valid():
		return
	_ev = _rd.storage_buffer_create(8, PackedFloat32Array([_initial_ev, _initial_ev]).to_byte_array())
	_params_buf = _rd.storage_buffer_create(PARAM_BYTES, _params.to_byte_array())
	var format := RDTextureFormat.new()
	format.format = RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	format.width = SCREEN_SIZE.x
	format.height = SCREEN_SIZE.y
	format.usage_bits = RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT
	_screen = _rd.texture_create(format, RDTextureView.new())
	if shows_on_screens:
		_hang_screen.call_deferred()


func _hang_screen() -> void:
	_screen_texture.texture_rd_rid = _screen
	RenderingServer.global_shader_parameter_set(&"pes_screen", _screen_texture)


func _create_targets(size: Vector2i, color: RID) -> void:
	var reduce_groups := Vector2i((size.x + REDUCE_TILE - 1) / REDUCE_TILE, (size.y + REDUCE_TILE - 1) / REDUCE_TILE)
	_partial_count = reduce_groups.x * reduce_groups.y
	_partials = _rd.storage_buffer_create(_partial_count * 4)
	_pixel_count = size.x * size.y
	_sets["reduce"] = _rd.uniform_set_create([
		_image(0, color), _storage(1, _partials), _storage(2, _ev), _storage(3, _params_buf)], _shader["reduce"], 0)
	_sets["law"] = _rd.uniform_set_create([
		_storage(0, _partials), _storage(1, _ev), _storage(2, _params_buf)], _shader["law"], 0)
	_sets["compose"] = _rd.uniform_set_create([
		_image(0, color), _storage(1, _ev), _storage(2, _params_buf)], _shader["compose"], 0)
	_sets["screen"] = _rd.uniform_set_create([_image(0, color), _image(1, _screen)], _shader["screen"], 0)
	_size = size
	_color = color


func _free_targets() -> void:
	for pass_name in _sets:
		_rd.free_rid(_sets[pass_name])
	_sets.clear()
	if _partials.is_valid():
		_rd.free_rid(_partials)
	_partials = RID()
	_size = Vector2i.ZERO
	_color = RID()


func _image(binding: int, tex: RID) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
	u.binding = binding
	u.add_id(tex)
	return u


func _storage(binding: int, buf: RID) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER
	u.binding = binding
	u.add_id(buf)
	return u
