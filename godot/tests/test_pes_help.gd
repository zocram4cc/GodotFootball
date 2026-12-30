extends SceneTree
## PES's page Help (match/hud/pes_help.gd) over the install: the ways into and out of its lists, the turn from one command to the next, and that no text
## keeps a button's tag or a place to fill. Exit 0/1, 77 skipped.

const Help := preload("res://match/hud/pes_help.gd")
const SKIP := 77

var failures := 0
var gone := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _init() -> void:
	var root_dir := OS.get_environment("PES21_ROOT")
	if root_dir.is_empty():
		print("SKIP: PES21_ROOT not set")
		quit(SKIP)
		return
	var library := PesLibrary.new()
	var help := Help.new()
	get_root().add_child(help)
	check(library.open(root_dir), OK, "the install")
	check(help.setup(library), OK, "the page")
	help.left.connect(func() -> void: gone += 1)
	help.open(5)
	check(help.rows().size(), 2, "the command list and the tips")

	help._confirm()
	check(help.rows().size(), 6, "the command list's categories")
	var unresolved := PackedStringArray()
	var told := 0
	# Every command of every category and set piece, through the page's own ways.
	for category in 6:
		var page := help.headline()
		help._move(0, category - help._cursor)
		help._confirm()
		var entries := help.rows().size()
		for row in entries:
			help._move(0, row - help._cursor)
			help._confirm()
			var names := 1
			if category == Help.SET_PIECES:
				names = help.rows().size()
			for i in names:
				if category == Help.SET_PIECES:
					help._move(0, i - help._cursor)
					help._confirm()
				var body := help.explanation()
				told += 1
				if body.is_empty() or body.contains("\u0011") or body.contains("%s") or help.subtitle().is_empty():
					unresolved.append("%s: %s" % [help.subtitle(), body])
				help._return()
				check(help._cursor, i if category == Help.SET_PIECES else row, "back where the command was chosen")
			if category == Help.SET_PIECES:
				help._return()
		help._return()
		check(help._cursor, category, "back on the category left")
		check(help.headline(), page, "the categories' title again")
	check(unresolved, PackedStringArray(), "every command says something and keeps no tag")
	check(told, Help.COMMANDS, "every command is reached once")

	help._return()
	help._move(0, 1)
	help._confirm()
	var tips := help.rows().size()
	check(tips > Help.ROWS_SHOWN, true, "more tips than rows")
	help._move(0, -1)
	check(help._cursor, tips - 1, "the list goes round")
	check(help._first, tips - Help.ROWS_SHOWN, "and the window follows")
	help._confirm()
	help._press_other(KEY_PAGEDOWN)  # past the last tip: the first command again
	check(help.subtitle(), help._lists.text(help._lists.words(Help.COMMAND_NAMES, 1)[0]), "the command after the last tip")
	help._return()
	check(help._cursor, 0, "back in that command's category")
	help._return()
	help._return()
	help._return()
	check(gone, 1, "the page is left once, from its top")
	check(help.visible, false, "and is gone")

	# Defending says which way one plays, except with the two upright cameras (0x1404CD7B0).
	var titles := PackedStringArray()
	for camera: int in [5, Help.UPRIGHT_CAMERAS[0]]:
		help.open(camera)
		help._confirm()
		help._move(0, 2)
		help._confirm()
		titles.append(help.headline())
	check(titles[0].contains(":") and not titles[1].contains(":"), true, "Defence's title by the camera: %s" % titles)
	quit(mini(failures, 1))
