extends Node
## The songs behind PES's menus and under its highlights: the cues of a list of its playlist ("Menu", "Highlight"), one after the other from any
## of them on, with the playlist's pause between; a list with OffsetStart begins each song at its Offset.
## INF: that PES keeps the order; its lists say nothing of chance.

signal song(title: String, artist: String)  # one begins

const BANK := "BGM_P2P"

var list := "Menu"  # before setup
var _audio: PesAudio
var _songs: Array[Dictionary] = []  # {"cue", "pause_s", "from_s", "title", "artist"}
var _at := 0
var _players: Array[AudioStreamPlayer] = []
var _pause := Timer.new()

func setup(audio: PesAudio) -> void:
	_audio = audio
	_songs = read_list(_audio.menu_playlist(), list)
	if not _songs.is_empty():
		_at = randi() % _songs.size()
	_pause.one_shot = true
	_pause.timeout.connect(_start)
	add_child(_pause)

func play(on: bool) -> void:
	if on == (not _players.is_empty() or not _pause.is_stopped()):
		return
	if on:
		_start()
		return
	_pause.stop()
	_clear()

func follow_volume() -> void:
	if not _players.is_empty():
		_set_volumes(_audio.menu_sound(BANK, _songs[_at]["cue"])["volumes"])

func _start() -> void:
	if _songs.is_empty():
		return
	var sound := _audio.menu_sound(BANK, _songs[_at]["cue"])
	for wave: AudioStream in sound.get("waves", []):
		var player := AudioStreamPlayer.new()
		player.stream = wave
		add_child(player)
		_players.append(player)
	if _players.is_empty():
		return
	_set_volumes(sound["volumes"])
	_players[0].finished.connect(_go_on)
	for player in _players:
		player.play(_songs[_at]["from_s"])
	song.emit(_songs[_at]["title"], _songs[_at]["artist"])

func _go_on() -> void:
	var pause_s: float = _songs[_at]["pause_s"]
	_clear()
	_at = (_at + 1) % _songs.size()
	_pause.start(maxf(pause_s, get_process_delta_time()))

func _clear() -> void:
	for player in _players:
		player.queue_free()
	_players.clear()

func _set_volumes(volumes: PackedFloat32Array) -> void:
	for i in _players.size():
		_players[i].volume_db = linear_to_db(volumes[i])

static func read_list(xml: PackedByteArray, wanted: String) -> Array[Dictionary]:
	var songs := {}  # by Id
	var order: Array[Dictionary] = []
	var parser := XMLParser.new()
	if xml.is_empty() or parser.open_buffer(xml) != OK:
		return order
	var in_list := ""
	var from_offset := false
	while parser.read() == OK:
		if parser.get_node_type() != XMLParser.NODE_ELEMENT:
			continue
		if parser.get_node_name() == "List":
			in_list = parser.get_named_attribute_value_safe("ListName")
			from_offset = parser.get_named_attribute_value_safe("OffsetStart") == "1"
		elif parser.get_node_name() == "Label":
			var id := parser.get_named_attribute_value_safe("Id")
			if parser.has_attribute("CueName"):
				songs[id] = {"cue": parser.get_named_attribute_value("CueName"),
						"pause_s": parser.get_named_attribute_value_safe("FadeoutWaitTime").to_int() / 1000.0,
						"offset_s": parser.get_named_attribute_value_safe("Offset").to_int() / 1000.0,
						"title": parser.get_named_attribute_value_safe("Title").strip_edges(),
						"artist": parser.get_named_attribute_value_safe("Artist").strip_edges()}
			elif in_list == wanted and songs.has(id):
				var one: Dictionary = songs[id].duplicate()
				one["from_s"] = one["offset_s"] if from_offset else 0.0
				order.append(one)
	return order
