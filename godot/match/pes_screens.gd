extends Node
## The stadium's screens as PES fills them (StadiumTvImpl, 0x1419ED660): what each shows is PES's order (PesMatch.screens()), and a picture of crests
## and score is put together from the quads of the stadium's own tv template in the install, which its tv_condition.xml names (0x1419ECC20).

const SIZE := Vector2i(256, 128)  # 0x1419ED660
# PES's numbers of what a screen shows (0x1419ED660; the names, 0x14020FF90 and 0x1402100C0): off, the live picture, then the templates.
const LIVE := 1
const TEMPLATES: Array[String] = ["", "", "match_large", "match_score_large", "score_large", "match_small", "match_score_small", "score_small"]
const CREST := "common/render/symbol/flag/e_%06d_r_l.png"  # ponytail: which of PES's sizes its screens take is not read
const CONDITION := "common/bg/model/bg/tv/st%03d/tv_condition.xml"
const TEMPLATE := "Asset/model/bg/st%03d/tv/%s.json"
const CELL := 0.25  # of the digits' picture, four to a row (0x142592228)
const BLANK := 15  # its empty cell, which a number without tens shows (0x1419ECC20)

var _library: PesLibrary
var _effect: PesPostEffect  # the live picture
var _materials := {}  # screen number -> its materials
var _drawn := {}  # screen number -> the SubViewport its picture is put together in
var _templates := {}  # name -> quads
var _pictures: Array[Texture2D] = []  # the templates' own, in their order
var _crests: Array[Texture2D] = [null, null]
var _shown := []
var _quads := {}  # screen number -> the template it draws

## materials: the stadium's meta pes_screens (PesModelBuilder).
func setup(library: PesLibrary, stadium_id: int, materials: Array, effect: PesPostEffect) -> void:
	_library = library
	_effect = effect
	for material: ShaderMaterial in materials:
		var screen: int = material.get_shader_parameter("screen")
		_materials.get_or_add(screen, []).append(material)
	var condition := library.read(CONDITION % stadium_id).get_string_from_utf8()
	var pattern := RegEx.create_from_string("pattern=\"([^\"]+)\"").search(condition)
	var file = JSON.parse_string(library.read(TEMPLATE % [stadium_id, pattern.get_string(1)]).get_string_from_utf8()) if pattern else null
	if file == null:
		push_warning("PES's screens of stadium %d have no template: they show the live picture alone" % stadium_id)
		return
	_templates = file["templates"]
	for path: String in file["textures"]:
		var in_cpk := path.trim_prefix("/Assets/pes16/")
		_pictures.append(library.load_texture("Asset/%s/#windx11/%s" % [in_cpk.get_base_dir(), in_cpk.get_file()]))
	for screen: int in _materials:
		var view := SubViewport.new()
		view.size = SIZE
		view.disable_3d = true
		view.render_target_update_mode = SubViewport.UPDATE_DISABLED
		var canvas := Control.new()
		canvas.size = SIZE
		canvas.draw.connect(_paint.bind(canvas, screen))
		view.add_child(canvas)
		add_child(view)
		_drawn[screen] = view

## now: PesMatch.screens(); teams: home's and away's number. Draws only when PES's order, the score or a team changes.
func update(now: Dictionary, teams: Array[int]) -> void:
	var state := [now["modes"], now["goals"], teams]
	if state == _shown:
		return
	_shown = state
	for i in 2:
		_crests[i] = _library.load_texture(CREST % teams[i]) as Texture2D
	var live := false
	for screen: int in _materials:
		var mode: int = now["modes"][screen]
		var picture: Texture2D = null  # off: black
		if mode == LIVE:
			picture = _effect.screen_texture
			live = true
		elif mode > LIVE and _templates.has(TEMPLATES[mode]):
			_quads[screen] = _templates[TEMPLATES[mode]]
			_drawn[screen].render_target_update_mode = SubViewport.UPDATE_ONCE
			_drawn[screen].get_child(0).queue_redraw()
			picture = _drawn[screen].get_texture()
		for material: ShaderMaterial in _materials[screen]:
			material.set_shader_parameter("screen_picture", picture)
	_effect.shows_on_screens = live

func _paint(canvas: Control, screen: int) -> void:
	if not _quads.has(screen):  # the canvas's first draw, before PES has told the screen anything
		return
	canvas.draw_rect(Rect2(Vector2.ZERO, SIZE), Color.BLACK)  # 0xFF000000 (0x1419ECA80)
	var goals: Vector2i = _shown[1]
	for quad: Dictionary in _quads[screen]:
		var texture: Texture2D
		var number := int(quad["texture"])
		var material: String = quad["material"]
		if number >= 0:
			texture = _pictures[number]
		else:
			texture = _crests[1 if material == "tv_emb_a" else 0]
		if texture == null:
			continue
		# A vertex is x, y, z, u, v with y and v up; PES turns both over (0x1419EC360).
		var first: Array = quad["vertices"][0]
		var last: Array = quad["vertices"][3]
		var place := Rect2(Vector2(first[0], 1.0 - last[1]), Vector2(last[0] - first[0], last[1] - first[1]))
		var part := Rect2(Vector2(first[3], 1.0 - last[4]), Vector2(last[3] - first[3], last[4] - first[4]))
		var digit := digit_cell(material, goals)
		if digit >= 0:
			part.position += Vector2(digit % 4, digit / 4) * CELL
		var size := texture.get_size()
		canvas.draw_texture_rect_region(texture, Rect2(place.position * Vector2(SIZE), place.size * Vector2(SIZE)), Rect2(part.position * size, part.size * size))

## The cell of the digits' picture a quad shows (0x1419ECC20), or -1 when it is no digit. The home side's 00 is its ones and 01 its tens; the away
## side's 00 is its first digit and 01 the second, which a number below ten does not have.
static func digit_cell(material: String, goals: Vector2i) -> int:
	var home := goals.x
	var away := goals.y
	match material:
		"tv_score_00_h":
			return home % 10
		"tv_score_01_h":
			return home / 10 if home >= 10 else BLANK
		"tv_score_00_a":
			return away / 10 if away >= 10 else away
		"tv_score_01_a":
			return away % 10 if away >= 10 else BLANK
	return -1
