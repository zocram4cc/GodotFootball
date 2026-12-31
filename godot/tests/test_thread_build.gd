extends SceneTree
## A thread builds what stands in the stadium without waiting for the main thread's pictures: what asks the renderer for an answer gets it once a picture,
## as copying a material by Resource.duplicate() does, and at 60 pictures a second that made the loading page last half a minute.
## What it built leaves no node behind when it is freed.
## Exit 0 pass, 1 fail, 77 skipped.

const SKIP := 77
const STADIUM := 29
const OFFICIAL_KIT := "common/character0/model/character/uniform/team/referee/referee_DEF_1.bin"
const PICTURES_A_SECOND := 10
const MOST_PICTURES := 400  # the build takes one or two, on a PC with twice as many jobs as cores over 100; with a copy by duplicate() it waited 1700

var _task := -1
var _from := 0
var _orphans := 0.0  # before the thread built
var _failed := false
var _built: Array[Node] = []


func _init() -> void:
	var install := OS.get_environment("PES21_ROOT")
	if install.is_empty():
		print("SKIP: PES21_ROOT not set")
		quit(SKIP)
		return
	var library := PesLibrary.new()
	if library.open(install) != OK:
		printerr("FAIL: library opens")
		quit(1)
		return
	preload("res://match/pes_scene_objects.gd").new().setup(library)  # loads the shaders, as the match does before a thread builds
	Engine.max_fps = PICTURES_A_SECOND
	_orphans = Performance.get_monitor(Performance.OBJECT_ORPHAN_NODE_COUNT)
	_task = WorkerThreadPool.add_task(_build.bind(library))


# The stadium, the crowd, the staff with their banners and a man, as the match builds them behind its loading page.
func _build(library: PesLibrary) -> void:
	_built.append(PesModelBuilder.new().build_stadium(library, STADIUM, 0, false, 711))
	_built.append(PesAudienceBuilder.new().build(library, STADIUM, 0, 0, PackedInt32Array([711, 0, 701, 0])))
	var staff := PesStaff.new()
	if staff.build(library, STADIUM):
		staff.add_banners(library, STADIUM, PackedInt32Array([711, 701]), PackedColorArray([Color.RED, Color.BLUE, Color.GREEN, Color.WHITE]),
				PackedInt32Array([1, 1]))
	_built.append(staff)
	_built.append(PesCharacterBuilder.new().build_official(library, 1, OFFICIAL_KIT, false))


func _process(_delta: float) -> bool:
	if _task < 0:
		return false
	if _from == 0:
		_from = Engine.get_process_frames()
	if not _failed and Engine.get_process_frames() - _from > MOST_PICTURES:
		_failed = true
		printerr("FAIL: the thread is still building after %d pictures" % MOST_PICTURES)
		Engine.max_fps = 0  # so that it ends
	if not WorkerThreadPool.is_task_completed(_task):
		return false
	WorkerThreadPool.wait_for_task_completion(_task)
	print("built in %d pictures" % (Engine.get_process_frames() - _from))
	for node: Node in _built:
		if node == null or node.get_child_count() == 0:
			printerr("FAIL: a part is missing")
			_failed = true
		if node != null:
			node.free()
	var left := Performance.get_monitor(Performance.OBJECT_ORPHAN_NODE_COUNT) - _orphans
	if left > 0:
		_failed = true
		printerr("FAIL: %d nodes left behind" % left)
	quit(1 if _failed else 0)
	return false
