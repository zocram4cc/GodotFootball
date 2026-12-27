extends RefCounted
## The entrances and endings General Settings offers beside PES's own choice, named as PADS names them in its PES 2017.
## An entry: name, scene of PES's table (docs/re/pes-re-cutscenes.md 9.2), its competition by PES's number, whether it is the final. No scene: PES chooses.

const NORMAL := "Normal"
const FINAL := 5  # PES's number of the round
const OTHER_ROUND := 1

const ENTRANCES := [
	[NORMAL, 0, 0, false],
	["Champions League : Final", 0x10017, 0x08, true],
	["Champions League", 0x10008, 0x08, false],
	["Europa League : Final", 0x10017, 0x0F, true],
	["Europa League", 0x10008, 0x0F, false],
	["Super Cup", 0x10018, 0x16, true],
	["Copa Libertadores : Final", 0x10028, 0x17, true],
	["Copa Libertadores", 0x10027, 0x17, false],
	["AFC Champions League : Final", 0x10032, 0x20, true],
	["AFC Champions League", 0x10030, 0x20, false],
	["AFC Champions League : Choreography", 0x10031, 0x20, false],
	["Club World Cup : Final", 0x1002F, 0xB0, true],
	["Club World Cup", 0x10008, 0xB0, false],
	["International Cup : Final", 0x1002C, 0xB1, true],
	["International Cup : Final, Home Anthem", 0x1002A, 0xB1, true],
	["International Cup : Final, Away Anthem", 0x1002B, 0xB1, true],
	["International Cup : Final, No Anthem", 0x10029, 0xB1, true],
	["International Cup", 0x10005, 0xB1, false],
	["European Cup : Final", 0x1002C, 0xC0, true],
	["European Cup", 0x10005, 0xC0, false],
	["Asian Cup : Final", 0x1002C, 0xC4, true],
	["Asian Cup", 0x10005, 0xC4, false],
	["African Cup : Final", 0x1002C, 0xC8, true],
	["African Cup", 0x10005, 0xC8, false],
	["American Cup : Final", 0x1002C, 0xC9, true],
	["American Cup", 0x10005, 0xC9, false],
	["KONAMI Cup : Final", 0x1002F, 0xD3, true],
	["Domestic Cup : Final", 0x10015, 0, true],
	["Domestic Cup : Final, Anthem", 0x10016, 0, true],
	["S. American Cup : Final", 0x10025, 0, true],
	["S. American Cup : Final, Anthem", 0x10026, 0, true],
	["Derby", 0x10008, 0, false],
	["S. American Derby", 0x10019, 0, false],
	["League : Choreography", 0x10009, 0, false],
	["League : Featured Player", 0x1000A, 0, false],
	["League : Home 1", 0x1000B, 0, false],
	["League : Home 2", 0x1000C, 0, false],
	["League : Home 3", 0x1000D, 0, false],
	["League : Home 4", 0x1000E, 0, false],
	["League : Away 1", 0x1000F, 0, false],
	["League : Away 2", 0x10010, 0, false],
	["League : Away 3", 0x10011, 0, false],
	["League : Away 4", 0x10012, 0, false],
	["S. American League : Featured Player", 0x1001A, 0, false],
	["S. American League : Home 1", 0x1001B, 0, false],
	["S. American League : Home 2", 0x1001C, 0, false],
	["S. American League : Home 3", 0x1001D, 0, false],
	["S. American League : Home 4", 0x1001E, 0, false],
	["S. American League : Away 1", 0x1001F, 0, false],
	["S. American League : Away 2", 0x10020, 0, false],
	["S. American League : Away 3", 0x10021, 0, false],
	["S. American League : Away 4", 0x10022, 0, false],
]
const ENDINGS := [
	[NORMAL, 0, 0, false],
	["Champions League", 0x7000E, 0x08, true],
	["Europa League", 0x70010, 0x0F, true],
	["Copa Libertadores", 0x70012, 0x17, true],
	["AFC Champions League", 0x70014, 0x20, true],
	["International Champions Cup", 0x70009, 0x75, true],
	["Club World Cup", 0x7000A, 0xB0, true],
	["International Cup", 0x70005, 0xB1, true],
	["European Cup", 0x70007, 0xC0, true],
	["Asian Cup", 0x70007, 0xC4, true],
	["African Cup", 0x70007, 0xC8, true],
	["American Cup", 0x70007, 0xC9, true],
	["KONAMI Cup", 0x7000C, 0xD3, true],
	["Cup Win, No Trophy", 0x70001, 0, true],
	["League Title", 0x70016, 0x31, true],
	["League Title : Second Division", 0x7001A, 0x32, true],
	["League Title : S. America", 0x7001B, 0x3E, true],
	["Runner-up", 0x7001F, 0, true],
	["Third Place", 0x70021, 0, true],
	["Promotion", 0x70023, 0, true],
	["Relegation", 0x70024, 0, true],
	["Last League Match", 0x70025, 0, true],
]

## The choices of a row of the menu; which: "entrance" or "ending", as the match's settings begin.
static func options(which: String) -> Array:
	return (ENTRANCES if which == "entrance" else ENDINGS).map(func(entry: Array) -> Dictionary:
		var stage := 0 if entry[1] == 0 else FINAL if entry[3] else OTHER_ROUND
		return {"text": entry[0], "set": {which + "-scene": entry[1], which + "-cup": entry[2], which + "-stage": stage}})
