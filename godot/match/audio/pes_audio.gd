extends Node
## PES's sounds in its match: every sound PES starts, changes and stops is one here, by PES's handle (PesAudio.events).
## --sound-log prints each cue with its match frame and the drawn frame it started in (a movie writer's .wav runs at those).

## The camera is the listener: a sound on the pitch pans to its side. PES sets how far its sources carry from its code, which
## is not read; no fade with distance stands in for it (a fade over our camera's 50-70 m put the ball's kicks under the crowd).

const SILENT_DB := -80.0
const MENU_BANKS: PackedStringArray = ["SE_System", "SE_Mode"]

var _audio := PesAudio.new()
var _music := preload("res://match/audio/pes_menu_music.gd").new()
var highlights := preload("res://match/audio/pes_menu_music.gd").new()  # what plays under PES's highlights
var _match: PesMatch
var _log := false
var _running := {}  # PES's handle -> its waves' players

func start(scene: Node) -> void:
	if _audio.load(scene.library) != OK:
		return
	_match = scene.pes_match
	_log = scene.args.has("sound-log")
	scene.add_child(self)
	add_child(_music)
	_music.setup(_audio)
	highlights.list = "Highlight"
	add_child(highlights)
	highlights.setup(_audio)

## One of the sounds of PES's menus.
func menu_sound(cue: String) -> void:
	for bank in MENU_BANKS:
		var sound := _audio.menu_sound(bank, cue)
		if not sound.get("waves", []).is_empty():
			_play_all(sound)
			return

## The songs behind the menus.
func menu_music(on: bool) -> void:
	_music.play(on)

## How loud the player wants some categories of PES's mixer (PES2021.acf), 0 to 1.
func set_volume(categories: Array, level: float) -> void:
	for category: String in categories:
		_audio.set_volume(category, level)
	for handle: int in _running:
		var players := _alive(handle)
		var volumes: PackedFloat32Array = _audio.volumes(handle)
		for i in mini(players.size(), volumes.size()):
			if players[i] != null:
				players[i].volume_db = maxf(linear_to_db(volumes[i]), SILENT_DB)
	_music.follow_volume()
	highlights.follow_volume()

## The match's sounds stand still with it.
func pause(on: bool) -> void:
	for handle: int in _running:
		for player: Node in _alive(handle):
			if player != null:
				player.stream_paused = on

## Returns the names of the cues of this logic frame: PES's crowd animation answers them too.
func logic_frame() -> PackedStringArray:
	var cues := PackedStringArray()
	if _match == null:
		return cues
	for event: Dictionary in _audio.events(_match):
		if event.do == "start":
			cues.append(event.cue)
		_follow(event)
	return cues

func _print(sound: Dictionary) -> void:
	if _log:
		print("SOUND frame %d cue %s waves %d drawn %d volumes %s" % [_match.frame_number(), sound.cue, sound.waves.size(), Engine.get_process_frames(), sound.volumes])

## One thing PES's sound did.
func _follow(event: Dictionary) -> void:
	match event.do:
		"start":
			_print(event)
			var players := _play_all(event)
			_running[event.handle] = players
			if event.fade_ms > 0:
				for player: Node in players:
					var level: float = player.volume_db
					player.volume_db = SILENT_DB
					_fade(player, level, event.fade_ms)
		"volume":
			var players: Array = _alive(event.handle)
			for i in players.size():
				if players[i] != null:
					_fade(players[i], linear_to_db(event.volumes[i]), event.fade_ms)
		"stop":
			if _log:
				print("SOUND frame %d stop %d over %d ms" % [_match.frame_number(), event.handle, event.fade_ms])
			for player: Node in _alive(event.handle):
				if player != null:
					_fade(player, SILENT_DB, event.fade_ms).tween_callback(player.queue_free)
			_running.erase(event.handle)

## The sound's players, null for one whose wave has ended.
func _alive(handle: int) -> Array:
	return _running.get(handle, []).map(func(player: Variant) -> Variant: return player if is_instance_valid(player) else null)

## Fades as a level does, not as decibels do.
func _fade(player: Node, to_db: float, ms: int) -> Tween:
	if player.has_meta("fade"):
		player.get_meta("fade").kill()
	var tween := player.create_tween()
	player.set_meta("fade", tween)
	tween.tween_method(func(level: float) -> void: player.volume_db = maxf(linear_to_db(level), SILENT_DB),
			db_to_linear(player.volume_db), db_to_linear(to_db), ms / 1000.0)
	return tween

## Every wave of a sound at the level PES's mixer gives it; also those it has at nothing now, for PES may turn them up.
func _play_all(sound: Dictionary) -> Array:
	var players := []
	for i in sound.waves.size():
		players.append(_play(sound.waves[i], sound.volumes[i], sound.position))
	return players

## A position of null is the crowd all around.
func _play(wave: AudioStream, volume: float, position: Variant) -> Node:
	var player: Node
	if position == null:
		player = AudioStreamPlayer.new()
	else:
		var at := AudioStreamPlayer3D.new()
		at.attenuation_model = AudioStreamPlayer3D.ATTENUATION_DISABLED
		at.attenuation_filter_cutoff_hz = 20500.0  # no muffling either
		at.position = position
		player = at
	player.volume_db = maxf(linear_to_db(volume), SILENT_DB)
	player.stream = wave
	player.autoplay = true
	player.finished.connect(player.queue_free)
	add_child(player)
	return player
