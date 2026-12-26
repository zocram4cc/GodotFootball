extends SceneTree
## Which songs PES's playlist names for a list (match/audio/pes_menu_music.gd), without an install. Exit 0/1.

const Music := preload("res://match/audio/pes_menu_music.gd")

const XML := """<?xml version="1.0"?>
<Playlist><CueList Num="2">
<Label CueName="A" Id="1" Title="One " Artist="Them" Offset="29086" FadeoutWaitTime="2000"/>
<Label CueName="B" Id="2" Title="Two" Artist="Those" Offset="1000" FadeoutWaitTime="0"/>
</CueList>
<List ListName="Menu"><Label Id="1"/><Label Id="2"/></List>
<List ListName="Highlight" OffsetStart="1"><Label Id="2"/><Label Id="1"/></List>
</Playlist>"""

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var menu := Music.read_list(XML.to_utf8_buffer(), "Menu")
	check(menu.map(func(s: Dictionary) -> String: return s["cue"]), ["A", "B"], "the menu's list")
	check(menu[0]["from_s"], 0.0, "a menu's song begins at its start")
	var highlights := Music.read_list(XML.to_utf8_buffer(), "Highlight")
	check(highlights.map(func(s: Dictionary) -> String: return s["cue"]), ["B", "A"], "the highlights' list")
	check(highlights[1]["from_s"], 29.086, "a song under the highlights begins at its offset")
	check([highlights[1]["title"], highlights[1]["artist"], highlights[1]["pause_s"]], ["One", "Them", 2.0], "what the bar says, and the pause")
	print("menu music: %d failure(s)" % failures)
	quit(1 if failures else 0)
