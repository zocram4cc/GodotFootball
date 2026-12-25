extends PesTurf
## PES's 3D grass in the match scene. Runs after the match has placed the camera and the ball.
## Args: [--no-grass] leaves it out. [--frame-stats] prints the mean frame times once.

const STATS_WARMUP_FRAMES := 120
const STATS_FRAMES := 300

var _match: Node3D
var _stats := false
var _frames := 0
var _start_us := 0
var _gpu_ms := 0.0

func start(scene: Node3D) -> void:
	_match = scene
	process_priority = 1
	scene.add_child(self)
	_stats = scene.args.has("frame-stats")
	if _stats:
		RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
	if not scene.args.has("no-grass") and build(scene.library, scene) != OK:
		push_warning("no 3D grass: no PES pitch in this scene, or the install lacks its files")

func _process(_delta: float) -> void:
	if not _match.turf_on:
		visible = false
	elif _match.ball != null and _match.pes_match.stadium_shown():  # update() shows the grass
		update(get_viewport().get_camera_3d(), _match.ball.global_position)
	if _stats:
		_measure()

func _measure() -> void:
	_frames += 1
	if _frames == STATS_WARMUP_FRAMES:
		_start_us = Time.get_ticks_usec()
	elif _frames > STATS_WARMUP_FRAMES:
		_gpu_ms += RenderingServer.viewport_get_measured_render_time_gpu(get_viewport().get_viewport_rid())
	if _frames == STATS_WARMUP_FRAMES + STATS_FRAMES:
		_stats = false
		print("frame-stats: frame %.2f ms, GPU %.2f ms, primitives %d, tiles %d, size %s" % [
			(Time.get_ticks_usec() - _start_us) / 1000.0 / STATS_FRAMES, _gpu_ms / STATS_FRAMES,
			Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME),
			multimesh.visible_instance_count if multimesh != null and visible else 0, get_viewport().get_visible_rect().size])
