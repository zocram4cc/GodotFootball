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

**The bar** is the film `common/menu/general/game2dReplay.bin`, filled by `0x1420EB0C0`. It stands in the lower third of the picture: its place is
`game2d_replay` in `game2dLayout.bin`, 105 from the left and 865 down on a screen of 1920 by 1080 (C, the file). Its texts name a button by the byte `0x11`, `j` and a letter:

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
- **One replay**, over 4,600 frames: the ball is equal in every frame. The players' joints differ in 10 frames, by up to 1.6 cm (see below). Camera, scoreboard,
  popups and sounds differ too, and the nets by under 1 mm.

### After a replay the match can take another course

It can, and PES's own code makes it so. It depends on the moment the replay is opened, not on how many there are.

- **The cause (C).** PES moves its men with animations and, at times, a man's body with its physics (`fox::ph::RigidBodyCore`) as well. When the match's
  owner goes into state `0x11` (any replay) or out of it, `0x141FD5200` switches those bodies off and on by `0x141AEA140`. Nothing but the state decides it
  (`0x141FD5246` to `0x141FD52B2`). Switching off sets their speed to zero (`0x1418820A0`, seen in the replay's first frame).
- **What follows (C).** A man whose body the physics was moving comes back without his speed. His joints differ by up to 1.6 cm at first, and by nothing
  about ten frames later. His body keeps differences in the last digits. They show again when the physics next needs them: in the match below, some 755 frames after the return.
- **At other moments it may leave no trace (C, two tried).** After a replay asked for at frame 26,000 of the same match, ball and men were equal to its end.
- **PES does the same (INF).** The code above is PES's and has no other condition. PES itself was not watched doing it.

| replay in the match above | against the match without one |
|---|---|
| at 5,000 | ten frames of small differences, then ball and men equal to the end |
| at 26,000 | equal to the end |
| at 25,663 | parts some 755 frames after the return |
| at 5,000 and at 26,000 | parts in the same way: the first replay had moved the second onto that same moment |

Goal replays later in the match may show other clips and take longer or shorter; why was not looked into.

A saved match keeps every replay and skip with its frame, so repeating it gives the same match (`docs/match-file.md`).

The bodies were found by putting single words of the memory after a replay into the memory of the same match without one, and playing on.

## 6. Seen, not looked into

- In one picture, taken while the left stick moved the camera, a stretched player model filled the screen.
- Some players have oddly coloured limbs in close-ups.

## 7. Help

The pause's button Help opens PES's command list (`Match/MatchCommandList`, `godot/match/hud/pes_help.gd`). The page is `0x1404CC2D0`. It draws the film
`common/menu/system/selectHelp.bin` (C).

### What it shows (C unless said)

| level | rows | heading |
|---|---|---|
| top | Command List, Game Tips | Help |
| Command List | Attack, Skill Controls, Defence, Common Controls, Set Piece, Goal Celebration | Command List |
| a category | its commands: Attack 11, Skill Controls 6, Defence 5, Common Controls 7, Goal Celebration 2 | the category |
| Set Piece | seven kinds of set piece (free kicks for and against, corners and so on), each leading to its commands | Set Piece |
| a command | its name, and under it every way of doing it, with the pad's buttons | the category, or the kind of set piece |
| Game Tips | the tips of kind 1 in the loading page's table `0x1434C2590`, 158 of them (`0x140E53D40`) | Game Tips |

- The names, texts and order are read from the program's tables (`0x1425ADEB0` to `0x1425ADFE8`, `0x143448C80`). The ranges of the categories are in
  `0x1404CC840`.
- "When playing towards" and an arrow follow the title of Attack and Skill Controls. They follow Defence too, except with the two upright cameras, 9 and 10
  (`0x1404CD7B0`).
- On a command's page, the shoulder buttons turn to the command before or after, through all commands and then all tips (`0x1404CD1E0`, `0x1404CD230`).
  Back goes to the list the command is in (`0x1404CCE60`).

### By side, controller and mode

- **Side:** no difference. Nothing in the page asks for the side.
- **Coach Mode:** no difference. Nothing in the page asks for the mode, and our matches, which run in Coach Mode, get the same page.
- **Controller:** the page reads the record of the user who opened it (`*(*0x143705E10 + 0x50) + 0x980 * user`):
  - `+0x32`, the kind of pad, and `+0x33`, the button settings, say which picture a text's button is. In our match both are 0.
  - `+0x53`: when it is 0, the skill commands `0x0B` to `0x0F` come from a second table, `0x143448FE8` (`0x1404CC740`). In our match it is 0.
  - `+0x58`: a set bit marks a command as new, and PES puts its "new" picture beside it (`0x1404CCDE0`). The bits hide nothing: every row shows. None of
    the command list's bits (5 to 16) is set in our match's record (`0xFFE00000`), so no mark shows, and we draw none.

These values were read in a running `pes_match`. That a match in PES itself on this PC has the same is INF.

### The button pictures in a text

A text names a button by the byte `0x11`, a letter and a second letter. `0x140E2AD90` picks the reader by the first letter (C):

| first letter | meaning | reader and table |
|---|---|---|
| `j` | the button as it is | `0x1427AE3B8` |
| `l` | the button an action has in the user's settings | `0x140E26530`, `0x1427AE420` |
| `o` | a stick or the d-pad | `0x140E267B0`, `0x1427AE4B0` |
| `t` | a d-pad direction, which turns with the upright cameras | `0x140E26690`, `0x1427AE490` |

The pictures are in the table at `0x1434C0660`. Our page puts them in place of the tags before it draws a text. What the tag `i` with a digit does has not
been read (OPEN); we drop it.

### Rows that are not true in our game

PES shows the same page in Coach Mode, so ours does too. But in our game **no player can be steered**, and no button shown does what its row says: during
play the game does not pass the pad on to PES. Every row is untrue for that reason. Five of them name something a coach can still do, with our keys
(`F1` in a match shows them):

| row | our keys, home and away |
|---|---|
| Switch Preset Tactics | `A` `D`, left and right arrows |
| Switch Attack/Defence Level | `W` `S`, up and down arrows |
| Advanced Instructions | `1` to `4`, `7` to `0` |
| Defensive Line Control | `X` `Z`, `.` and `,` |
| Quick Substitution | `E`, `Enter` |

Some Game Tips also speak of controls. The tips are the install's own: on this PC, the 4cc pack's.

Proposal: keep PES's page as it is. Its rows become true when a player can be steered. We do not write our keys into PES's texts, and `F1` shows them.

### Inferred, or not seen in PES

No picture of PES's page is at hand. These are INF:

- the plates under the page and under the rows (`cmnPlateBasePopup`, `cmnPlateChoiceArea`);
- the line height (45), where a long line breaks, one line for each press when a text scrolls, and the dark letters on the light plate;
- the thumb of the scroll bar, at the film's own length;
- that the pause's button carries the page's title, text `0x6C0030`; its picture is `matchMenuIcon_operationList`;
- that the pause's row of buttons, seven of them now, moves along by one when the chosen one passes the fifth. PES's row before a match does so
  ([pes-re-prematch-menu.md](pes-re-prematch-menu.md)); the pause's was not read.
