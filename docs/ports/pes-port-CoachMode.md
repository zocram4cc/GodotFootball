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

- **its level is Super Star**, whatever the menu's "Match Level" says: where PES makes the match (`0x141FBA473`) and where it takes over a changed plan (`0x141FCF3E3`) it asks for
  level 5 for a side with a controller. Both of ours have one, so the row did nothing. **We changed that (owner, 31-12-26):** `0x140A424E0`, the one place where a team's level is
  written (team `+0xA294`, level times 100), gets the match level for both sides (`apps/pes_match_overrides.cpp`), 0 Beginner to 6 Legend. At Super Star the match is PES's own.
- **At Legend each man keeps his own condition (owner, 31-12-26).** PES gives a Legend team's men the best condition whatever was set, and the men of a lower team against it one step
  less (`0x14092AF10`, by the team's level `== 6`). In PES's coach mode neither can happen, because of the level above. The other checks for Legend stay: he answers sooner
  (`0x1405027A0`), help at the carrier is wanted (`0x140633940`), the man facing the carrier presses (`0x1406295A0`), and three more (`0x14096A4F0`, `0x1409677C0`, `0x142128C10`).
  No reader of a team's level takes 6 for another level: PES's table of abilities (`0x142645A40`) has a column for it, and the converter that has none (`0x141FC09D0`) runs only in
  training and behind a record such a match does not have.

No other flag has to be set. `*(0x14149A470() + 0x12C)`, which skips menus, is 0 in this match: PES asks the menus.

## 2. The orders (C)

`registry::CommandInfo` holds what each pad asked for in this frame, 0xB4 bytes a pad (context `+0x68`), as records {number, argument at `+4`}.
`match::ai::Team`'s tick `0x1404F6C30` reads them. `pes_match` puts an order there before that tick and takes it away after it, one a frame.

| order (`TEAM` 1 home, 2 away) | record, number, argument | reader | PES's own name |
|---|---|---|---|
| `TEAM level up`, `down` | `+0x70`, 0x6C, 1 or 0 | `0x1404F8350`: team `+0xB8A4`, 0 to 4 | `ThinkUnitTacticsAttackLevelUp`, `Down` |
| `TEAM tactic N` | `+0x70`, 0x6B, N 1 to 4 | `0x1404FD4B0`: instruction N on or off | `ThinkUnitTacticsInstruction` |
| `camera KIND ZOOM HEIGHT ANGLE` | PES's kind of camera, 0 to 13, and its steps (docs/re/pes-re-camera-settings.md, 7) |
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
| 0x1050013 | `0x141FCEAD0`: the sheets from the record (`0x141FC1590`, which also keeps the positions within PES's limits, e.g. 2 to 5 defenders; [freehand](pes-port-Freehand.md) lifts them) | 4, then 6 |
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
| `TEAM place SHIRT POSITION DEPTH WIDTH` | position 1 to 12 (CB LB RB DMF CMF LMF RMF AMF LWF RWF SS CF; [freehand](pes-port-Freehand.md) also 0, GK), depth 0 to 52, width 0 (left) to 104 |

## 4. Changes of men (C)

The squad: `registry::OrderInfo` (`+0x1978 + 0x28 k` of the game slot): the men by place at `+4` (0 to 10 on the pitch, then the bench), records of 0x128 bytes at `+0xA8`:
player number `+0x34`, may play `+0x8C`, stamina in percent `+0x8D`, shirt `+0xB6`, name on the shirt `+0xCC` (the one PES shows: match data `+0x35960 + 0x1308 + 0x188 (40 k + number) + 0x38`), took part in a change `+0x120`. Changes left: team `+0x8D` (3 here); waiting:
team `+0x90`, a count and up to six {kind, off, on}.

PES takes them at the next stoppage that suits it, all that wait at once, with its own scene and box (`game2d_memberChangeDemo`), exchanges the two places in the squad,
counts down and marks both men. The one who comes on is in the scene before he is in the match: in the frame he takes the place of the one he comes on for.
Refused with a line on the error output: a man not on the pitch, one who has been off, one already asked for, more than are left.

## 5. The way in, and the log

Orders are lines on the standard input of `pes_match`, when that is a pipe or a socket; they count for the frame about to run. `PesMatch.order(text)` sends one.
(Besides the coach's, the menus send `skip`, `continue`, `breaks wait`, `highlights`, `highlights next` and `highlights end`:
[pes-re-match-report.md](../re/pes-re-match-report.md) 4.)
The program computes ahead of the picture as far as the pipe holds, so an order shows some tenths of a second later.

`PES_COACH_LOG=FILE` writes every order with its frame, `PES_COACH_PLAY=FILE` gives such a file's orders again: state and log are the same match. The scene passes
them on as `--coach-log FILE` and `--coach-play FILE`. Every match the game plays has its orders in a [match file](../match-file.md) too, with all else that repeats it. A match is not saved (`PES_SAVE`) while an order is on its way.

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

## 9. The rest of the Game Plan (25-12-26)

Everything travels the way section 3 describes: the menu's record (`*0x1436F38A0`, side k at `+0x14 + 0x248 k`) is filled from the sides' sheets when the menu opens
(`0x141FC26E0`) and given back to them (team `+0x8E08`) by `0x141FC1590` when it closes. An order is a write into the record in between; one opening carries as many orders
as wait. Pad orders (`level`, `line`, `tactic`, `plan`) and these keep the order in which they were given. C: read in the instructions. SEEN: the order was given in a
running match and the sheet had it afterwards. "Record" is counted from the side's start, "sheet" from the sheet's.

| what | record | PES's setter, and what it checks | sheet | who uses it in the match | |
|---|---|---|---|---|---|
| captain | byte `+0x215` | `0x1408C5C50`: 0 to 39, or 255 | `+0x1438` | 12 functions, among them `0x1405346E0` (how fast a mark is handed on), `0x141F52AD0` (the armband) | SEEN |
| six takers | `+0x20C` to `+0x211` | the menu's is `0x1408E3040`: who is named short taker and holds "second", or the other way round, makes room there for the best of the others | `+0x143C + 4 kind` | free kick `0x1404A8AD0`, corner `0x1404A8620`, penalty `0x1404A90D0` | SEEN |
| three who join the attack | `+0x212` to `+0x214` | `0x1408C5CB0` | `+0x1454 + 4 i` | `0x14051B8B0`, `0x1405F63C0`, `0x1405FC860`, `0x140A63220` | SEEN |
| marks, per preset | preset `+0x91`: eleven places of the opponent, by own place | `0x1408EE630`: three at most on one opponent, a fourth takes the last one's mark away | `+0x844 + 4 (11 preset + man)` | the marking: `0x14052E310`, `0x14052EAB0`, `0x1405027A0` and more | SEEN |
| fluid formation, per preset | preset `+0x9C` | `0x1408C5EF0` | `+0x1469 + preset` | the team's shape: `0x1405CD0F0`, `0x1405CE930` and more | SEEN |
| positions | preset `+0x21 phase`, eleven bytes | `0x1408C5E90`, and the limits of section 3 | `+0x8C8 + 4 (3 (11 preset + man) + phase)` | a copy at `+0x28`, see below | SEEN |
| places | preset `+0x0B + 0x21 phase`, eleven pairs depth, width | `0x1408C5D50` | `+0x1B4`, `+0x268`, u16 each, `+ 2 (3 (10 preset + place - 1) + phase)`; none for the keeper | the same | SEEN |
| substitutions by the computer | `+0x216`: 0 off, 1 late, 2 usual, 3 early (`src/pes/computer_coach`) | `0x1408C5C20` | `+0x1460` | `0x140521000`, `0x140520DE0` | SEEN |
| offside trap by itself | `+0x217` | `0x1408C5C30` | `+0x1464` | `0x1404F6720` | SEEN |
| preset by the computer | `+0x218` | `0x1408C5C40` | `+0x1465` | `0x140500B90` | SEEN |
| attack level by the computer | `+0x21A` | `0x1408C5C10` | `+0x1466` | `0x1404F8350` | SEEN |
| Switch Preset Tactics | `+0x219`, 1 on | `0x1408C5EE0` | `+0x1468` | the pads: `0x1408AF820` gives a side's pad two more orders (0x13, 0x14) when it is on | |

- **Men and places are two things.** In the record a formation's places name their men (`+0x1E4`, by number in the squad). In the sheet positions and marks go by the man's
  place in the squad, depth and width by the place in the formation, and `+0x147C` (a byte a man) joins the two. After a swap they differ. A mark is kept by the places of both
  men, so it stays with the place when two men swap (C: `0x141FC1590`, and the page's swap `0x1408EC600` leaves the marks alone; it only finds a new captain or taker for one who has left the eleven).
- **While a change of men waits**, or the keeper is another one, PES does not carry the new positions over into the copy the match plays by (`0x141FCF130`; the carrying is
  `0x1408C5920`): they count with the change. Seen: with a change waiting the copy stayed as it was. The board shows the plan as set.
- **Which corner taker and which switch is which** is settled by the page's rows (PES's own pictures): Captain, Long FK Taker, Short FK Taker, FK Taker 2, Left CK Taker,
  Right CK Taker, PK Taker, Players to Join Attack; Auto Change Attack/Defence Level, Auto Substitution, Auto Offside Trap, Auto change Preset Tactics. That the record keeps the
  takers in the page's order is C (`0x141FC06D0`). Switch Preset Tactics is `+0x219`: the only
  one that is on in the matches seen, as in the picture, and a saved plan with it off also loses "preset by the computer" (`0x1408FB2B0`); that the two pad orders are Back and Next is INF.
  Our `plan N` works whatever it says: a page that offers the switch has to hold `plan` back itself.
- **PES uses them** (seen, 757-721, takers ordered at frame 1,000): with every kind given to place 2 at home and 5 away, all three corners that came were taken by just these (seed 12,
  frame 13,275; seed 13, frames 8,630 and 28,210); the sheets had 9 and 10, 3 and 4 there. A free kick deep in the own half was taken by the keeper all the same.
- **Free kicks** (seen 26-12-26, /vt/ against /k/, seeds 11 to 24, five-minute halves; long and short taker place 2, second man place 3, both sides): of 15 free
  kicks the named men took 10, the keepers 2 (deep), other men 3. Neither team named any of them before.
- **Penalty taker** (C only): `0x1404A90D0` asks the sheet's taker of kind 5 (getter `0x1408C5080`, `+0x143C + 4 kind`), and takes him if he is on the pitch. No penalty
  came in 18 such matches, so it has not been seen.
- **Seen to act on the match** (26-12-26): from one state (frame 8,000, seed 7), 6,000 frames with one order and without it, the ball and all men compared a frame.
  Naming the captain he already is changes nothing, so a difference is the order's.

  | order | |
  |---|---|
  | `captain` another man | differs from frame 4,213 |
  | `formation` for attack and defence, fluid off | nothing differs |
  | the same with `fluid on` | differs from frame 19 |
  | `default` | differs from frame 17 |
  | `auto switch on` | nothing differs: only the pads read it, and nobody holds one |
  | `auto preset on` | the computer changes preset tactics: in whole matches /k/ went to preset 2 at 45' (seed 11; without the order preset 1 all match) |

- **The armband** (C; seen 26-12-26). The captain is the man of the side's sheet (`+0x1438`, getter `0x1408C5020`). PES moves it on itself: when the computer takes
  him off, the man coming on has it (`0x140520930`), and when he is no longer on the pitch the fittest for it (`0x140521090`); the game plan page does the same for a
  coach's change (`0x1408EC600`). He wears `sleeve_*_cap_*` where the others wear `sleeve_*` (`0x141A85A00`; [pes-re-markings.md](../re/pes-re-markings.md) 4): a
  second mesh on the left arm, textured from the kit's atlas. Seen on the kit's sleeves of /vt/; a team's own player model that covers or replaces the sleeve hides it (INF:
  PES's own picture of such a man was not compared). Seen in a match: after `captain` and a change of the captain the band's owner followed. The Champions League's own armband
  (`cap_sleeve_*`, competition 0x21 only) is left out.
- **Marks** (seen, the same start with and without the order at frame 1,310, some 7,500 frames of play each): with the ball in the own half the man stood within 3 m of the
  opponent he was given in 29, 34 and 11 % of the frames, against 3, 1 and 0 %; mean distance 9.7, 13.1 and 18.0 m against 23.1, 26.1 and 33.7.
- **A saved state** keeps all of it: 90 frames after 27 such orders the state was saved, and the 500 frames from it had the same men, ball, HUD and boards as the unbroken run (only
  the sounds' own numbers differ, and one byte of the camera in the first frame).
- **Without an order nothing changes:** a whole match (757-721, seed 7, 39,270 frames to the end of its after-match scenes) gives the same hash in every frame as the program before
  this work; the boards themselves, whose layout is new, are left out of the hash.
- The computer's substitutions: ours are on from the start (1), because of the menu for a hurt man that nobody would see (section 3). `auto changes 0` turns that off again.
  The value is written to the side in every tick; a saved state has it in `start.txt` (`changes SIDE VALUE`).

### Formations

- PES's list (page "Change Formation", `0x14090CE70`): with one formation for all phases "Default" and fourteen; with fluid formation also the two other phases of the team, between
  them (C and pictures). The fourteen are tables in the program, read by `0x141523430` (preset, which, phase): positions `0x1429803F0`, eleven u32 each; places `0x143508980`, eleven
  pairs of bytes each; names `0x142619960`. Row i goes to the man in place i: nobody is moved (`0x1408ED5C0`).
- "Default" (`0x1408E1760`) is **not** the team's own plan but a plain 4-2-3-1 out of the match's team data (`+0x35960 + 0x138 + 0x690 k + 0x460`), as in PES's picture, whose team plays
  4-2-1-3. Data Management's default (`0x1408E2770`) gives the same to all three presets. `formation 0` and `default` do that.
- The team's own plan, as a match begins with it: `+0x35960 + 0xE58 + 0x258 k` of the match's data, laid out like the menu's record from `+0x3C` on. `--plan` reads it.
- A formation's name is a count of positions: 1 to 3, 4 and 5, 6 to 8, 9 to 12, groups of none left out (`0x14152B200`); the first number of the long form counts likewise.

### What a man shows

| field | from |
|---|---|
| rating at each position | `0x1415130F0` (his record, position, 2). Same as in PES's pictures: CF 109, SS 103, CB 81, back 85, keeper 70. The thirteen bytes a preset at squad man `+0x8E` are not it: they are filled for one mode only, else 99 |
| how well he knows a position | `0x1414C66C0` with the number at `0x142978F90 + 4 position`: 0, 1, 2 |
| own position | the same with 0 |
| how good he is at a duty | `0x14150FD00` (record, kind): 0 to 5 the takers' kinds, 6 joining the attack. 77, 88, 99 as in the picture. The ground of a number: `0x1409156D0`, label and limit at `0x142629E60`: `abilityNumberBg_0` up to 74, `_1` to 84, `_2` to 94, `_3` above |
| hexagon | `0x141513120` (record, corner, 0) |
| condition | squad man `+0x88`: 0 the best, 4 the worst; the menu turns it round (`0x141FC05A0`) |
| cards, hurt, came on or went off | squad man `+0x00`, `+0x01`; `+0x18`; `+0x120` |
| changes allowed | the match's settings (game slot `+0x2C0`) `+0x18` |

His record is `*(*0x143705E10 + 0x50) + 0x35960 + 0x1308 + 0x188 (40 k + number)`. All of these are asked of PES's functions once a man, between two frames.

### Player Details

`CoachMan::details`, asked of PES as its four pages do (from `0x140911C90` on). His record has 108 values, read by `0x1414C66C0` (record, which, where to); tables say which.

| what | which value | PES's texts |
|---|---|---|
| age; height, weight; foot | 0x2D; table `0x142979058`; 0x2A | |
| the 29 abilities, in the page's order: 17 of page 2, 12 of page 3; the last four are steps the page counts from 1 | table `0x142978FD0` | 0x240071, 0x240074, 0x2300B3, 0x240097, 0x240093, 0x240092, 0x240075, 0x240026, 0x24006C, 0x24002C, 0x24005E, 0x24006A, 0x24006B, 0x240028, 0x240096, 0x240095, 0x240006, 0x240072, 0x240078, 0x240098, 0x240073, 0x1C0095, 0x1C0096, 0x1C0097, 0x1C0098, 0x240044, 0x240046, 0x240048, 0x24007B |
| three Inspire stars | `0x141513A50` (record, 0 to 2) | |
| playing style, 0 to 21; whether it shows at a position | `0x1414C0300`; `0x1414C0460` (style, position) | `0x140EA67B0`: 0x19003D ("-"), 0x1600015, 0x1600016, 0x160001B, 0x250002, 0x25005E, 0x25005F, 0x250069, 0x25006A, 0x1600009, 0x250060, 0x250061, 0x250062, 0x25006B, 0x160003B, 0x250064, 0x25006C, 0x250066, 0x250065, 0x160003E, 0x250067, 0x250068 |
| 41 skills, a bit each; the page shows the first ten | table `0x142979100` | `0x140EA67F0`: 0x160004E, 0x1600067, 0x160002C, 0x160004F, 0x1600050, 0x1600068, 0x160005E, 0x160005F, 0x1600069, 0x1600061, 0x160003D, 0x160006A, 0x1600072, 0x1600042, 0x160006B, 0x160006C, 0x1600052, 0x1600062, 0x1600053, 0x1600054, 0x1600073, 0x1600055, 0x1600056, 0x1600057, 0x1600063, 0x160006D, 0x1600064, 0x1600058, 0x160006E, 0x25001B, 0x160004B, 0x160006F, 0x1600070, 0x1600065, 0x250023, 0x160003F, 0x1600071, 0x1600066, 0x1600059, 0x1600030, 0x1600060 |
| 7 COM playing styles, a bit each; the page shows the first five | table `0x1429790D8` | `0x1415132B0`: 0x160000B, 0x160000D, 0x160004C, 0x1600012, 0x160004D, 0x160000F, 0x1600013 |

### 9a. The orders and fields: the contract with the screens

`MAN` is a shirt number, or `#PLACE`, his place in `MatchCoach::man` from 0 (two men of a team may wear one number: the screens send `#PLACE`): the one who has it when the
order comes in. `PHASE` is `kick-off`, `attack` (with the ball) or `defence` (without it); left out: all three. `in N` before an order means preset tactics N, 1 to 3; left
out: the one in use. A line that is not taken is named on the error output and changes nothing.

| order | does |
|---|---|
| `TEAM plan N` | uses preset tactics N |
| `TEAM level up\|down` | attack level |
| `TEAM change MAN MAN` | who goes, who comes, at the next stoppage |
| `TEAM swap MAN MAN` | two men change places; one of them from the bench: the same as `change` |
| `TEAM [in N] slider support\|line\|compactness 1..10` | |
| `TEAM [in N] style NAME 0\|1` | names in section 3 |
| `TEAM [in N] instruction 1..4 WHICH [MAN]` | WHICH 0: none |
| `TEAM [in N] place MAN POSITION DEPTH WIDTH [PHASE]` | position 1 to 12, depth 0 to 52, width 0 to 104; not the goalkeeper's place. With [freehand](pes-port-Freehand.md): position 0 to 12, any man |
| `TEAM [in N] fluid on\|off` | three formations by phase, or the kick-off's for all |
| `TEAM [in N] formation WHICH [PHASE]` | 1 to 14 of PES's list, 0 PES's default |
| `TEAM [in N] mark MAN MAN\|none` | own man, opponent |
| `TEAM copy N M` | preset N over preset M |
| `TEAM default` | all three presets: PES's default |
| `TEAM captain MAN` | |
| `TEAM taker KIND MAN` | 0 long free kick, 1 short, 2 second man, 3 corner left, 4 right, 5 penalty |
| `TEAM join 1..3 MAN\|none` | who joins the attack at a set piece |
| `TEAM auto level\|preset\|trap on\|off` | the computer does it |
| `TEAM auto switch on\|off` | PES's Switch Preset Tactics |
| `TEAM auto changes 0..3` | off, late, usual, early |
| `TEAM lineup 1..3` | before a match only: PES's Auto Lineup Select, by ability, no preference, by form |
| `TEAM simple 1..11` | before a match only: a choice of PES's Simple Settings |

Orders for a side sent behind `match HOME AWAY` go into the teams' own plans before PES loads the match from them, so a `swap` with the bench there costs no change of
men, and hands on the duties of a man who leaves the eleven as PES's page does (`0x1408EC600`). The match is loaded once a frame has brought no more lines: send all of them at once.
`plan`, `level`, `tactic`, `line`, `change`, and whatever comes later, count from the kick-off (seen written 6 frames after PES reaches the kick-off's state, the clock at 0).
`pes_match STATE IMAGE --plan --home TEAM --away TEAM` writes both teams' `pes::MatchCoach` to the standard output, without a match:
men, places, takers, captain and presets were those of the running match. No conditions: they are rolled for each match.

Fields: `src/pes/match_frame.hpp`. `kNotKnown` or a rating of 0: draw nothing there.

Captain, takers and joiners have to be on the pitch: PES's pages offer no others.

### Auto Lineup Select (26-12-26, C and SEEN)

PES has it in the support settings before a match only (the pause menu's list has no such row, pictures). The page (`0x1409072E0`) calls `0x1408FC3C0(side, lineup record,
preset, preset number, option, 0, 0)` with the option of its list (`0x142619DB8`: Unedited, By Ability, No Preference, By Form; four in an exhibition, `0x1408E9530`).
`0x1408FC3C0` takes the method `0x142621590[option]` = {0, 2, 3, 4}, stores it at the side's `+0x21B`, and `0x1408EEE80` picks the men by place, the captain and the
takers for the squad of the match's data (`0x141504580`). Formation, positions and marks stay.

`TEAM lineup 1|2|3`, before the match only, is that call. There is no record of the menu's then: ours is made by PES's constructor `0x1408E09B0`, filled with mode 1 and
the two teams' numbers as the match's owner fills it (`0x141FCE150`), and the team's own plan goes in and out of it (`0x21C` bytes a side, laid out as the record's).
"Unedited" is the order left away. The ties between equal men go by the day's condition, so the page's plan and the match have to roll the same one:

- `condition-seed N` (also `--condition-seed N`) makes PES's program generator anew from N before the men's conditions are rolled (`0x141526F70`). The menu draws one N
  for each pair of teams, asks `pes_match --plan --condition-seed N --order "..."` for the sides, and hands N to the match.
- With it the plan has the conditions: bits 24 to 26 of the word at `+0x144` of a man's record, 0 the arrow down to 4 up.

SEEN: /vt/ against /k/, `--condition-seed 12345`, `2 lineup 1`: the plan and the loaded match have the same men in the same places, the same conditions, captain and takers.
By Form differs from By Ability for /3/ and /a/ (seed 99); for /k/ every method gives the same men. No picture of PES after a choice exists, only of the page as it opens.

### Simple Settings (26-12-26, C and SEEN)

"Go to Simple Settings" of the support settings opens `matchPlan::EasyTacticsSelect` (`0x1408F9E70`): a list of styles. Their numbers and texts (`0x142619DC8`):
1 Switch Formation Only, 2 Default, 3 Long Ball, 4 Quick Counter, 5 Possession Game, 6 All-out Defence, 7 All-out Attack, 8 and 9 Out Wide (Offensive, Defensive),
10 and 11 Down Middle (Offensive, Defensive). Taking one (`0x1408FA730`) puts back the plan as the page found it and calls the Auto Lineup Select's function
`0x1408FC3C0` with that number: PES makes the style's preset tactics (2: the team's default), then picks the men, captain and takers with its option "No
Preference" (an exhibition's). `TEAM simple N` is that call. SEEN: the eleven give different formations, sliders and styles for /k/; after `2 simple 7` and
`2 simple 2` the plan shown and the loaded match have the same formation, sliders, styles, men and captain.

Ours has the row before a match only. PES has it in its pause menu too (picture); what it does with the men on the pitch there is not read, so it is left out.
No picture of PES's list exists: its title (0x3DE008E) and look are INF, drawn with the film PES's other lists use.

**Saving and loading** (Data Management, seen 26-12-26): Save, Load and Default, PES's `gmPlanSaveData` page with up to ten plans, three in sight; a plan is the team's
name and its three preset tactics, kept in `user://game_plans.cfg`, not in PES's save. Saved and loaded in a running match; /k/'s presets loaded onto /vt/ are what the match holds afterwards. **OPEN:** whether PES's saved plan also
holds the eleven, captain and takers (its save and load code is not read).
