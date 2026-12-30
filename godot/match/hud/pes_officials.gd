extends RefCounted
## The referee and his assistants, to choose before a match. PES knows its 35 officials by number alone, so the names are this game's own.
## What an official looks like comes from the install, and packs give several numbers the same face: each stays a man of his own.

const RANDOM := 0  # PES's draw for every match, from 25 of them: never 11 to 15, never 26 to 30 (src/pes/officials/draw.hpp)
const POSTS := {"referee": "Referee", "assistant-1": "Assistant Referee 1", "assistant-2": "Assistant Referee 2"}
const HELP := "Choose who referees the match. Random: a new draw for every match."
const NAMES: Array[String] = [  # by number, from 1
	"Justin Time", "Al Offside", "Seymour Fouls", "Red Cardwell", "Warren Ning",
	"Wes L. Blower", "Cal Lapse", "Pete Spott", "Barry Dive", "Noah Penalty",
	"Vern Review", "Ivor Whistle", "Buck Booker", "Mark Distance", "Dusty Cards",
	"Miles Onside", "Flagg Upton", "Stan Dingoff", "Hans Ball", "Bill Board",
	"Grant Advantage", "Chuck Outman", "Neil Nilsson", "Kit Checker", "Drew Match",
	"Arby Trary", "Ray Play", "Otto Position", "Sid Elined", "Con Troversy",
	"Les Goals", "Max Stoppage", "Walt Builder", "Tim Waster", "Frank Lee Blind"]

static func options(post: String, random: String) -> Array:
	return [{"text": random, "set": {post: RANDOM}}] + range(NAMES.size()).map(func(i: int) -> Dictionary:
		return {"text": "%s (%d)" % [NAMES[i], i + 1], "set": {post: i + 1}})
