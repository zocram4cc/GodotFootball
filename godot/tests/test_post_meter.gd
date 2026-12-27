extends SceneTree
## GPU check of the match post chain's REDUCE+LAW passes (godot/post/pes_post.glsl): PES's meter and its adaptation (FUN_1416c7930).
## The picture has 512x512 pixels, so that a point of the meter's 128x128 is one square of 4x4 of them, and the expected mean is
## reckoned here from those points.
## Needs a local rendering device, so it runs under gamescope (see tools/capture_viewer.sh),
## not --headless. Exit 0 pass, 1 fail, 77 skipped.

const SKIP := 77
const TOLERANCE_EV := 0.002
const POINTS := 128
const SIDE := POINTS * 4
const CELLS := 32
const STEP := POINTS / CELLS
const LOG_OFFSET := 2.0
const KEY := 0.18
const KEY_FLOOR := 0.001
const PUSH_FLOATS := 4
const WORK_TILE := 8
const SKY := 3.0  # what an empty depth counts

var failures := 0

func check(cond: bool, what: String) -> void:
	if not cond:
		failures += 1
		printerr("FAIL: ", what)

func _initialize() -> void:
	var rd := RenderingServer.create_local_rendering_device()
	if rd == null:
		print("SKIP: no local rendering device (run under gamescope)")
		quit(SKIP)
		return
	var reduce_shader := _compile(rd, "PASS_REDUCE")
	check(reduce_shader.is_valid(), "REDUCE pass compiles")
	var law_shader := _compile(rd, "PASS_LAW")
	check(law_shader.is_valid(), "LAW pass compiles")
	if reduce_shader.is_valid() and law_shader.is_valid():
		var solid := func(_x: int, _y: int) -> bool: return true
		_meter(rd, reduce_shader, law_shader, "flat", func(_x: int, _y: int) -> float: return 0.25, solid)
		# Rows 0 to 3: the first row of cells takes its light from point 127 and 0, so over the edge; the second from 3 and 4.
		_meter(rd, reduce_shader, law_shader, "bright strip", func(_x: int, y: int) -> float: return 40.0 if y < 4 else 0.05, solid)
		_meter(rd, reduce_shader, law_shader, "bright column", func(x: int, _y: int) -> float: return 40.0 if x == 4 else 0.05, solid)
		_meter(rd, reduce_shader, law_shader, "sky", func(_x: int, _y: int) -> float: return 0.1, func(_x: int, y: int) -> bool: return y >= 32)
	print("post meter: %d failure(s)" % failures)
	quit(1 if failures > 0 else 0)

func _compile(rd: RenderingDevice, pass_def: String) -> RID:
	var body := FileAccess.get_file_as_string("res://post/pes_post.glsl").replace("#version 450\n", "")
	var source := RDShaderSource.new()
	source.language = RenderingDevice.SHADER_LANGUAGE_GLSL
	source.source_compute = "#version 450\n#define %s\n" % pass_def + body
	var spirv := rd.shader_compile_spirv_from_source(source)
	if not spirv.compile_error_compute.is_empty():
		printerr(spirv.compile_error_compute)
		return RID()
	return rd.shader_create_from_spirv(spirv)

## PES's mean of the 128x128 points.
func _mean(points: PackedFloat32Array) -> float:
	var corner := func(x: int, y: int) -> float:
		var sum := 0.0
		for at: Vector2i in [Vector2i(x - 1, y - 1), Vector2i(x, y - 1), Vector2i(x - 1, y), Vector2i(x, y)]:
			sum += points[posmod(at.y, POINTS) * POINTS + posmod(at.x, POINTS)]
		return sum / 4.0
	var logs := 0.0
	for y in CELLS:
		for x in CELLS:
			logs += log((corner.call(x * STEP, y * STEP) + 3.0 * corner.call(x * STEP + STEP, y * STEP)) / 4.0 + LOG_OFFSET)
	return exp(logs / (CELLS * CELLS)) - LOG_OFFSET

## `light` and `solid` by point; one whole step of the law from EV 0, as far as it goes.
func _meter(rd: RenderingDevice, reduce_shader: RID, law_shader: RID, tag: String, light: Callable, solid: Callable) -> void:
	var points := PackedFloat32Array()
	var color := Image.create_empty(SIDE, SIDE, false, Image.FORMAT_RGBAF)
	var depth := Image.create_empty(SIDE, SIDE, false, Image.FORMAT_RF)
	for y in POINTS:
		for x in POINTS:
			var value: float = light.call(x, y)
			var there: bool = solid.call(x, y)
			points.append(value if there else SKY)
			var square := Rect2i(x * 4, y * 4, 4, 4)
			color.fill_rect(square, Color(value, value, value))
			depth.fill_rect(square, Color(0.5 if there else 0.0, 0.0, 0.0))
	color.convert(Image.FORMAT_RGBAH)
	var color_rid := _texture(rd, color, RenderingDevice.DATA_FORMAT_R16G16B16A16_SFLOAT, RenderingDevice.TEXTURE_USAGE_STORAGE_BIT)
	var depth_rid := _texture(rd, depth, RenderingDevice.DATA_FORMAT_R32_SFLOAT, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT)
	var logs := rd.storage_buffer_create(CELLS * CELLS * 4)
	var ev := rd.storage_buffer_create(8, PackedFloat32Array([0.0, 0.0]).to_byte_array())
	# Key, no compensation, wide limits, speed 10, the whole gain, the sky.
	var numbers := PackedFloat32Array([KEY, 0.0, -20.0, 20.0, 10.0, 1.0, SKY]).to_byte_array()
	var params := rd.storage_buffer_create(numbers.size(), numbers)
	var sampler := rd.sampler_create(RDSamplerState.new())
	var image := _uniform(RenderingDevice.UNIFORM_TYPE_IMAGE, 0, [color_rid])
	var sampled := _uniform(RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 4, [sampler, depth_rid])
	var reduce_set := rd.uniform_set_create([image, _buffer(logs, 1), _buffer(ev, 2), _buffer(params, 3), sampled], reduce_shader, 0)
	var law_set := rd.uniform_set_create([_buffer(logs, 0), _buffer(ev, 1), _buffer(params, 2)], law_shader, 0)
	var reduce_pipeline := rd.compute_pipeline_create(reduce_shader)
	var law_pipeline := rd.compute_pipeline_create(law_shader)

	var push := PackedFloat32Array([0, 1, 0, 0]).to_byte_array()  # reads EV slot 0, writes 1
	var list := rd.compute_list_begin()
	rd.compute_list_bind_compute_pipeline(list, reduce_pipeline)
	rd.compute_list_bind_uniform_set(list, reduce_set, 0)
	rd.compute_list_set_push_constant(list, push, PUSH_FLOATS * 4)
	rd.compute_list_dispatch(list, CELLS / WORK_TILE, CELLS / WORK_TILE, 1)
	rd.compute_list_add_barrier(list)
	rd.compute_list_bind_compute_pipeline(list, law_pipeline)
	rd.compute_list_bind_uniform_set(list, law_set, 0)
	rd.compute_list_set_push_constant(list, push, PUSH_FLOATS * 4)
	rd.compute_list_dispatch(list, 1, 1, 1)
	rd.compute_list_end()
	rd.submit()
	rd.sync()

	var mean := _mean(points)
	var error := 0.5 * (log(KEY + KEY_FLOOR) - log(mean + KEY_FLOOR)) / log(2.0)
	var step := 10.0 * minf(absf(error), 0.5) * error
	var want := step if absf(step) < absf(error) else error
	var got := rd.buffer_get_data(ev).to_float32_array()[1]
	print("%s: mean %.5f -> ev %.5f want %.5f" % [tag, mean, got, want])
	check(absf(got - want) <= TOLERANCE_EV, "%s: EV %.5f, want %.5f" % [tag, got, want])
	for rid: RID in [reduce_set, law_set, reduce_pipeline, law_pipeline, color_rid, depth_rid, sampler, logs, ev, params]:
		rd.free_rid(rid)

func _texture(rd: RenderingDevice, image: Image, format: RenderingDevice.DataFormat, usage: int) -> RID:
	var f := RDTextureFormat.new()
	f.format = format
	f.width = SIDE
	f.height = SIDE
	f.usage_bits = usage | RenderingDevice.TEXTURE_USAGE_CAN_UPDATE_BIT
	return rd.texture_create(f, RDTextureView.new(), [image.get_data()])

func _uniform(type: RenderingDevice.UniformType, binding: int, rids: Array) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = type
	u.binding = binding
	for rid: RID in rids:
		u.add_id(rid)
	return u

func _buffer(buffer: RID, binding: int) -> RDUniform:
	return _uniform(RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER, binding, [buffer])
