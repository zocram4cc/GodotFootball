extends CanvasLayer
## Says on the screen what keeps the match from starting, in one sentence each; any key ends the game. PES's own films and letters may be what is
## missing, so the letters are Godot's.

const HOW := "README.md, \"From checkout to a running match\", says where each part comes from.\nPress any key to leave."
const LAYER := 128  # above every page
const SIZE := 28
const EXE := "PES2021.exe"
const DATA := "Data"
const EXIT_CODE := 2

## What can be seen without starting anything; "" when nothing is missing.
static func of(root: String, state: String, image: String, program: String) -> String:
	if root.is_empty():
		return "No PES 2021 folder is named: start with  -- --pes21-root DIR"
	if not FileAccess.file_exists(root.path_join(EXE)) or not DirAccess.dir_exists_absolute(root.path_join(DATA)):
		return "This is not PES 2021's folder, it lacks %s or %s:\n%s" % [EXE, DATA, root]
	if state.is_empty():
		return "No start state is named: start with  --pes-state DIR  or set PES_STATE"
	if not DirAccess.dir_exists_absolute(state):
		return "The start state does not exist:\n%s" % state
	if image.is_empty():
		return "No program image is named: start with  --pes-image FILE  or set PES_EXE"
	if not FileAccess.file_exists(image):
		return "The program image does not exist:\n%s" % image
	if not FileAccess.file_exists(program):
		return "The match program is not built yet:\n%s" % program
	return ""

## What the match program says when it is asked for its menus and ends at once.
static func told_by(program: String, state: String, image: String) -> String:
	var told: Array = []
	OS.execute(program, [state, image, "--menu"], told, true)
	var lines := String(told[0]).strip_edges().split("\n")
	return "The match program cannot start from this state and image:\n%s\n%s\n%s" % [lines[-1], state, image]

func tell(trouble: String) -> void:
	push_error(trouble)
	if DisplayServer.get_name() == "headless":
		get_tree().quit(EXIT_CODE)
		return
	layer = LAYER
	var black := ColorRect.new()
	black.color = Color.BLACK
	black.set_anchors_preset(Control.PRESET_FULL_RECT)
	add_child(black)
	var text := Label.new()
	text.text = trouble + "\n\n" + HOW
	text.add_theme_font_size_override("font_size", SIZE)
	text.set_anchors_preset(Control.PRESET_FULL_RECT)
	text.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	text.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	add_child(text)

func _unhandled_input(event: InputEvent) -> void:
	if event.is_pressed() and (event is InputEventKey or event is InputEventMouseButton):
		get_tree().quit(EXIT_CODE)
