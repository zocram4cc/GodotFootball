# The pause's Replay

PES's pause has the button Replay: the play so far, with cameras of your choosing. Here: how PES opens, plays, steers and leaves it, what we do in place
of PES's menu, and what is still open. A goal's replay and its cameras: [pes-re-skip.md](pes-re-skip.md), "Replay Control".

Verdicts: **C** read in the code or seen in a run, **INF** inferred, **OPEN** not known.

## 1. Opening it

| what | where | verdict |
|---|---|---|
| The pause's handler for the button named `replay` sends the match message `0x105000A` | `0x1404D75D0` | C |
| Two more handlers send the same message; which screens they belong to | `0x1404DA7A0`, `0x1404DBDA0` | OPEN |
| `ProcessMatchReplay` (`Match/MatchReplay`, vtable `0x1428CD318`) hears it, asks for the screen `match_replay`, and later `match_replay_finish` | `0x1412F6230`, `0x1412F7E70` | C |
| The match owner sets its replay's kind (byte `+0x2D`) to 0 and goes to its state `0x11`. It does this only while its byte `+0xD7` is set | `0x141FBF060` | C |
| Its first step stops the match (`0x1050002`, `0x1050004`), makes a `match::Replay` and has the recorder close its clip (`0x105000D`) | `0x141FDBFF0`, `0x141FDBE70` | C |
| The replay reads one controller, picked by `0x141FB1740` or by the word at `+0x10` of `*0x1437F47F0` | `0x141FDBE70` | C |

**How far back.** The recorder keeps a ring of frames. Its length is the word at `0x1436F5114`, or `0x294` = 660 when that word is 0 (`0x140A8A170`, C).
In a run the ball stood still from the replay's 661st frame on. At 60 logic frames a second that is the last 11 seconds of play.

## 2. Steering it

The button numbers are PES's own ([the table](pes-re-skip.md#replay-control)).

| button | what it does | where | verdict |
|---|---|---|---|
| A | the next of four cameras | `0x1420B74FC` | C, seen |
| B | starts and stops the playback (byte `+0x0C`, speed 1.0) | `0x142173A70` | C for the code; only the start was seen |
| right stick, sideways | moves through the replay at 1.25 times the stick, past a dead zone of 0.1 | `0x142173A70` | C, seen backwards |
| d-pad left, right | moves at -0.5 and 0.5 | `0x142173A70` | C, left seen |
| Y with LB, RB | jumps to the start, the end | `0x142174A00`, `0x142174A40` | C, seen |
| LT, RT | chooses the player the camera follows | `0x1420B7806` | INF |
| Back | hides or shows the bar (byte `+0x3F4BE`, button 28) | `0x1420EBB06` | C for the code |
| X | saves the replay (button 19) | `0x1420B79E3` | C |

The stick and the d-pad leave the playback stopped. The replay did not end by itself: in a run without a press it still held its last picture after
10,000 frames (C, seen).

**The bar** is the film `common/menu/general/game2dReplay.bin`, filled by `0x1420EB0C0`. Its texts name a button by the byte `0x11`, `j` and a letter:

| letter | field | button | verdict |
|---|---|---|---|
| a | `text_select` (Toggle Display) | Back | INF |
| b | `text_option` (End) | Start | INF |
| c | `text_playLast` | Y | C |
| d | `text_circle` (play, pause) | B | C |
| e | `text_cross` (camera) | A | C |
| f | `text_save` | X | INF |
| g, h | `text_playLast` | LB, RB | C |
| i, j | `text_L2`, `text_R2` | LT, RT | INF |
| n | `text_fastFoward` | right stick | C |

C here means the button the bar shows did that in a run. Letters k to m appear in none of these texts.

## 3. Leaving it

The skip button (8, Start) sets the replay's byte `+0x11` (`0x1420B4180`, C). The owner ends the replay (`0x141FDB320`, `0x141FDB440`), goes back to
state `0x10` and sends `0x1050003`, which starts the play again (C).

The replay leaves the match's screen faded out (`0x1420B33B0`, C), for whoever comes next to fade it in.

## 4. What we do in place of PES's menu

The order `replay`, taken in play only (`apps/pes_match_flow.cpp`):

1. **Stop first.** `0x1050004`, and one frame later `0x105000A`. With `0x105000A` alone, only the owner's own stop of section 1 comes, a frame late: the
   ball ran a frame ahead of the players after the return, and the match went on differently. That PES's own pause stops the match this way is INF.
2. **Fade in after.** With the replay over, the screen's fade is run in (`0x141F15F00`'s work, half a second; the duration PES's menu uses is OPEN).
   Without it the next goal's film ran a frame longer.
3. **Hold the picture** while the replay loads: PES has no wipe over it, and its players are gone before its camera has a picture.

The controller reaches PES as in a goal's replay (`apps/pes_match_pads.cpp`). Back is button 28, which our saved matches' controllers lack, so the game
hides and shows the bar itself, and the bar stays hidden in the next replay. "Save Replay" is cut from the bar, because nothing is saved and X does
nothing. When the replay ends, the game opens the pause again.

## 5. Measured

All in `pes_match`, /3/ against /cgl/, seed 7, five-minute matches, compared field by field with `tools/dev/compare_frames.cpp`.

- **Without the order** a whole match of 33,214 frames equals that of `main` (`045d85470`).
- **Random buttons.** Three whole matches opened the replay 33 times between them, with every button but Start pressed at random inside, and left it by
  the skip button. All ran to their end, and no function was missing from the layer.
- **One replay**, over 4,600 frames: the ball is equal in every frame. The players' joints differ in 10 frames, by up to 1.6 cm. Camera, scoreboard,
  popups and sounds differ too, and the nets by under 1 mm.

### A match with two replays takes another course (OPEN)

Replays asked for at frames 5,000 and 26,000 of one match, the replays' own frames left out:

- after the first return, joints differ for 9 frames, by up to 1.6 cm; after the second, for 9 frames, by up to 0.5 cm;
- about 750 frames after the second return the match parts from the one without replays and stays apart to its end.

Ruled out:

- **The stop and the resume.** The same two stops and resumes without a replay leave ball, players and statistics equal over the whole match. Camera,
  scoreboard, popups and sounds differ there too, so those differences come from the stop.
- **The program's random generator** (`0x1437066A8`): equal after a first return, checked on an earlier build. The match's and the players' own
  generators were not compared.

What the replay changes is not known, and neither is whether PES does the same. PES itself would have to play one match twice, with and without a replay.

## 6. Seen, not looked into

- In one picture, taken while the left stick moved the camera, a stretched player model filled the screen.
- Some players have oddly coloured limbs in close-ups.

## 7. Help, the other missing button

PES shows the command list of the controls (`Match/MatchCommandList`). It was not built here.

- The page is `0x1404CC2D0`, which loads `common/menu/system/selectHelp.bin` and `common/menu/parts/cmnIconNew.bin` (C).
- `0x1404CC840` goes through the commands group by group, and `0x1404CCDE0` says for each whether it shows, by a bit in the user's record (C).

It would take drawing `selectHelp.bin` with the menus' page code, and reading from the two functions' tables which text and which button icons each
command has (OPEN).
