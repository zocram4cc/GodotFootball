extends RefCounted
## Which controller stands on which side: PES's Select Sides with Coach Mode on, where a side takes one controller (its text 0xCA00AD says so).
## Our matches are the computer's, so Coach Mode cannot be left. The keyboard shares the first controller's box.

enum { HOME, MIDDLE, AWAY }  # PES's numbers (0x140C68830 is given them)
const BOXES := 8

## The connected controllers' numbers, in the order of their boxes.
var pads: Callable = Input.get_connected_joypads
var _wishes: Array[int] = [HOME, AWAY, MIDDLE, MIDDLE, MIDDLE, MIDDLE, MIDDLE, MIDDLE]

func boxes() -> int:
	return clampi(pads.call().size(), 1, BOXES)

func box_of(pad: int) -> int:
	return pads.call().find(pad)

## Where a box's controller stands; in the middle too when an earlier one has its side, as after a new connection.
func place(box: int) -> int:
	return _wishes[box] if box < boxes() and _is_free(_wishes[box], box, box) else MIDDLE

func may_go(box: int, to: int) -> bool:
	return to >= HOME and to <= AWAY and _is_free(to, box, boxes())

func move(box: int, by: int) -> bool:
	if box < 0 or box >= boxes() or not may_go(box, place(box) + by):
		return false
	_wishes[box] = place(box) + by
	return true

## The team a controller coaches, 0 home and 1 away; -1: none.
func team_of(pad: int) -> int:
	var box := box_of(pad)
	return -1 if box < 0 or box >= boxes() else {HOME: 0, MIDDLE: -1, AWAY: 1}[place(box)]

# No other of the first `among` boxes stands there.
func _is_free(at: int, but: int, among: int) -> bool:
	return at == MIDDLE or range(among).all(func(box: int) -> bool: return box == but or place(box) != at)
