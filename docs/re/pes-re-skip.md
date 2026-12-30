# PES's skip button in the match

PES has no pause during a scene: its button ends the scene, where PES allows it. In this program the order `skip` is that button
(`apps/pes_match_flow.cpp`, `SkipScene` and `__wrap_match_driver`). The game sends it for `Space`, and for `Escape` while a scene or a
replay is on the screen.

There is no single skip in PES. Three kinds of scene each look for the button in a place of their own:

| scene | who looks for the button | what the order `skip` does |
|---|---|---|
| walk-in, the cup's ceremony | the scene's film itself | asks the film's own conditions, then sets the two bytes a press sets |
| goals, cards, substitutions, half time, full time, shoot-out | the driver of the match, `0x140445E90` | puts an order into the first pad's record while the driver runs once |
| replays | the replay, `0x1420B4180` | sets the replay's own mark "is to end" (`+0x11`) |

What an order does depends on when it comes:

- In play it does nothing.
- After a goal PES prepares the celebration while the players still run off. An order in that time drops the celebration, and the replay
  follows at once.
- For the walk-in it waits until the walk-in's film plays, because the match may still be loading.
- For the ceremony it does nothing until the film plays.

The highlights at a break have orders of their own, `highlights next` and `highlights end`.

The next three sections were read from the code of PES 2021's program, and their addresses are in its image. "What the runs showed" is what
was seen.

## Walk-in and ceremony

Every film in a match is a fox `FixDemo` player. While it plays (step `+0x1D8` is 6), it asks for the button itself (vtable slot 13,
`0x141F57440`). The answer is no when:

1. its byte `+0x4E` is set: this film does not listen;
2. slot 20, `0x141F59DC0(player, 1)`, says the film may not be skipped now;
3. the film is a goal's (first scene number `0x30001` to `0x301B5`) and the player's holder (`+0x1B0`) forbids it;
4. none of seven pads has button 8 down.

On a yes, slot 9 (`0x141F18CC0`) sets `+0x54` and `+0x56`, and the film ends at that step, if it may be skipped at all (`+0x4B`) and
everything is loaded.

The walk-in and the ceremonies (scenes `0x70001` to `0x7001C`, and `0x7001F` on) listen. `0x141F60890` sets `+0x4E` for all other films of a
match, so these never answer the button here.

## Goals, cards, substitutions and breaks

The director (`0x1436F3F88`) plays these films. His driver `0x140445E90` runs once a frame and works out one yes or no:

- It goes through the 24 pads' records (`registry::CommandInfo`, `0xB4` bytes each). A pad asks to skip when an order stands at `+0x30` of
  its record. The driver looks only whether there is one, not which.
- `0x14047D660` then says whether this pad may skip now. For a goal it asks `0x140478CE0`, which among other things compares a time.
- A byte of the match's state (`+0x177F`, read by `0x140A3C020`) counts as a yes too. Its meaning is not known.

The yes goes down through `0x14044C880` to the phase that plays, and that asks `0x14047C2D0`. It puts the director into state 12, which ends
the film (`0x14047CF42`), or into state 13, which drops a film that still loads.

## Replays

`0x1420B4180` is asked in every frame of a replay. It first checks whether this replay may be ended (`0x141F15A50`, `0x1420B4010`), then
reads button 8. It also answers yes when the replay's byte `+0x11` is set, and `0x1420B4460` looks at the same byte before each clip. Another
class of replay sets that byte itself when button 8 is pressed (`0x1420B9D73`).

## What the runs showed

Seen on 29-12-26 in whole matches of 711 against 701, stadium 29, played without a picture:

- **Without `skip`** a ten-minute match (74,197 frames) and a cup final with its ceremony (74,292 frames) equal those of the build before,
  in every frame.
- **With `skip`** every match ran to its end.

| scene | frames without a press | with a press |
|---|---|---|
| walk-in | 6,773 | ends 5 frames after it |
| goal's celebration | 292 to 1,121 | ends 6 frames after it |
| replay of a goal | about 1,200 | 25, pressed from its start |
| the cup's ceremony | 4,038 | ends 32 frames after it |

A match goes on differently after a skipped scene, because its play starts again earlier.

In the game itself, a film of two goals with `Escape` pressed in the first one's celebration, right after the second one, and in both
replays: each cut goes through the cup's wipe as usual, and the pause menu stays closed.

## Replay Control

Read from the code and tried in a match on 29-12-26.

**What it is.** A goal's replay asks its pad for button 1, A, in every frame (`0x1420B74FC`). Each press puts the next of four cameras of
PES's in place: `CameraLow`, `CameraUp`, `CameraPlay`, `CameraWalk`, then the first again. The byte `+0x64C` holds the number of the camera
that runs, the replay's own one too (`0x141B39020`); from any number above 3 the press leads to `CameraLow`.

After one press of A the replay no longer ends by itself: a replay that ended after 1,212 frames without it still ran after 140,000. The skip
button ends it. The other buttons leave its end as it is.

**What steers a camera.** The cameras' own code, `0x142174000` to `0x142180000`, reads the pad:

| read | where | what for |
|---|---|---|
| axis 1, buttons 12 and 13 | `0x142178F0E`, `0x142179872`, `0x14217B28C`, `0x14217C2B7` | one value: the stick, or the two buttons for its ends |
| axes 2 and 3 | `0x142179EEB`, `0x142179F45`, `0x14217BABA` | the camera's two directions (INF) |
| buttons 3, 4, 5, 7, 10, 11 | `0x1421741BF`, `0x14217B21A`, `0x14217BA0C` to `0x14217BA9A`, `0x14217C3F6` | not traced one by one |

In the first three, LT and RT also choose a man (`+0x64D`), back and forward, and pass over those who are not there (`0x1420B7806`). INF: the
man the camera follows.

**X saves the replay.** That is button 19 (`0x1420B79E3`). The match's owner then goes to step 5 (`0x141FDB6F0`), which opens a page of PES's
save system (`savesystem::ListSaveFlow`); the bar on the screen calls it `text_save`. While the word at `0x140A86560` is not 0, as during that
page, the replay and its cameras take no buttons.

**Which button is which.** PES numbers the buttons itself, and a text says what each number stands for: `B19B14` is "number 19 is the
controller's button 14". The kinds are `B` a button, `A` an analog one, `M` and `P` the ends of a stick, `K` a key of the keyboard
(`0x14258F8B0`). There are two such texts for an Xbox controller:

| text | numbers | when |
|---|---|---|
| `0x142AC5CC0` | 0 to 17 | what the pads' library gives a new pad |
| `0x14258F640` | 0 to 51 | what the game puts in its place (`0x140402660`) |

| number | button | number | button |
|---|---|---|---|
| 0, 19 | X | 8, 27 | Start |
| 1, 20 | A | 9, 28 | Back |
| 2, 21 | B | 10, 11 | left, right stick pressed |
| 3, 22 | Y | 12, 13 | up, down |
| 4, 5 | LT, RT | 14, 15 | left, right |
| 6, 7 | LB, RB | 16, 17 | B and A again |

The controller's own order is taken to be that of XInput's bits (INF). It fits: 8, which skips, is Start, and 1 is A, as PES's prompt shows.

Our saved matches have the smaller text, so their pads have 18 buttons. All that Replay Control asks for is among them. The save button is
not, and it stays so: its page has not been tried here. The larger text comes when the byte `+0xBA` of the game's root (`0x14149A470`) changes to 1.

**The keyboard is part of pad 1.** For the first pad `0x140402660` adds the keys of the user's settings to the text. The settings in the saved
match `st_net` have `X` for A, `A` for X, `D` for B, `W` for Y and `V` for Start. The arrow keys are the left stick.

**How the input gets there.** PES reads the controllers in a thread of its own (`0x141B5C880`), which does not run here. Its input step,
`0x140402D80`, a job of every frame, takes over what was read. Two questions about windows stand in between, and `pes_match` has no window:

- Is the game's window in front? The byte `+0xB8` of the game's root says so. While it is 0, the input step holds all pads at rest
  (`+0xAC` of the pad manager). In the running PES it is 1.
- Is the replay's bar the menus' window in front (`0x1420C2E60`)? If not, the owner sets the word at `0x140A86560` to 2, and the replay takes
  no buttons.

**Whose controller.** The replay listens to one pad, the number in its byte `+9`. In the match tried, the away team's goal named the second pad.
INF: the scorers' side.

**How it is done here.**

1. `godot/match/pes_replay_pad.gd` gathers what the controllers and the keyboard hold and sends it as the order `pad`. The keys are those
   above; `system.conf` can change those of the buttons. Meanwhile they do nothing for the coaches.
2. `apps/pes_match_pads.cpp` shows that to PES in a replay alone, a goal's or [the pause's](pes-re-match-replay.md), as the pad the replay listens
   to. At any other time both pads are at rest, or the match would take a press for a coach's.
3. Before each frame of the replay it calls `0x141B5DFA0`, which reads the controllers. PES's whole round (`0x141B5DB50`) would ask
   DirectInput too, which has no devices here.
4. For the length of the replay the byte `+0xB8` is 1. `0x1420C2E60` always answers yes.

Start, Space and Escape still skip.

**The bar.** The game now draws PES's replay bar (`game2dReplay`) whenever PES shows it, and hides or shows it on Back. In the pause's replay PES
shows it at once, in a goal's replay after the first press of A (seen, 30-12-26). It stands in the lower third in both.

**Which replays take buttons** (C, read from `PES2021.exe` and measured in matches). `0x1420B6AB0` turns the replay's event (byte `+0x0F`) into its kind
(byte `+0x0A`), and `0x1420B8270` runs each kind in its own way. The bar follows the byte `+0x668`, which only the hand-steered replay `0x1420B5740` sets.

| kind | seen for | buttons and bar |
|---|---|---|
| 1 | a goal (event 1) | after A |
| 4 | a shot that missed (event 6) | none; it ends by itself |
| 10 | the pause's replay | from the start |

**Tried.** Each A put another camera in place, the stick moved it, LT and RT chose another man, seen in the game. Without a press a whole match
is the same, frame by frame, as before the change. Four whole matches with random buttons in every replay (27 goals), each replay ended by the
skip button, came to their end in `pes_match` and were the same as in `pes_match_emulate`. The first version on `main` had been tried in the emulator
build only and stopped at every goal's replay: `pes_match` lacked the functions behind the pads, the cameras and the replay's bar.
