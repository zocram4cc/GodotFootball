class_name PesSsaoEffect
extends CompositorEffect
## PES's ambient obscurance (godot/post/pes_ssao.glsl), on the lit picture before the transparent meshes, as PES draws its forward
## meshes after the deferred light.

const SHADER_PATH := "res://post/pes_ssao.glsl"
const PASSES: Array[String] = ["noise", "blur_x", "blur_y", "apply"]
const TILE := 8
# PluginAmbientObscuranceSSAO +0x78 of capture seq28042: radius in metres, bias, intensity, contrast. No rig of the captured match overrides them.
const OBSCURE: Array[float] = [0.2, 0.03, 2.0, 0.4]
const BLUR_DEPTH_WEIGHT := 32.0  # its +0x8C (INF: that this is the blur's cb5[9].z)

var _rd: RenderingDevice
var _shader := {}
var _pipeline := {}
var _sets := {}
var _images: Array[RID] = []
var _sampler := RID()
var _color := RID()


func _init() -> void:
	effect_callback_type = EFFECT_CALLBACK_TYPE_PRE_TRANSPARENT
	needs_normal_roughness = true
	_rd = RenderingServer.get_rendering_device()


func _notification(what: int) -> void:
	if what != NOTIFICATION_PREDELETE or _rd == null:
		return
	for rid: RID in _images + _shader.values() + [_sampler]:  # the sets and pipelines go with them
		if rid.is_valid():
			_rd.free_rid(rid)


func _render_callback(_type: int, render_data: RenderData) -> void:
	if _rd == null:
		return
	var buffers := render_data.get_render_scene_buffers() as RenderSceneBuffersRD
	if buffers == null or not buffers.has_texture("forward_clustered", "normal_roughness"):
		return
	var size := buffers.get_internal_size()
	var color := buffers.get_color_layer(0)
	if size.x < 1 or size.y < 1 or not color.is_valid() or (_pipeline.is_empty() and not _compile()):
		return
	if color != _color:
		_free_targets()
		_create_targets(size, color, buffers.get_depth_layer(0), buffers.get_texture("forward_clustered", "normal_roughness"))
	var projection := render_data.get_render_scene_data().get_cam_projection()
	var push := PackedFloat32Array([
		2.0 / (size.x * projection.x.x), 2.0 / (size.y * projection.y.y), projection.z.z, projection.w.z,
		OBSCURE[0], OBSCURE[1], OBSCURE[2], OBSCURE[3],
		size.y * 0.5 * absf(projection.y.y), BLUR_DEPTH_WEIGHT, 0.0, 0.0]).to_byte_array()
	var list := _rd.compute_list_begin()
	for pass_name in PASSES:
		_rd.compute_list_bind_compute_pipeline(list, _pipeline[pass_name])
		_rd.compute_list_bind_uniform_set(list, _sets[pass_name], 0)
		_rd.compute_list_set_push_constant(list, push, push.size())
		_rd.compute_list_dispatch(list, (size.x + TILE - 1) / TILE, (size.y + TILE - 1) / TILE, 1)
		_rd.compute_list_add_barrier(list)
	_rd.compute_list_end()


func _compile() -> bool:
	var body := FileAccess.get_file_as_string(SHADER_PATH).replace("#version 450\n", "")
	for pass_name in PASSES:
		var source := RDShaderSource.new()
		source.source_compute = "#version 450\n#define PASS_%s\n%s" % [pass_name.to_upper(), body]
		var spirv := _rd.shader_compile_spirv_from_source(source)
		if not spirv.compile_error_compute.is_empty():
			push_error("PesSsaoEffect %s: %s" % [pass_name, spirv.compile_error_compute])
			_rd = null
			return false
		_shader[pass_name] = _rd.shader_create_from_spirv(spirv)
		_pipeline[pass_name] = _rd.compute_pipeline_create(_shader[pass_name])
	_sampler = _rd.sampler_create(RDSamplerState.new())
	return true


func _create_targets(size: Vector2i, color: RID, depth: RID, normals: RID) -> void:
	var format := RDTextureFormat.new()
	format.width = size.x
	format.height = size.y
	format.format = RenderingDevice.DATA_FORMAT_R16G16_SFLOAT
	format.usage_bits = RenderingDevice.TEXTURE_USAGE_STORAGE_BIT
	_images = [_rd.texture_create(format, RDTextureView.new()), _rd.texture_create(format, RDTextureView.new())]
	_sets = {
		"noise": _uniform_set("noise", [_uniform(0, depth, true), _uniform(1, normals, true), _uniform(2, _images[0])]),
		"blur_x": _uniform_set("blur_x", [_uniform(0, _images[0]), _uniform(1, _images[1])]),
		"blur_y": _uniform_set("blur_y", [_uniform(0, _images[1]), _uniform(1, _images[0])]),
		"apply": _uniform_set("apply", [_uniform(0, _images[0]), _uniform(1, color)])}
	_color = color


func _free_targets() -> void:
	for uniform_set: RID in _sets.values():
		if _rd.uniform_set_is_valid(uniform_set):  # gone already when the viewport freed its buffers
			_rd.free_rid(uniform_set)
	_sets.clear()
	for image in _images:
		_rd.free_rid(image)
	_images.clear()
	_color = RID()


func _uniform_set(pass_name: String, uniforms: Array[RDUniform]) -> RID:
	return _rd.uniform_set_create(uniforms, _shader[pass_name], 0)


func _uniform(binding: int, texture: RID, sampled := false) -> RDUniform:
	var uniform := RDUniform.new()
	uniform.binding = binding
	uniform.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE if sampled else RenderingDevice.UNIFORM_TYPE_IMAGE
	if sampled:
		uniform.add_id(_sampler)
	uniform.add_id(texture)
	return uniform
