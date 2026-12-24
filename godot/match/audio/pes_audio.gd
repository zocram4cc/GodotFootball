extends Node
## PES's sounds in its match: after every logic frame, the cues PES's condition trees pick from that frame's events (PesAudio).
## --sound-log prints each cue with its match frame and the drawn frame it started in (a movie writer's .wav runs at those).

## The camera is the listener: a sound on the pitch pans to its side. PES sets how far its sources carry from its code, which
## is not read; no fade with distance stands in for it (a fade over our camera's 50-70 m put the ball's kicks under the crowd).

var _audio := PesAudio.new()
var _match: PesMatch
var _log := false

func start(scene: Node) -> void:
	if _audio.load(scene.library) != OK:
		return
	_match = scene.pes_match
	_log = scene.args.has("sound-log")
	scene.add_child(self)
	if not _match.own_sound():
		_play_all(_audio.bed(), null)

## Returns the names of the cues of this logic frame: PES's crowd animation answers them too.
func logic_frame() -> PackedStringArray:
	var cues := PackedStringArray()
	if _match == null:
		return cues
	for sound: Dictionary in _audio.frame(_match):
		cues.append(sound.cue)
		_play_all(sound, sound.position)
		if _log:
			print("SOUND frame %d cue %s waves %d drawn %d volumes %s" % [_match.frame_number(), sound.cue, sound.waves.size(), Engine.get_process_frames(), sound.volumes])
	return cues

## Every wave of a sound at the level PES's mixer gives it.
func _play_all(sound: Dictionary, position: Variant) -> void:
	for i in sound.waves.size():
		if sound.volumes[i] > 0.0:
			_play(sound.waves[i], sound.volumes[i], position)

## A position of null is the crowd all around.
func _play(wave: AudioStreamWAV, volume: float, position: Variant) -> void:
	var player: Node
	if position == null:
		var around := AudioStreamPlayer.new()
		around.volume_db = linear_to_db(volume)
		player = around
	else:
		var at := AudioStreamPlayer3D.new()
		at.attenuation_model = AudioStreamPlayer3D.ATTENUATION_DISABLED
		at.attenuation_filter_cutoff_hz = 20500.0  # no muffling either
		at.volume_db = linear_to_db(volume)
		at.position = position
		player = at
	player.stream = wave
	player.autoplay = true
	player.finished.connect(player.queue_free)
	add_child(player)
