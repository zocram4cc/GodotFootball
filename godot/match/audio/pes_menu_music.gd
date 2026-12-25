extends Node
## The songs behind PES's menus: the cues of its playlist "Menu", one after the other from any of them on, with the playlist's pause between.
## INF: that PES keeps the order; its list says nothing of chance.

const BANK := "BGM_P2P"
const LIST := "Menu"

var _audio: PesAudio
var _songs: Array[Dictionary] = []  # {"cue", "pause_s"}
var _at := 0
var _players: Array[AudioStreamPlayer] = []
var _pause := Timer.new()

func setup(audio: PesAudio) -> void:
	_audio = audio
	_songs = _read_list(_audio.menu_playlist())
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
		player.play()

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

static func _read_list(xml: PackedByteArray) -> Array[Dictionary]:
	var songs := {}  # by Id
	var order: Array[Dictionary] = []
	var parser := XMLParser.new()
	if xml.is_empty() or parser.open_buffer(xml) != OK:
		return order
	var list := ""
	while parser.read() == OK:
		if parser.get_node_type() != XMLParser.NODE_ELEMENT:
			continue
		if parser.get_node_name() == "List":
			list = parser.get_named_attribute_value_safe("ListName")
		elif parser.get_node_name() == "Label":
			var id := parser.get_named_attribute_value_safe("Id")
			if parser.has_attribute("CueName"):
				songs[id] = {"cue": parser.get_named_attribute_value("CueName"), "pause_s": parser.get_named_attribute_value_safe("FadeoutWaitTime").to_int() / 1000.0}
			elif list == LIST and songs.has(id):
				order.append(songs[id])
	return order
