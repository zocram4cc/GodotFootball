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

- INF: Replay Control is button 19. The goal's replay reads it at `0x1420B79E3` into `+0x669`, and the replay's vtable slot 1
  (`0x1420B6980`) hands it out. Who asks for it, and what follows, was not traced.
- Which button of a controller 8 and 19 are is not known. PES's own prompt shows A for Replay Control. Here A sends `skip` until Replay
  Control is built.
