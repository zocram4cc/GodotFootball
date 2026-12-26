extends SceneTree
## What PES's "Individual Match Records" writes in its rows (match/hud/pes_match_records.gd), without an install. Exit 0/1.

const Records := preload("res://match/hud/pes_match_records.gd")

var failures := 0

func check(got: Variant, wanted: Variant, what: String) -> void:
	if got != wanted:
		failures += 1
		printerr("FAIL: %s: %s, not %s" % [what, got, wanted])

func _initialize() -> void:
	var text := func(number: int) -> String:
		return {0x670000: "%d", 0xB011F: "%d (%d)", 0x670095: "%0.1f", 0x360026: "%s m", 0xA0130: "%s km/h "}[number]
	var value := PackedInt32Array()
	var of := PackedInt32Array()
	value.resize(19)
	of.resize(19)
	value[4] = 3
	of[4] = 2
	var man := {"keeper": false, "minutes": 90, "value": value, "of": of, "dribbled_m": 12.34, "speed_kmh": 11.0, "rating": 7.0}
	check(Records.value(man, 4, text), "3 (2)", "shots and those on target")
	check(Records.value(man, 11, text), "90", "time on the pitch")
	check(Records.value(man, 13, text), "12.3 m", "distance dribbled")
	check(Records.value(man, 14, text), "11.0 km/h ", "average speed")
	check(Records.value(man, 18, text), "-", "saves are a keeper's")
	man["keeper"] = true
	check(Records.value(man, 18, text), "0", "a keeper who made none")
	check(Records.rating(man, false), "-", "no rating while the match is on")
	check(Records.rating(man, true), "7.0", "the rating after it")
	print("match records: %d failure(s)" % failures)
	quit(1 if failures else 0)
