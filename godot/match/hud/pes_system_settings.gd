extends Node
## The player's own settings: picture, sound, and what PES's match screen shows, in PES's list of settings (pes_setting_list.gd). They are kept in
## system.conf (PesSystemFile) and count at once. PES sets the window outside its game, so the words for that are ours.

signal left
signal sounded(cue: String)

const List := preload("res://match/hud/pes_setting_list.gd")
# PES's texts, by number.
const TEXT_TITLE := 0x3A2000D
const TEXT_OFF := 0x6C000B
const TEXT_ON := 0x6C000A
const VOLUME_MOST := 15
const WINDOW_SIZES: Array[Vector2i] = [Vector2i(1280, 720), Vector2i(1600, 900), Vector2i(1920, 1080), Vector2i(2560, 1440), Vector2i(3840, 2160)]
const SCALES: Array[int] = [50, 67, 75, 100]  # percent of the window's lines the match is drawn with
const FULL_SCALE := 3

# Page by page, in PES's order: its title, and its settings by name: the label (a number of PES's, or words of ours), the choices or how far a bar goes,
# and PES's help where it has one.
const SWITCH: Array[int] = [TEXT_OFF, TEXT_ON]
# PES's kinds of camera in its menu's order (0x1425B2B18) and their names (0x140EA0820); without "Player", which follows the man of a pad.
const CAMERAS := {12: 0xE0022, 13: 0xE0023, 7: 0xE001E, 5: 0xE0020, 6: 0xE0021, 0: 0xE001D, 1: 0xE0005, 2: 0xE000A, 3: 0xE001B, 11: 0xE001A, 8: 0xE001F,
		9: 0xE0006, 4: 0x50030}
const DYNAMIC_WIDE := 3
const CAMERA_STEPS := 10
const CAMERA_PAGE := 0xC0087  # Camera Settings
const CAMERA_SETTINGS: Array[String] = ["camera", "camera-zoom", "camera-height", "camera-angle"]
const PAGES := {
	CAMERA_PAGE: {  # the three bars count for the kinds named "custom", as in PES
		"camera": [0xE0000, []],
		"camera-zoom": [0xE000C, CAMERA_STEPS],
		"camera-height": [0x1D0150, CAMERA_STEPS],
		"camera-angle": [0x23005A, CAMERA_STEPS],
	},
	0x31000A: {  # Match Screen Settings
		"radar": [0xC0080, [TEXT_OFF, 0xF0003], 0xCE00F3],
		"plates": [0xC0088, SWITCH, 0xCE0128],
		"names": [0x10021, SWITCH, 0xCE0046],
		"score": [[0xF000A, 0xF000D], SWITCH, 0xCE00F6],  # "Time/Score"
	},
	0x60001: {  # Audio Settings
		"menu-sounds": [0x6002C, VOLUME_MOST, 0xCD0013],
		"music": [0x6000E, VOLUME_MOST, 0xCD0014],
		"commentary": [0x6000C, VOLUME_MOST, 0xCD0015],
		"crowd": [0x6002D, VOLUME_MOST, 0xCD0016],
		"announcer": [0x6002E, VOLUME_MOST, 0xCD0017],
		"stadium-music": [0x6002F, VOLUME_MOST, 0xCD0018],
		"pitch-sounds": [0x60030, VOLUME_MOST, 0xCD0019],
	},
	0x310033: {  # Video Settings
		"full-screen": ["Full Screen", SWITCH],
		"window": ["Window Size", WINDOW_SIZES],
		"scale": [0x310038, SCALES],
		"smooth": ["Anti-Aliasing", SWITCH],
		"obscurance": [0x31003C, SWITCH],
		"shadows": [0x31003D, SWITCH],
		"turf": [0x310043, SWITCH],
	},
}
const FIRST := {"camera": DYNAMIC_WIDE, "camera-zoom": 2, "camera-height": 2, "camera-angle": 0, "full-screen": 0, "window": 2, "scale": FULL_SCALE}  # the others start switched on, and at full volume
# The categories of PES's mixer behind each volume; INF: by their names.
const CATEGORIES := {
	"commentary": ["DefVol_Commentary"], "music": ["DefVol_Menu_Music"], "menu-sounds": ["DefVol_Menu_SFX"],
	"crowd": ["DefVol_Chant", "DefVol_Chant_Base", "DefVol_Cheers"], "announcer": ["DefVol_SA"], "stadium-music": ["DefVol_Stadium_Music"],
	"pitch-sounds": ["DefVol_Ingame_SE", "DefVol_PlayerVoice"],
}
const PARTS := {"score": [PesMatchHud.SCORE], "radar": [PesMatchHud.RADAR], "plates": PesMatchHud.PLATES, "names": [PesMatchHud.TAGS]}

var _scene: Node
var _list := List.new()
var _lists := PesMatchLists.new()
var _values := {}
var _file: PesSystemFile
var _page := 0  # the title of the open one; 0: the first page, with the others' names
var _first := 0  # the page it was opened on, which leads back out

func _init() -> void:
	for page: Dictionary in PAGES.values():
		for setting: String in page:
			_values[setting] = FIRST.get(setting, VOLUME_MOST if page[setting][1] is int else 1)

func setup(library: PesLibrary, scene: Node, file: PesSystemFile) -> Error:
	_scene = scene
	_file = file
	for setting: String in _values:
		var said := file.value(setting)
		if not said.is_empty():
			_values[setting] = int(said)
	add_child(_list)
	var err := _list.setup(library)
	if err == OK:
		err = _lists.open(library)
	_list.layer = List.UPPER_LAYER
	_list.changed.connect(_change)
	_list.taken.connect(func(row: Dictionary) -> void: _open_page(row["page"]))
	_list.left.connect(_go_back)
	_list.sounded.connect(sounded.emit)
	return err

func open(page := 0) -> void:
	_first = page
	_open_page(page)

func on(setting: String) -> bool:
	return _values[setting] == 1

func _most(setting: String) -> int:
	if setting == "camera":
		return CAMERAS.size() - 1
	for page: Dictionary in PAGES.values():
		if page.has(setting):
			return page[setting][1] if page[setting][1] is int else page[setting][1].size() - 1
	return 0

func _open_page(page: int) -> void:
	var before := PAGES.keys().find(_page)
	_page = page
	var rows: Array[Dictionary] = []
	if page == 0:
		for title: int in PAGES:
			rows.append({"label": _lists.text(title), "page": title})
		_list.open(_lists.text(TEXT_TITLE), rows, before)
		return
	for setting: String in PAGES[page]:
		var label: Variant = PAGES[page][setting][0]
		var choices: Variant = CAMERAS.values() if setting == "camera" else PAGES[page][setting][1]
		var row := {"label": _label(label), "setting": setting, "at": _values[setting]}
		if PAGES[page][setting].size() > 2:
			row["help"] = _lists.text(PAGES[page][setting][2])
		if choices is int:
			row["most"] = choices
		else:
			row["options"] = choices.map(_words.bind(choices))
		rows.append(row)
	_list.open(_lists.text(page), rows)

func _label(label: Variant) -> String:
	if label is Array:
		return "/".join(label.map(func(text: int) -> String: return _lists.text(text)))
	return label if label is String else _lists.text(label)

func _words(choice: Variant, among: Array) -> String:
	if choice is Vector2i:
		return "%d x %d" % [choice.x, choice.y]
	return "%d%%" % choice if among == SCALES else _lists.text(choice)

func _go_back() -> void:
	if _page != _first:
		_open_page(_first)
		return
	_list.close()
	left.emit()

func _change(row: Dictionary) -> void:
	_values[row["setting"]] = row["at"]
	apply(row["setting"])
	if _file.put(row["setting"], str(row["at"])) != OK:
		push_warning("system.conf is not written: %s stays for this run only" % row["setting"])

## All of them, once what they are for stands.
func apply_all() -> void:
	for setting: String in _values:
		apply(setting)
	if _drawn_for_a_player():
		Engine.max_fps = int(_file.value("frame-limit"))  # "" and 0: none
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED if _file.value("vsync") == "0" else DisplayServer.VSYNC_ENABLED)

# A film or a run without a window keeps Godot's own.
func _drawn_for_a_player() -> bool:
	return DisplayServer.get_name() != "headless" and not OS.has_feature("movie")

func apply(setting: String) -> void:
	var window := _scene.get_window()
	match setting:
		"full-screen", "window": _shape_window(window)
		"scale": window.scaling_3d_scale = SCALES[_values["scale"]] / 100.0
		"smooth": window.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA if on("smooth") else Viewport.SCREEN_SPACE_AA_DISABLED
		"obscurance": _scene.show_obscurance(on("obscurance"))
		"shadows": _scene.show_shadows(on("shadows"))
		"turf": _scene.show_turf(on("turf"))
		_ when setting in CAMERA_SETTINGS: _scene.set_match_camera(camera_order())
		_ when CATEGORIES.has(setting): _scene.set_volume(CATEGORIES[setting], _values[setting] / float(VOLUME_MOST))
		_ when PARTS.has(setting): _scene.show_hud_parts(PARTS[setting], on(setting))

## apps/pes_match_coach.hpp
func camera_order() -> String:
	return "camera %d %d %d %d" % [CAMERAS.keys()[_values["camera"]], _values["camera-zoom"], _values["camera-height"], _values["camera-angle"]]

func _shape_window(window: Window) -> void:
	if not _drawn_for_a_player():
		return
	window.mode = Window.MODE_FULLSCREEN if on("full-screen") else Window.MODE_WINDOWED
	if not on("full-screen"):
		window.size = WINDOW_SIZES[_values["window"]]
