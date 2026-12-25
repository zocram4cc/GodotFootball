# CoachMode: two coaches give orders to PES's match (23-12-26)

Tags: C = read in the instructions, in the state or in the running match; INF = inferred; OPEN.

The AI plays all 22 men; people only coach, both teams, at one keyboard. Every order goes into PES by the way PES's own pad or menu takes it.
`apps/pes_match_coach.cpp`, `godot/match/hud/pes_coach.gd`.

## 1. Our match is PES's coach mode already (C)

`registry::CursorInfo` (game slot `0x1436F3DC8`, reference `+0x180`): 24 slots of 0x74 bytes. Byte `+0` is the side (0 home, 2 away), `+6` "this pad
coaches", `+0x10` the user, `+0x20` the man he holds (0xFF: none). In the captured match slots 0 and 1 are users 0 and 1, one for each side, both with `+6` set
and no man. So no man is held, and the brain's test `0x14210E200` passes for all.

What a side with a coach means to PES (`0x140A55CF0` is true for it):

- the computer does not change its attack level (`0x1404F8350`), its preset tactics (`0x140500B90`) or its men (`0x140521000`), unless the team sheet says
  "automatic": bytes and word at `+0x1466`, `+0x1465` and `+0x1460` of the sheet, all 0 here (we set the last, 3);
- its orders are read from the coach's pad (`0x140A66F50`), a goal by the computer's strategy word is not.

No other flag has to be set. `*(0x14149A470() + 0x12C)`, which skips menus, is 0 in this match: PES asks the menus.

## 2. The orders (C)

`registry::CommandInfo` holds what each pad asked for in this frame, 0xB4 bytes a pad (context `+0x68`), as records {number, argument at `+4`}.
`match::ai::Team`'s tick `0x1404F6C30` reads them. `pes_match` puts an order there before that tick and takes it away after it, one a frame.

| order (`TEAM` 1 home, 2 away) | record, number, argument | reader | PES's own name |
|---|---|---|---|
| `TEAM level up`, `down` | `+0x70`, 0x6C, 1 or 0 | `0x1404F8350`: team `+0xB8A4`, 0 to 4 | `ThinkUnitTacticsAttackLevelUp`, `Down` |
| `TEAM tactic N` | `+0x70`, 0x6B, N 1 to 4 | `0x1404FD4B0`: instruction N on or off | `ThinkUnitTacticsInstruction` |
| `TEAM plan N` | `+0x70`, 0x2E, N - 1 | `0x140500B90`: preset tactics N of 3 | `ThinkUnitTacticsBack`, `Next` |
| `TEAM line up`, `down` | `+0x00`, 0x27 or 0x28 | `0x140501260`: brain `+0x54`, 0 to 1 | `ThinkUnitLineControlFront`, `Back` |
| `TEAM change OFF ON` (shirts) | none: `0x140A3EFA0(team + 0x90, 1, on, off)` | the match, at the next stoppage | `ThinkUnitQucikMemberChange`, whose own number 0x72 (`+0xA0`) holds one change only |

The names are the 83 classes `match::pad::ThinkUnit...`. The set-piece ones (`CornerKickTactics` 0x6D, `CornerKickDefenceType` 0x70, `FreeKickTactics` 0x6E and 0x6F)
are read only from the pad that holds the kicker (`0x140A67010`, `0x1404FA840`): a coach has none in PES either.

**An instruction switched on must be there first.** Neither team of the captured match has one (all four numbers are 0), so `tactic N` does nothing until
`instruction N WHICH` has set it (3).

## 3. The game plan: formation, positions, sliders, instructions (C)

PES's menu does not touch the match. The owner of the match (`game_mode::MatchListener`, `0x141FBF060`) fills a record of its own when the menu opens and gives
the sides what stands in it when the menu closes. We send what the menu sends, and change the record in between:

| message | what the owner does | its step `+0x110` afterwards |
|---|---|---|
| 0x1050012 | `0x141FCE150`: the record `*0x1436F38A0` from both sides' sheets, squads and waiting changes | 2 |
| 0x1050013 | `0x141FCEAD0`: the sheets from the record (`0x141FC1590`, which also keeps the positions within PES's limits, e.g. 2 to 5 defenders) | 4, then 6 |
| 0x1050015 | `0x141FCEC10`: back to the match | 0 |

**Hurt men, and changes the coach does not order** (C, seen). PES's setting "automatic changes" is the word `+0x1460` of a side's sheet (`0x1408C4FF0`; 0 off). We
switch it on for both sides, in the record the side's tick works on (its `R8`, `__wrap_team_tick`): PES makes the copy everybody reads from it in every frame of
play (`0x1404161E0`), so a value set in the copy held in some stoppages only. Then PES's own coach changes men there too (`0x140521000`), as for a side of the computer's, hurt ones first (`0x140523910`), at the next
stoppage that suits it. The coach's own orders go on working. Seen: 741-707, seed 1712141912, a yellow and a hurt man at frame 23108: he goes off, and the change comes
at the goal of frame 26439 with PES's scene `change_injury_referee`.
With it off, the match's step 0x23 (`0x140448E50`) opens the game plan (0x1050012) for a side that a person holds, a coach's pad too, if it has a hurt man and a change
left, and stands still until the menu is left; so this match hung for good. It does the same for a keeper who is hurt or sent off (`0x140444220`), also with the setting on
when no change is left (read, not seen). Nobody sees that menu here: it is closed as it stands. A hurt man in the field with no change left opens nothing.

**A side without its keeper, a side too small** (C, seen with a test switch, tools/dev/match_cases).
- Hurt, changes left: at that stoppage another man comes on in his place (`0x140523910`, `0x140521930`), a man for the field if the bench has no keeper.
- Sent off, changes left: a man for the field makes way for the reserve keeper (`0x140523A10`, `0x140523210`). No reserve keeper: no change.
- No change made: the game plan opens and is closed (`0x140444220`, only while the side has more than 7 men), the keeper is off, and two frames later one of the men on the pitch has the keeper's position (`0x140447B50`).
- A second yellow sends the man off. A side with 6 men: three frames after the fifth has gone the match is over (period 10, stop reason 2), and the
  after-match scenes follow; with 7 it goes on. The score stays what it was (seen 0:1 and 1:1); The 3-0: the match decides it (`0x140447B50`)
  and keeps it apart from the goals: `MI+0x14D0` the short side (2: none), `+0x14D4` 1 or 2, `+0x14D8` the two scores, here 0 and 3 (C, seen by marking the bytes and
  searching the memory). Only PES's after-match menu shows it: `menu::MatchStatsMenuRegularContent` (`0x1404EF310`, `0x1404E8040`) writes these two into `score_home`,
  `score_away` when a side is short (C, read; the same function holds the `--:--` of the clock). That menu does not run here, so our picture ends with the played score.

It takes 5 frames, any time in play, and counts at once; there is no need to wait for a stoppage. At a break PES does the same with 0x105001C and 0x105001E.
An edit that writes what is there already leaves every man and the ball of the next 2,800 frames as they were.
PES hides its HUD behind that menu for those frames; the HUD's last frame is shown on.

The record, for a side: `+0x14 + 0x248 k`; presets 0 to 2 at `+4 + 0xA0 n`; the men by place at `+0x1E4`; the preset in use at `0xB34 + 0xA8 k` of the record.
A preset: three phases (kick-off, with the ball, without) of 0x21 bytes: eleven positions, eleven pairs depth and width; seven styles `+0x63`; four instructions
of 8 bytes `+0x6C` (number, whose at `+4`); five sliders `+0x8C`. Which slider is which: [pes-re-tactics.md](../re/pes-re-tactics.md) 4; the second and fifth have no effect in the match and no order.

| order | |
|---|---|
| `TEAM slider support\|line\|compactness V` | 1 to 10 |
| `TEAM style attack\|build-up\|area\|positioning\|defence\|containment\|pressure V` | 0 or 1, as listed in pes-re-tactics.md 2 |
| `TEAM instruction N WHICH [SHIRT]` | N 1 and 2 in attack (numbers 1 to 10), 3 and 4 in defence (11 to 16); 0 none; 8, 10, 15 need an own man's shirt, 14 an opponent's |
| `TEAM swap SHIRT SHIRT` | two men on the pitch change places. Seen: 757, shirts 7 and 6, mean place against the team's middle over 2,500 and 6,300 frames: (-5.2, -1.5) and (-2.5, 9.5) before, (-0.9, 8.8) and (-4.4, -0.1) after |
| `TEAM place SHIRT POSITION DEPTH WIDTH` | position 1 to 12 (CB LB RB DMF CMF LMF RMF AMF LWF RWF SS CF), depth 0 to 52, width 0 (left) to 104 |

## 4. Changes of men (C)

The squad: `registry::OrderInfo` (`+0x1978 + 0x28 k` of the game slot): the men by place at `+4` (0 to 10 on the pitch, then the bench), records of 0x128 bytes at `+0xA8`:
player number `+0x34`, may play `+0x8C`, stamina in percent `+0x8D`, shirt `+0xB6`, name on the shirt `+0xCC` (the one PES shows: match data `+0x35960 + 0x1308 + 0x188 (40 k + number) + 0x38`), took part in a change `+0x120`. Changes left: team `+0x8D` (3 here); waiting:
team `+0x90`, a count and up to six {kind, off, on}.

PES takes them at the next stoppage that suits it, all that wait at once, with its own scene and box (`game2d_memberChangeDemo`), exchanges the two places in the squad,
counts down and marks both men. The one who comes on is in the scene before he is in the match: in the frame he takes the place of the one he comes on for.
Refused with a line on the error output: a man not on the pitch, one who has been off, one already asked for, more than are left.

## 5. The way in, and the log

Orders are lines on the standard input of `pes_match`, when that is a pipe or a socket; they count for the frame about to run. `PesMatch.order(text)` sends one.
The program computes ahead of the picture as far as the pipe holds, so an order shows some tenths of a second later.

`PES_COACH_LOG=FILE` writes every order with its frame, `PES_COACH_PLAY=FILE` gives such a file's orders again: state and log are the same match. The scene writes
`user://coach_orders.txt` (`--coach-log FILE`) and plays `--coach-play FILE`. A match is not saved (`PES_SAVE`) while an order is on its way.

Two orders are for the match: `leave` ends it (`0x1050005`, the menus' word; PES then stands without a match) and `match HOME AWAY` loads the next one
after that, or at once when there is none. They wait while a match is loading.
After full time PES shows the match's replays (about 6,900 frames after five goals), then waits in its menu (owner state 0x13, step 2) until somebody leaves; with
`--one-match` the program leaves there by itself, without it the match stands until `leave` or `match` comes.

**Why a change can wait long (24-12-26).** PES asks at a stoppage whether changes are due (`0x140482210`); it answers yes only for some of them. C, read in the
instructions, words of the match's record: restart `+0x1554`, reason `+0x1574`, foul kind `+0x1588`.

| stoppage | changes are made |
|---|---|
| throw-in (2), goal kick (3) | yes |
| free kick (5), penalty (6), offside, a goal taken back (`+0x15A5`) | yes |
| kick-off (1) after a goal | yes, when the reason is 3 or 6 |
| corner (4) | no |
| the break | yes, before the second half |

Seen: a throw-in, a goal kick, the kick-off after a goal (behind its replay, 3,480 frames after the ball was in) and the break, all of both sides at once, about 430 to 460 frames after the ball went out (PES's scene lies between). The wait is for
the first stoppage of the match, and those are rare: 360 frames are a minute of the clock, and in two halves of 17,000 frames the ball went out once and three
times. Changes asked at 3:00 and 8:00 (frames 2,322 and 4,122) were made at 12:15 (6,105, throw-in) in one match and at 15:55 (7,419, goal kick) in the other. A change asked at
18:00 of a second half without another stoppage was not made at all: not at the final whistle and not before the shoot-out.

**A long run with orders (24-12-26).** 711-747 (0:0, shoot-out to its end) and 738-765 (0:1), real seeds, development build: three changes a side, the keepers among them,
sliders, styles, instructions on and off, swaps, preset tactics, level and line in both halves; then the next match, its walk-in skipped, and `leave`. No stop and
no function missing with the layer of 70,834. Found on the way: shirt numbers were cut to 8 bits in the frame (738 has 737 and 747), so an order that named one
did not take; and four functions of the picture of changes at half-time (`0x1420D3370`, `35B0`, `3810`, `3820`), whose release build would have stopped there.

The frame carries both squads and tactics (`pes::MatchCoach`, `PesMatch.coach()`) for the lists.

## 6. Keys

By place on the keyboard, whatever its layout prints there. `F1` shows them. A team's list also says its level, preset tactics, instructions, changes left and waiting.

| | team 1 | team 2 |
|---|---|---|
| attack level up, down | W S | Up Down |
| preset tactics back, next | A D | Left Right |
| defensive line up, down | X Z | . , |
| instructions 1 to 4 on, off | 1 2 3 4 | 7 8 9 0 |
| change a man (who goes, who comes) | E | Enter |
| sliders, styles, instructions | R | P |
| in a list: choose, set; take, leave | W S, A D; E Q | Up Down, Left Right; Enter Backspace |

## 7. Where every address comes from

Nothing is taken from the captured match: the starting points are PES's own global variables, everything behind them is a field at an offset PES's code
has as an immediate. A match PES loads itself has other objects in them, and the same offsets.

| what | found by | where PES does the same |
|---|---|---|
| game slot, a side's team data, squad | `*0x1436F3DC8`, references at `+0x1928`, `+0x1978`, 0x28 bytes a side; bound only while a frame runs | `0x140A48A30`, `0x140A489D0` |
| the same between two frames | the reference's Copy, one word before it: `*(Copy + 0x10)`, then the head: 4 for the team data, 8 for the squad | `0x14087B360`, `0x14042DC40` |
| pads, their orders | `*0x1436F3DC8 + 0x180`; context `+0x68`, handed to the team's tick | `0x140A66F50`, `0x1404F8350` |
| the match's owner | `*0x1437F89E0` | |
| the game plan's record | `*0x1436F38A0`, made at the first opening | `0x1408E11F0` |
| the names PES shows | `*(*0x143705E10 + 0x50) + 0x35960` | `0x1414C2170` |

None of these is looked for by its place among a listener's references, which does differ from match to match (as the ball's did).
What a match must bring along: a pad slot with the coach's byte for each side (1). If there is none, `pes_match` says so and drops the order.
C: a match PES loaded itself (state of frame 6,470, before its kick-off) has both; level, instruction, slider and preset orders worked in it, twice bit-equal
over 1,500 frames. (It was loaded as PES's rematch of the captured match; whether a load for two other teams sets the slots is OPEN.)

## 8. What the attack level and the line do to the men (C, captured match, orders at frame 330)

The team's shape `0x140682770` gives each man a depth target. A forward's is `deep end + (high end - deep end) x level x 0.25`: PES's own rule, linear in the level.
Read from the running match at frame 485, side 1 without the ball, metres towards the other goal:

| level | the two forwards | midfield | defence |
|---|---|---|---|
| 0 | -19.0 (with the midfield) | -19.0 | -31.9 |
| 2 | 4.7 | -13.4 | -32.1 |
| 4 | 10.7 | -7.7 | -30.7, **but one centre-back 10.7: he plays as a forward** |

So the order does what PES means by it. The men themselves follow only in part. The same match with and without the order, eight starts, 160 frames later: level 0 takes the
forwards back 4.2 and 4.7 m; level 4 brings the centre-back 10.0 m forward and the forwards 0.6 m. INF: they already stand about as high as the target; what else
places a forward was not read. Over 12,000 frames the forwards of the all-out match stand 3 to 6 m *lower* at the same place of the ball: two matches that have long gone apart, not
the rule above.

The defensive line order moves brain `+0x54` (base 0.4 here) by 0.00625 an order and PES sets it back 40 frames after the last one: it is made to be held. Single presses do nothing one can see.
Held for 3 s (an order every other frame, one start only): the centre-backs +2.3 and +6.4 m with "up", -1.9 and +0.3 m with "down". A held key repeats.

## 9. The rest of the Game Plan: where PES keeps it (25-12-26; nothing of this has an order yet)

All of it travels the way section 3 describes: the menu's record (`*0x1436F38A0`, side k at `+0x14 + 0x248 k`) is given to the sides' sheets (team `+0x8E08`) by
`0x141FC1590` when the menu closes. So a new order is a write into the record between opening and closing, like `slider`; no new way in is needed.
C here means read in the instructions; none of these values has been changed in a running match yet. "Record" is counted from the side's start, "sheet" from the sheet's.

| what | record | read by | setter, and what it checks | sheet, reader | who uses it in the match | order |
|---|---|---|---|---|---|---|
| captain | byte `+0x215` | `0x1408E1380` | `0x1408C5C50`: 0 to 39, or 255 | `+0x1438`, `0x1408C5020` | `0x140520930` gives it on after a change; 16 others, not read | no |
| six takers | bytes `+0x20C` to `+0x211` | `0x1408E1B40` | `0x1408C5CF0`: kind 0 to 5, man 0 to 39 or 255; same order in both (`0x141FC06D0`) | `+0x143C + 4 kind`, `0x1408C5080` | free kick `0x1404A8AD0`, corner `0x1404A8620`, penalty `0x1404A90D0`; he must be on the pitch, else the best rated | no |
| three who join the attack | bytes `+0x212` to `+0x214` | `0x1408E1D30` | `0x1408C5CB0`: 0 to 2, man 0 to 39 or 255 | `+0x1454 + 4 i`, `0x1408C5060` | `0x14051B8B0`, `0x1405F63C0`, `0x1405FC860`, `0x140A63220` | no |
| marks, per preset | eleven bytes, preset `+0x91`: whom the man in this place marks | in `0x141FC1590` | `0x1408C5D10`: own man 0 to 10, opponent 0 to 10 or 255 for none; an opponent on the bench is left out | `+0x844 + 4 (11 preset + man)`, `0x1408C50A0` | the marking: `0x14052E310`, `0x14052EAB0`, `0x1405027A0` and more | no |
| fluid formation, per preset | byte, preset `+0x9C` | `0x1408E2430` | `0x1408C5EF0`: preset 0 to 2 | `+0x1469 + preset`, `0x1408C5900` | the team's shape: `0x1405CD0F0`, `0x1405CE930` and more | no |
| substitutions by the computer | byte `+0x216`, 0 to 3 | `0x1408E1320` | `0x1408C5C20`: 0 to 3 | `+0x1460`, `0x1408C4FF0` | `0x140521000`; section 3 | no; fixed at 3 by us, in every tick, so an order must replace that line |
| offside trap by itself | byte `+0x217` | `0x1408E1330` | `0x1408C5C30`: on or off | `+0x1464`, `0x1408C5000` | `0x1404F6720` | no |
| preset by the computer | byte `+0x218` | `0x1408E1340` | `0x1408C5C40`: on or off | `+0x1465`, `0x1408C5010` | `0x140500B90` | no; `plan N` changes it by hand |
| a further switch, meaning OPEN | byte `+0x219` | `0x1408E2130` | `0x1408C5EE0`: on or off | `+0x1468`, `0x1408C5360` | `0x1406006D0`, `0x1408AF820` | no |
| attack level by the computer | byte `+0x21A` | `0x1408E1310` | `0x1408C5C10`: on or off | `+0x1466`, `0x1408C4FE0` | `0x1404F8350` | no; `level` changes it by hand |

Seen in a captured match, both sides, record and sheet alike: takers 9, 9, 0, 9, 9, 9, captain 0, nobody joins, no marks, every switch off. Only the takers differ
from the empty values, so they are the only fields whose place this confirms.

**Only inferred**

- The takers' names: 0 long free kick, 1 short, 2 second man, 3 corner left, 4 corner right, 5 penalty. That 3 and 4 are corners and 5 the penalty is read in their choosers
  ([pes-re-taker-map.md](../re/pes-re-taker-map.md)); left and right, and 0 to 2, are not.
- The three at `+0x1454` are those who join the attack: from their count and their readers. An older note calls them takers.
- `+0x1464` is the offside trap: PES has a class `ActionOffsideTrap`, and `0x1404F6720` compares men's places only in normal play. The class was not followed to it.
- `+0x1469` is the fluid formation: it is per preset, and where it is off the giver also asks `0x1414C6220` about the preset's three phases. That function was not read.
- A man in captain, takers and joiners is his number in the team's list of 40 (`0x140A3B000` looks him up there), not his shirt. That it is the squad record's `+0x34` is not checked.

**OPEN**

- The list of formations: not found. A formation is only its eleven positions and places per phase (section 3); `docs/re/pes-re-sheet-triple.md` names the file `TacticsFormation.bin` as
  their source. Whether the menu's list comes from there is not read.
- What the menu itself refuses (a keeper as corner taker, the same man twice). The setters check the range only. Its pages are the classes `matchPlan::SelectCaptain`,
  `SelectSetPlayKicker`, `SelectSetPlay`, `SelectMark`, `SelectRole`, `EasyTacticsSelect`; their functions are not read.
- What the values 1 and 2 of the substitutions mean, and whether a mark follows its man when two men change places.

**Order to build in**

1. The board tells the page all of these values, and the men's numbers of 40: every page needs that, and it changes nothing in the match.
2. `captain SHIRT`, `taker KIND SHIRT`, `join N SHIRT|none`: plain bytes, the same edit as `slider`. Proof: the next corner or penalty is taken by the man named.
3. `auto level|preset|trap on|off` and `auto changes 0..3`: also plain bytes; the last one needs our fixed 3 to become the start value.
4. `mark SHIRT SHIRT|none`, after the question of the exchanged places.
5. `fluid N on|off`, then `place` for each of the three phases (today it is one order for a man), then the list of formations.
6. Copying a preset and Data Management: the record's preset of 0xA0 bytes as a whole.

## 9a. The Game Plan's orders and fields: the contract with the screens (25-12-26)

`MAN` is a shirt number, or `#PLACE`, his place in `MatchCoach::man` from 0 (two men of a team may wear one number: the screens send `#PLACE`). `PHASE` is `kick-off`,
`attack` (with the ball) or `defence` (without it); left out: all three. `in N` before an order means preset tactics N, 1 to 3; left out: the one in use.
"takes": the program takes the order today. A line it does not take is named on its error output and changes nothing.

| order | does | takes |
|---|---|---|
| `TEAM plan N` | uses preset tactics N | yes |
| `TEAM level up\|down` | attack level | yes |
| `TEAM change MAN MAN` | who goes, who comes, at the next stoppage | yes |
| `TEAM swap MAN MAN` | two men change places; one of them from the bench: the same as `change` | on the pitch |
| `TEAM [in N] slider support\|line\|compactness 1..10` | | without `in N` |
| `TEAM [in N] style NAME 0\|1` | names in section 3 | without `in N` |
| `TEAM [in N] instruction 1..4 WHICH [MAN]` | WHICH 0: none | without `in N` |
| `TEAM [in N] place MAN POSITION DEPTH WIDTH [PHASE]` | position 1 to 12, depth 0 to 52, width 0 to 104 | all phases at once |
| `TEAM [in N] fluid on\|off` | one formation, or three by phase | no |
| `TEAM [in N] formation WHICH [PHASE]` | one of PES's list | no; the list is OPEN |
| `TEAM [in N] mark MAN MAN\|none` | own man, opponent | no |
| `TEAM copy N M` | preset N over preset M | no |
| `TEAM default` | the plan as the team brought it into the match | no; what PES's own does is OPEN |
| `TEAM captain MAN` | | no |
| `TEAM taker KIND MAN` | KIND 0 to 5 (0 long free kick, 1 short, 2 second man, 3 corner left, 4 right, 5 penalty; 0 to 4 INF) | no |
| `TEAM join 1..3 MAN\|none` | who joins the attack at a set piece | no |
| `TEAM auto level\|preset\|trap on\|off` | the computer does it | no |
| `TEAM auto changes 0..3` | 0 off; what 1 and 2 mean is OPEN | no; fixed at 1 |

Fields: `pes::MatchCoach` and what stands in it, `src/pes/match_frame.hpp`. A field whose source is not known keeps `kNotKnown` (condition, own position) or 0 (rating):
draw nothing there, no guess. Not in the frame, because OPEN: the list of formations, a formation's name, the rank badge, the portrait's path.
