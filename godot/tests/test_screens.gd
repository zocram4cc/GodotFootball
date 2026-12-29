extends SceneTree
## The score on the stadium's screens reads right: the digit quads of the install's tv template, filled with pes_screens.gd's cells and read from left to
## right, show each side's goals. Exit 0/1, 77 skipped.

const SKIP := 77
const Screens := preload("res://match/pes_screens.gd")
const TEMPLATE := "Asset/model/bg/st029/tv/tv_template_st029_basic.json"
const SHOWN: Array[String] = ["match_score_large", "score_large", "match_score_small", "score_small"]
const SCORES: Array[Vector2i] = [Vector2i(0, 0), Vector2i(4, 3), Vector2i(12, 7), Vector2i(3, 10), Vector2i(99, 99)]

var failures := 0

func _init() -> void:
	var root := OS.get_environment("PES21_ROOT")
	if root.is_empty():
		print("SKIP: PES21_ROOT not set")
		quit(SKIP)
		return
	var library := PesLibrary.new()
	if library.open(root) != OK:
		printerr("FAIL: library opens")
		quit(1)
		return
	var templates: Dictionary = JSON.parse_string(library.read(TEMPLATE).get_string_from_utf8())["templates"]
	for name in SHOWN:
		for goals in SCORES:
			var read := _read_score(templates[name], goals)
			if read != [str(goals.x), str(goals.y)]:
				failures += 1
				printerr("FAIL: %s shows %s for %d-%d" % [name, read, goals.x, goals.y])
	print("screens: %d failure(s)" % failures)
	quit(1 if failures > 0 else 0)

# The home side's digits (left of the middle) and the away side's, as a viewer reads them.
func _read_score(quads: Array, goals: Vector2i) -> Array:
	var digits := []  # [left edge, text]
	for quad: Dictionary in quads:
		var cell := Screens.digit_cell(quad["material"], goals)
		if cell >= 0 and cell != Screens.BLANK:
			digits.append([quad["vertices"][0][0], str(cell)])
	digits.sort_custom(func(a: Array, b: Array) -> bool: return a[0] < b[0])
	var home := ""
	var away := ""
	for digit: Array in digits:
		if digit[0] < 0.5:
			home += digit[1]
		else:
			away += digit[1]
	return [home, away]
