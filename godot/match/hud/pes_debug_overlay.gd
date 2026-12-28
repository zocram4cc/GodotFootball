extends CanvasLayer
## What PES's match is doing, in small print over everything: F3 switches it, `--debug` starts with it on. Ours, not PES's.

const LAYER := 100  # above PES's HUD
const FONT_SIZE := 13
const MARGIN := Vector2(12, 150)  # below the scoreboard
const KMH_PER_MS := 3.6
const LOGIC_HZ := 54.0
const JUMP_M := 2.0  # further than a ball flies in a logic frame: it was placed
const OWNER_STATES := {0x10: "play", 0x11: "replay"}  # game_mode::MatchListener, INF: named after what they show
# A scene's loading steps, INF likewise.
const SCENE_STEPS := {2: "loading", 4: "ready", 5: "starting", 6: "playing", 7: "ending"}

var _match: PesMatch
var _label := Label.new()
var _last_ball := Vector3.INF
var _last_frame := -1
var _speed_kmh := 0.0

var _key := KEY_F3

func setup(of: PesMatch, on: bool, key: Key = KEY_F3) -> void:
	_match = of
	_key = key
	layer = LAYER
	visible = on
	_label.position = MARGIN
	_label.add_theme_font_size_override("font_size", FONT_SIZE)
	_label.add_theme_color_override("font_outline_color", Color.BLACK)
	_label.add_theme_constant_override("outline_size", 5)
	add_child(_label)

func _unhandled_key_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == _key:
		visible = not visible

func _process(_delta: float) -> void:
	if not visible or _match == null:
		return
	_measure_ball()
	_label.text = "\n".join(lines(_match.debug(), _match.hud(), _match.frame_number(), _match.ball_position(1.0), _speed_kmh, Engine.get_frames_per_second()))

func _measure_ball() -> void:
	var frame := _match.frame_number()
	if frame == _last_frame:
		return
	var ball := _match.ball_position(1.0)
	var way := ball.distance_to(_last_ball) if _last_ball.is_finite() else 0.0
	var frames := maxi(frame - _last_frame, 1)
	if way < JUMP_M * frames:
		_speed_kmh = way / frames * LOGIC_HZ * KMH_PER_MS
	_last_ball = ball
	_last_frame = frame

static func lines(d: Dictionary, hud: Dictionary, frame: int, ball: Vector3, speed_kmh: float, fps: float) -> PackedStringArray:
	var sides: Array = hud["sides"]
	var out := PackedStringArray([
		"frame %d   clock %d:%02d   period %d" % [frame, hud["minute"], hud["second"], d["period"]],
		"PES: %s (state 0x%02X step %d)" % [OWNER_STATES.get(d["owner_state"], "other"), d["owner_state"], d["owner_step"]],
	])
	if d["replay"]:
		out.append("replay: angle %d, state %d" % [d["replay_angle"] + 1, d["replay_state"]])
	if d["scene"]:
		out.append("scene: %s, %s (step %d)" % [String(d["scene_file"]).get_file(), SCENE_STEPS.get(d["scene_step"], "other"), d["scene_step"]])
	if d["waiting"] > 0:
		out.append("waiting for %d files: %s" % [d["waiting"], d["waiting_file"]])
	if d["lacking_file"] != "":
		out.append("not in the install: %s" % d["lacking_file"])
	out.append("ball %.1f %.1f %.1f m   %.0f km/h" % [ball.x, ball.y, ball.z, speed_kmh])
	out.append("control: %s | %s" % [_man(sides[0]), _man(sides[1])])
	out.append("Godot %.0f fps   pes_match %.1f ms a frame" % [fps, d["frame_ms"]])
	out.append("commit %s" % d["commit"] if d["commit"] == d["drawn_by"] else "commit %s, drawn by %s" % [d["commit"], d["drawn_by"]])
	return out

static func _man(side: Dictionary) -> String:
	return "%s %d" % [side["man_name"], side["man_number"]] if side["man_number"] >= 0 else "-"
