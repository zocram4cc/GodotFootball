extends RefCounted
## What PES's menus before a match offer, what is chosen, and the order that makes PES play it (PesMatch.order "match HOME AWAY ...").
## The rows, their choices and texts are PES's own, read from the image of the user's game; docs/re/pes-re-prematch-menu.md 4 and 5.

# Tables of PES's match settings (0x140AD6270) and stadium screen (0x140AB8500): text numbers, unless a unit is named.
const SETTING_LABELS := 0x14267A658
const LEVELS := 0x14267A398
const MINUTES := 0x14267A5E0  # minutes
const OFF_ON_INJURIES := 0x14267A3B0
const CONDITIONS := 0x14267A3B8
const OFF_ON_EXTRA_TIME := 0x14267A3D0
const OFF_ON_SHOOT_OUT := 0x14267A3D8
const SUBSTITUTION_TEXTS := 0x14267A3E0
const SUBSTITUTIONS := 0x14267A618        # men
const EXTRA_SUBSTITUTIONS := 0x14267A638  # men more in extra time
const HELPS := 0x14267A680
const STADIUM_LABELS := 0x1426717E8
const TIMES := 0x142671800
const GRASSES := 0x142671810
const PITCHES := 0x142671820
const SEASON_WEATHER := 0x1434ABD90  # records: season, weather, how much it rains, the two texts
const SEASON_WEATHER_ROWS := 10
const SEASON_WEATHER_WORDS := 5
const TEXT_SEASON := 0x20002
const TEXT_WEATHER := 0x20007
const TEXT_RANDOM := 0x200B4
const TEXT_LEGEND := 0x20183
const TEXT_HOME_GROUND := 0x260036
const TEXT_MINUTES := 0x2040025  # "%d min."

const LEVEL_COUNT := 6
const MINUTE_CHOICES := 14
const SUBSTITUTION_CHOICES := 8
const CONDITION_CHOICES := 6  # 0 to 4, and each man's own at random
const NO_STADIUM := 0xFFFF
# As PES's resolver has them (0x140C4F840).
const FINE_OF_100 := 70  # how often random weather is fine
const RAINY := 1
const SNOW := 2
const WINTER := 1
const MUCH := 2          # rain that leaves the pitch wet
const WET := 2
const ONLY_AT_NIGHT := 80  # the stadium that is always played in by floodlight

enum { LEVEL, TIME, EXTRA_TIME, SHOOT_OUT, SUBSTITUTION, HOME_CONDITION, AWAY_CONDITION, INJURIES, BALL, ENTRANCE, ENDING, ALL_STYLES, REFEREE, ASSISTANT_1, ASSISTANT_2, FREEHAND }
const PES_SETTINGS := ENTRANCE  # so many rows are PES's own; those behind them are not, and PES has no words for them
const Cutscenes := preload("res://match/hud/pes_cutscene_list.gd")
const CUTSCENE_ROWS := {"entrance": ["Cutscenes : Entrance", "Choose which competition's entrance scenes to play."],
		"ending": ["Cutscenes : Full Time", "Choose which scenes to play when a team wins."]}
const STYLES_LABEL := "Playing Styles : All Positions"
const STYLES_HELP := "On: every playing style works in every position. Off: only where PES allows it."
const Officials := preload("res://match/hud/pes_officials.gd")
const FREEHAND_LABEL := "Formations : Freehand"
const FREEHAND_HELP := "On: any player in any position, on any spot of the plan. Off: PES's limits, such as one goalkeeper."
enum { STADIUM, DAYTIME, WEATHER, GRASS, PITCH }

var teams := {}  # by number: name, kits [{number, colours}], stadium, strength [FW, MF, DF, half stars]
var leagues: Array[Dictionary] = []  # competition, flag, name, teams
var team: Array[int] = [0, 0]  # home, away
var kit: Array[int] = [0, 0]   # which of kits()
## Rows of a page: label, help, options [{text, set, ...}], at. `set`: the order's names and values; without it the option is a random one.
var settings: Array[Dictionary] = []
var surroundings: Array[Dictionary] = []
var men_of := {}  # by team: captain, men
var _lists: Object
var _packs: Array = []
var _rains := {}  # stadium: [may rain, may snow]

## lists: PesMatchLists. program: what `pes_match STATE IMAGE --menu` prints of the teams, the stadiums and the settings PES was left with.
## kept: what system.conf says, which counts over PES's. packs: PesLibrary.stadium_packs.
func setup(lists: Object, program: String, kept: Dictionary = {}, packs: Array = []) -> void:
	_lists = lists
	_packs = packs
	var had := {}
	for line in program.split("\n", false):
		var part := line.split("\t")
		match part[0]:
			"team": teams[int(part[1])] = {"name": part[2], "kits": _kits(part[3]), "stadium": int(part[4]),
					"strength": Array(part[5].split(",")).map(func(n: String) -> int: return int(n))}
			"men": men_of[int(part[1])] = {"captain": int(part[2]), "men": Array(part.slice(3)).map(func(m: String) -> Dictionary:
				var word := m.split(" ", true, 4)
				return {"number": int(word[0]), "shirt": int(word[1]), "height": int(word[2]), "look": word[3], "name": word[4]})}
			"setting": had[part[1]] = int(part[2])
			"stadium": _rains[int(part[1])] = [part[2] == "1", part[3] == "1"]
	for league: Dictionary in lists.leagues():
		var known := Array(league["teams"]).filter(func(number: int) -> bool: return teams.has(number))
		if not known.is_empty():
			leagues.append({"competition": league["competition"], "flag": league["flag"], "name": league["name"], "teams": known})
	had.merge(kept, true)
	_add_settings(had)
	_add_surroundings(had)

func set_team(side: int, number: int) -> void:
	if team[side] == number:
		return
	team[side] = number
	kit[side] = 0
	if side == 0:
		_offer_home_ground()

func kits(side: int) -> Array:
	return teams[team[side]]["kits"]

## The eleven of a side by position: number, shirt, height (cm), look (hex), name.
func men(side: int) -> Array:
	return men_of.get(team[side], {}).get("men", [])

## His place among them.
func captain(side: int) -> int:
	return men_of.get(team[side], {}).get("captain", -1)

## One step along a row, around its ends.
func step(row: Dictionary, by: int) -> void:
	row["chosen"] = true
	pick(row, posmod(row["at"] + by, row["options"].size()))
	while by and _serves_elsewhere(row):
		pick(row, posmod(row["at"] + signi(by), row["options"].size()))

# Whether the official a row shows has another row's place in the match already.
func _serves_elsewhere(row: Dictionary) -> bool:
	var rows := settings.slice(REFEREE, ASSISTANT_2 + 1)
	return row in rows and official(row) != Officials.RANDOM and rows.any(func(other: Dictionary) -> bool:
		return not is_same(other, row) and official(other) == official(row))

## The number of the official a row shows; Officials.RANDOM when PES draws him.
func official(row: Dictionary) -> int:
	return row["options"][row["at"]]["set"].values()[0]

## What the rows the player stepped along say now, by the program's names, for system.conf; "" for a random one and for the home
## team's own ground, which no number of a file stands for.
func changed() -> Dictionary:
	var out := {}
	for row in settings + surroundings:
		if not row.has("chosen"):
			continue
		var option: Dictionary = row["options"][row["at"]]
		var values: Dictionary = option.get("set", {})
		if option.has("season"):
			var fixed: bool = option["season"] <= WINTER and option["weather"] <= SNOW
			out["season"] = str(option["season"]) if fixed else ""
			out["weather"] = str(option["weather"]) if fixed else ""
		elif option.has("set") and not option.has("home"):
			for name: String in values:
				out[name] = str(values[name])
		else:
			for other: Dictionary in row["options"]:
				for name: String in other.get("set", {}):
					out[name] = ""
	return out

func pick(row: Dictionary, at: int) -> void:
	row["at"] = at
	if not surroundings.is_empty() and row == surroundings[STADIUM]:
		_offer_weather()

func order() -> String:
	var chosen := {"home-kit": kits(0)[kit[0]]["number"], "away-kit": kits(1)[kit[1]]["number"]}
	for row in settings + surroundings:
		chosen.merge(_values(row), true)
	_settle_weather(chosen)
	var words := PackedStringArray(["match", str(team[0]), str(team[1])])
	for name: String in chosen:
		words.append_array([name, str(chosen[name]).uri_encode()])  # a pack's name has spaces
	return " ".join(words)

## The settings a game plan made before the match has to take too, as the match program's options: the men's conditions, and freehand.
func plan_options() -> PackedStringArray:
	var out := PackedStringArray()
	for row in settings:
		var values: Dictionary = row["options"][row["at"]].get("set", {})
		for name: String in ["home-condition", "away-condition", "freehand"]:
			if values.has(name):
				out.append_array(["--" + name, str(values[name])])
	return out

# A random option is one of the others.
func _values(row: Dictionary) -> Dictionary:
	var option: Dictionary = row["options"][row["at"]]
	if option.has("set"):
		return option["set"]
	return row["options"].filter(func(o: Dictionary) -> bool: return o.has("set") and not o.has("home")).pick_random()["set"]

## The chosen stadium's number; NO_STADIUM for a random one.
func stadium() -> int:
	return _chosen(STADIUM).get("set", {}).get("stadium", NO_STADIUM)

## Which of random, fine, cloud with rain, rain, snow the chosen weather is (0x140ABA5D0).
func weather_picture() -> int:
	var option := _chosen(WEATHER)
	match option["weather"]:
		0: return 1
		RAINY: return 2 if option["rain"] < MUCH else 3
		SNOW: return 4
	return 0

## Whether the chosen stadium has it.
func may_be(picture: int) -> bool:
	var may: Array = _rains.get(stadium(), [true, false])
	return picture < 2 or may[1 if picture == 4 else 0]

func _chosen(which: int) -> Dictionary:
	return surroundings[which]["options"][surroundings[which]["at"]]

# What PES leaves open until the match is made: the random season and weather, and what follows from stadium and rain.
func _settle_weather(chosen: Dictionary) -> void:
	var option := _chosen(WEATHER)
	var may: Array = _rains.get(chosen["stadium"], [true, false])
	var season: int = option["season"]
	var weather: int = option["weather"]
	var rain: int = option["rain"]
	if season > WINTER:
		season = randi() % 2
	if weather > SNOW:
		weather = 0
		rain = 0
		if randi() % 100 >= FINE_OF_100:
			weather = SNOW if season == WINTER and randi() % 2 == 0 else RAINY
			rain = randi() % 3
	if weather == SNOW and not (may[1] and season == WINTER):
		weather = RAINY
	elif weather == SNOW:
		rain = MUCH
	if not may[0]:
		weather = 0
		rain = 0
	chosen["season"] = season
	chosen["weather"] = weather
	if weather != 0 and rain == MUCH:
		chosen["pitch"] = WET
	if chosen["stadium"] == ONLY_AT_NIGHT:
		chosen["night"] = 1

# "NUMBER:RRGGBB:RRGGBB,..."
func _kits(text: String) -> Array:
	var out := []
	for one in text.split(",", false):
		var part := one.split(":")
		out.append({"number": int(part[0]), "colours": [Color.html(part[1]), Color.html(part[2])]})
	return out if not out.is_empty() else [{"number": 0, "colours": [Color.WHITE, Color.WHITE]}]

func _texts(address: int, count: int) -> Array:
	return Array(_lists.words(address, count)).map(func(number: int) -> String: return _lists.text(number))

# at: the option PES was left with; the first when it has no such one.
func _row(label: String, help: String, options: Array, had: Dictionary) -> Dictionary:
	var at := 0
	for i in options.size():
		var sets: Dictionary = options[i].get("set", {})
		if not sets.is_empty() and sets.keys().all(func(name: String) -> bool: return had.get(name) == sets[name]):
			at = i
			break
	return {"label": label, "help": help, "options": options, "at": at}

func _named(texts: Array, name: String) -> Array:
	return range(texts.size()).map(func(i: int) -> Dictionary: return {"text": texts[i], "set": {name: i}})

func _add_settings(had: Dictionary) -> void:
	var labels := _texts(SETTING_LABELS, 9)
	var helps := _texts(HELPS, 8) + [""]
	var levels := _texts(LEVELS, LEVEL_COUNT)
	levels.append(_lists.text(TEXT_LEGEND))
	var minutes := Array(_lists.words(MINUTES, MINUTE_CHOICES)).map(func(n: int) -> Dictionary:
		return {"text": _lists.text(TEXT_MINUTES).replace("%d", str(n)), "set": {"minutes": n}})
	var men: PackedInt32Array = _lists.words(SUBSTITUTIONS, SUBSTITUTION_CHOICES)
	var more: PackedInt32Array = _lists.words(EXTRA_SUBSTITUTIONS, SUBSTITUTION_CHOICES)
	var texts := _texts(SUBSTITUTION_TEXTS, SUBSTITUTION_CHOICES)
	var changes := range(SUBSTITUTION_CHOICES).map(func(i: int) -> Dictionary:
		return {"text": texts[i], "set": {"substitutions": men[i], "extra-substitutions": more[i]}})
	var balls: Array = _lists.balls().map(func(b: Dictionary) -> Dictionary: return {"text": b["name"], "set": {"ball": b["number"]}})
	balls.append({"text": _lists.text(TEXT_RANDOM)})
	for options: Array in [_named(levels, "level"), minutes, _named(_texts(OFF_ON_EXTRA_TIME, 2), "extra-time"), _named(_texts(OFF_ON_SHOOT_OUT, 2), "shoot-out"),
			changes, _named(_texts(CONDITIONS, CONDITION_CHOICES), "home-condition"), _named(_texts(CONDITIONS, CONDITION_CHOICES), "away-condition"),
			_named(_texts(OFF_ON_INJURIES, 2), "injuries"), balls]:
		settings.append(_row(labels[settings.size()], helps[settings.size()], options, had))
	for which: String in CUTSCENE_ROWS:
		settings.append(_row(CUTSCENE_ROWS[which][0], CUTSCENE_ROWS[which][1], Cutscenes.options(which), had))
	settings.append(_row(STYLES_LABEL, STYLES_HELP, _named(_texts(OFF_ON_INJURIES, 2), "all-styles"), had))
	for post: String in Officials.POSTS:
		settings.append(_row(Officials.POSTS[post], Officials.HELP, Officials.options(post, _lists.text(TEXT_RANDOM)), had))
	settings.append(_row(FREEHAND_LABEL, FREEHAND_HELP, _named(_texts(OFF_ON_INJURIES, 2), "freehand"), had))

func _add_surroundings(had: Dictionary) -> void:
	var labels := _texts(STADIUM_LABELS, 5)
	labels[WEATHER] = "%s/%s" % [_lists.text(TEXT_SEASON), _lists.text(TEXT_WEATHER)]
	var stadiums: Array = _lists.stadiums().map(func(s: Dictionary) -> Dictionary: return {"text": s["name"], "set": {"stadium": s["number"]}})
	if not _packs.is_empty():  # the name tells a pack from PES's stadium of the same number, which has none
		had["stadium-pack"] = had.get("stadium-pack", "")
		for option in stadiums:
			option["set"]["stadium-pack"] = ""
		for pack: Dictionary in _packs:
			stadiums.append({"text": pack["name"], "set": {"stadium": pack["slot"], "stadium-pack": pack["name"]}, "pack": pack})
			if had["stadium-pack"] == pack["name"]:
				had["stadium"] = pack["slot"]
	stadiums.append({"text": _lists.text(TEXT_RANDOM)})
	for options: Array in [stadiums, _with_random(TIMES, 2, "night"), [], _with_random(GRASSES, 3, "grass"), _with_random(PITCHES, 3, "pitch")]:
		surroundings.append(_row(labels[surroundings.size()], "", options, had))
	_offer_weather()
	for i in surroundings[WEATHER]["options"].size():
		var option: Dictionary = surroundings[WEATHER]["options"][i]
		if option["season"] == had.get("season") and option["weather"] == had.get("weather"):
			surroundings[WEATHER]["at"] = i
			break

func _with_random(address: int, count: int, name: String) -> Array:
	return _named(_texts(address, count), name) + [{"text": _lists.text(TEXT_RANDOM)}]

# PES's last entry: the home team's own stadium, where it has one.
func _offer_home_ground() -> void:
	var row := surroundings[STADIUM]
	var options: Array = row["options"]
	if options.back().has("home"):
		options.pop_back()
	var own: int = teams[team[0]]["stadium"]
	if _rains.has(own):
		options.append({"text": _lists.text(TEXT_HOME_GROUND), "home": true, "set": {"stadium": own} if _packs.is_empty() else {"stadium": own, "stadium-pack": ""}})
	pick(row, row["at"] if row["at"] < options.size() else 0)

# The seasons and weathers the chosen stadium has (0x140AB9160); a random stadium has them all but snow.
func _offer_weather() -> void:
	var row := surroundings[WEATHER]
	var may: Array = _rains.get(stadium(), [true, false])
	var was: Dictionary = row["options"][row["at"]] if row["options"] else {}
	var table: PackedInt32Array = _lists.words(SEASON_WEATHER, SEASON_WEATHER_ROWS * SEASON_WEATHER_WORDS)
	var options: Array[Dictionary] = []
	row["at"] = 0
	for i in SEASON_WEATHER_ROWS:
		var record := table.slice(i * SEASON_WEATHER_WORDS, (i + 1) * SEASON_WEATHER_WORDS)
		var weather := record[1]
		if (weather == RAINY and not may[0]) or (weather == SNOW and not may[1]):
			continue
		var texts := [_lists.text(record[3]), _lists.text(record[4])]
		var option := {"text": texts[0] if texts[0] == texts[1] else "%s/%s" % texts, "season": record[0], "weather": weather, "rain": record[2], "set": {}}
		if option == was:
			row["at"] = options.size()
		options.append(option)
	row["options"] = options
