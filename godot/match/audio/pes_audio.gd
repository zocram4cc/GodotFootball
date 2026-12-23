extends Node
## PES's sounds in its match: after every logic frame, the cues PES's condition trees pick from that frame's events (PesAudio).
## --sound-log prints each cue with its match frame and the drawn frame it started in (a movie writer's .wav runs at those).

## The camera is the listener. A sound this far off is heard at its own level; it falls with the distance from there.
const FULL_LEVEL_M := 30.0
## The crowd's waves are recorded near full scale and PES mixes them down on its own buses (PES2021.acf), whose levels are not
## decoded: this much keeps the goal's roar over the ambience from clipping.
const CROWD_LEVEL_DB := -9.0

var _audio := PesAudio.new()
var _match: PesMatch
var _log := false

func start(scene: Node) -> void:
	if _audio.load(scene.library) != OK:
		return
	_match = scene.pes_match
	_log = scene.args.has("sound-log")
	scene.add_child(self)
	for wave: AudioStreamWAV in _audio.bed():
		_play(wave, null)

## Returns the names of the cues of this logic frame: PES's crowd animation answers them too.
func logic_frame() -> PackedStringArray:
	var cues := PackedStringArray()
	if _match == null:
		return cues
	for sound: Dictionary in _audio.frame(_match):
		cues.append(sound.cue)
		for wave: AudioStreamWAV in sound.waves:
			_play(wave, sound.position)
		if _log:
			print("SOUND frame %d cue %s waves %d drawn %d" % [_match.frame_number(), sound.cue, sound.waves.size(), Engine.get_process_frames()])
	return cues

## A position of null is the crowd all around.
func _play(wave: AudioStreamWAV, position: Variant) -> void:
	var player: Node
	if position == null:
		var around := AudioStreamPlayer.new()
		around.volume_db = CROWD_LEVEL_DB
		player = around
	else:
		var at := AudioStreamPlayer3D.new()
		at.unit_size = FULL_LEVEL_M
		at.attenuation_filter_cutoff_hz = 20500.0  # no muffling with distance: PES's cues carry their own sound
		at.position = position
		player = at
	player.stream = wave
	player.autoplay = true
	player.finished.connect(player.queue_free)
	add_child(player)
