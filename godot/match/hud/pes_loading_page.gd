extends "res://match/hud/pes_menu_page.gd"
## PES's page while a match loads (0x140E4AB10): a tip of the game in its window over the menus' background, another every twelve seconds. Tips and background are
## the install's own, so a pack's come by themselves. The page comes over the menu and goes into black, as PES's (its picture of 27-12-26).

const FILM := "loading"
const BALL := "ball"  # turns at the foot while PES waits (menusystem::WaitingSign, 0x140E4AF60)
const TIPS := 0x1434C2590  # when it may be shown, its headline, its text
const TIP_COUNT := 0xFD
const TIP_WORDS := 3
const NOT_WRITTEN := "NoString"  # what the 4cc pack leaves in the places it has no tip for
const TEXT_HEADLINE := 0x6C013B
const TIP_STANDS_MS := 12000  # 0x140E4AD7D
const TIP_AWAY_MS := 1500     # 0x140E4AD0E
const BODY_WIDTH := 1338.0  # of "text_body"
const BODY_RAISED := Vector2(0, -20)  # by PES's picture
const HEADLINE_SCALE := 0.6  # INF: by the width of a headline in PES's picture
const FADE_FRAMES := 31  # "frameOutProceed" of the film, 32 to 63

signal stands  # wholly there
signal gone

var _tips: Array[PackedInt32Array] = []  # headline, text
var _headline := 0  # of the last tip
var _turns_ms := 0
var _tip_is_up := false
var _fades := 0
var _comes := 0

func setup(library: PesLibrary) -> Error:
	var err := _open_films(library)
	if err == OK:
		err = _menu.add_film("background", FOLDER % "system/systemBgTexture", "systemBgTexture")
	if err == OK:
		err = _menu.set_sheet("background", "bg", FOLDER % MATCH_BACKGROUND)
	if err == OK:
		err = _menu.add_film(FILM, FOLDER % "system/loadingBg", "loadingBg")
	if err == OK:
		err = _menu.add_film(BALL, FOLDER % "system/firstBind", "cmnLoadingSet")
	if err != OK:
		return err
	_add_headline(FILM, _lists.text(TEXT_HEADLINE))
	_menu.move_clip(FILM, "text_body", BODY_RAISED)
	var words: PackedInt32Array = _lists.words(TIPS, TIP_COUNT * TIP_WORDS)
	for i in TIP_COUNT:
		var tip := words.slice(i * TIP_WORDS + 1, (i + 1) * TIP_WORDS)
		if _lists.text(tip[1]) not in ["", NOT_WRITTEN]:
			_tips.append(tip)
	return OK if not _tips.is_empty() else ERR_DOES_NOT_EXIST

func open() -> void:
	visible = true
	_fades = 0
	_comes = FADE_FRAMES
	_canvas.modulate.a = 1.0
	_menu.play("background", "bg_fadeIn")
	_menu.play(FILM, "frameInProceed")
	_menu.play(BALL, "fade_in")
	_show_tip()

## Goes into what stands behind it, then tells "gone".
func close() -> void:
	if visible and _fades == 0:
		_fades = FADE_FRAMES
		_menu.play(FILM, "frameOutProceed")

func _tick() -> void:
	if _fades > 0:
		_fades -= 1
		_canvas.modulate.a = _fades / float(FADE_FRAMES)
		if _fades == 0:
			visible = false
			gone.emit()
		return
	if _comes > 0:
		_comes -= 1
		if _comes == 0:
			stands.emit()
	if Time.get_ticks_msec() < _turns_ms:
		return
	if _tip_is_up:
		_menu.play(FILM, "text_hide")
		_tip_is_up = false
		_turns_ms = Time.get_ticks_msec() + TIP_AWAY_MS
	else:
		_show_tip()

# As PES: any of them; the one before it when it has the headline of the last (0x140E4AA4D).
func _show_tip() -> void:
	var at := randi() % _tips.size()
	if _tips[at][0] == _headline:
		at = posmod(at - 1, _tips.size())
	_headline = _tips[at][0]
	_menu.set_text(FILM, "text_headline", _lists.text(_headline), LEFT, HEADLINE_SCALE, MATCH_BOLD, "", _colours[WHITE])
	_menu.set_text(FILM, "text_body", broken(_lists.text(_tips[at][1]), BODY_WIDTH), LEFT, 1.0, PES, "", _colours[WHITE])
	_menu.play(FILM, "text_show")
	_tip_is_up = true
	_turns_ms = Time.get_ticks_msec() + TIP_STANDS_MS

func _input(_event: InputEvent) -> void:
	pass
