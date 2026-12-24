# MatchAudio: PES's sounds in its match

`godot/match/pes_match.tscn` plays PES's ball contacts, net, whistle, crowd ambience and goal roar, from the user's own sound files.

## The parts

| Part | Where |
|---|---|
| Cue sheets (`.acb`, `@UTF` tables), AFS2 archives, HCA 2.0 decoder | `src/pes/sound_bank.*`, test `tests/pes_sound_bank_test.cpp` |
| PES's condition trees (`common/sound/config/Se/se_config.bin`), loaded at run time | `src/pes/sound_rules.*` |
| The match's event records, one `pes::MatchSound` a frame | `apps/pes_match.cpp` (`KeepEvent`, `ReadSound`), `src/pes/match_frame.hpp` |
| Banks, streams, crowd reactions | `src/gdext/pes_audio.*` (`PesAudio`) |
| Players, levels, `--sound-log` | `godot/match/audio/pes_audio.gd` |

## Proven

- **Where the events are.** Every match event goes through `0x140A3DC40(store, record*)`: `record+0` is the kind (names at `0x1434A6250`: 0 MATCH_STATUS,
  7 BALL_TOUCH, 9 BALL_BOUND, 16 RESTART_READY), the payload starts at `+0x14`. PES's sound conditions read the same records (`0x140A3E190`), so
  `pes_match` wraps the recorder. PES's sound listener (`0x14147F6D0`) stays skipped: unskipped, frame 1 reaches `0x141452E30`, which the translated
  layer does not hold.
- **A touch's payload:** `+0` kind (names at `0x1434F80E0`: 5 SHOOT, 6 DRIBBLE, 8 CATCH, 14 OBJECT, ...), `+4` side, `+0x1C` restart kind, `+0x20` body
  part (`0x14344A990`: 3 and 6 the feet, 10 the head), `+0x24` foot part (`0x1434A5CA0`), `+0x38` object hit (`0x1434A5C20`: 1 post, 2 crossbar, 11
  back net), `+0x5C` the ball's velocity before (int16, 0.0625 m/s). Seen in the recorded match: the shot at frame 1369 (kind 5, 86 km/h), the ball
  in the back net at 1427 (kind 14, object 11), a header at 328.
- **The condition evaluators** are a name/function table at `0x142953A00`..: `CheckBallSpeed` `0x141462150` (whole km/h, |v| * 3.6),
  `CheckBallSpeedPrevBallTouch` `0x1414567C0`, `CheckBallBoundSpeed` `0x1414562E0` (samples 1 and 2 of the ball's path), `CheckFootHitPart`
  `0x141457620`, `CheckBallTouchPart` `0x141456900`, `CheckBallCollisionPart` `0x1414563D0`, `CheckBallTouchKindHistory` `0x1414621E0`,
  `CheckSetplayKind` `0x1414623D0` (`MI+0x1554`), `CheckMatchStatusStart` `0x141458510` (`MI+0x1574`: 1 half's end, 3 goal, 4 out, 5 foul).
- **The trees** `SE_01` (body touches), `SE_02` (posts, bar, net, boards), `SE_03` (bounce), `SE_04` (whistle) give the cue and its position
  (`SE_BALL_POS`, `SE_REFEREE_POS`, ...). A count before a condition's name opens a new alternative (OR); else AND.
- **The waves** are HCA 2.0 without a cipher (no key is needed). The decoder equals clHCA's output to 2 LSB on the whistle, a kick and the crowd
  ambience, and on the first 5000 samples of both channels of a goal roar. A synth item of type 7 plays a sequence; a sequence of type 7 is a
  selector whose tracks carry their label (`Match_Cheer`, `Weather`) in `TrackValues`.
- **`SE_PL_WHISTLE_GOAL` has no track** in referee packs A, B, C and F: PES's goal has no whistle of its own.

### Onsets

Movie writer captures (30 pictures a second, 48 kHz `.wav`), stadium 29, from the recorded match. "Contact" is `(frame - first frame) / 54` s;
"onset" is where the cue's own waveform is found in the `.wav` (normalised cross-correlation).

| frame | event | cue | contact s | onset s | match |
|---|---|---|---|---|---|
| 123 | shot-speed instep touch | SE_PL_BALLHIT_INSTEP_05 | 2.259 | 2.274 | 0.98 |
| 328 | header | SE_PL_BALLHIT_HEAD_03 | 6.056 | 6.071 | 0.98 |
| 379 | bounce | SE_PL_BALLHIT_BOUND_03 | 7.000 | 6.920 | 0.93 |
| 412 | inside-foot touch | SE_PL_BALLHIT_INSIDE_01 | 7.611 | 7.669 | 0.86 |
| 437 | inside-foot touch | SE_PL_BALLHIT_INSIDE_01 | 8.074 | 8.017 | 0.83 |
| 451 | outside-foot touch | SE_PL_BALLHIT_OUTSIDE_03 | 8.333 | 8.342 | 0.78 |
| 504 | inside-foot touch | SE_PL_BALLHIT_INSIDE_04 | 9.315 | 9.335 | 0.95 |
| 1423 | goal | SE_A_GL_01 | 0.796 | 0.819 | 0.34 (under other sounds) |
| 1427 | ball in the back net | SE_PL_BALLHIT_GOALNET_05 | 0.870 | 0.908 | 0.94 |
| 4477 | kick-off ready | SE_PL_WHISTLE_KICKOFF | 0.685 | 0.705 | 0.35 |
| 4532 | kick-off touch | SE_PL_BALLHIT_INSIDE_03 | 1.704 | 1.740 | 0.84 |
| 4591 | touch | SE_PL_BALLHIT_GENE_03 | 2.796 | 2.807 | 0.94 |

The rows are of three runs: 1-600, 1380-2000 and 4440-4600 (the first two hold no whistle but the goal's empty one, hence the third). The
crowd's level was lowered after these runs; run 1380-2000 taken again gave the same onsets within 50 ms.

## The mix, measured

Frames 900-4572 (68 s) rendered by the movie writer, once whole and once with the looping bed only; their difference is the cues.

| What | Value |
|---|---|
| Peak of the mix / clipped samples | 0.466 (-6.6 dBFS) / 0 |
| Crowd bed | -38.2 dBFS rms |
| Goal roar, loudest half second | 17.5 dB over the bed |
| Ball touches, loudest 50 ms | 7 dB under to 8 dB over the bed; peaks -33 to -17 dBFS |
| Ball in the net | 18 dB over (the roar with it) |
| Start after the event | 30-50 ms (a drawn frame and the writer's buffering); kick-off whistle 413 ms, of which the cue's own delay is 350 |

No recording of PES is among the captures, so the crowd's level against PES's is not checked. Next: record PES's sound of one match
when it runs.

## Inferred or designed

- **Crowd reactions follow PES's supporter trees only in part.** `su_config.bin` is read now (format below); `PesAudio::Crowd` names
  the cue a tree would for the events the frame carries (goal, ball out to corner, goal kick or throw, shot wide, save, post or bar,
  foul, card, restart ready, kick-off). Where the tree weighs a chance or a shot's result, the tree's fallback leaf (`_GENE`,
  `ConditionNone`) is taken; the side fouled is the one that last had the ball. The same cue drives the crowd's animation through
  `common/mob/control/mob_anime_control.xml`.

### `su_config.bin`

WESYS, then `u32 n`, n x 12-byte section headers {hash, offset, size}; sections in pairs (a tree's shape, its records), then a table
and the cue name pool. Shape: `str name, u32 count`, per node `str type, str id, u32 children`, per child `u32, str id` - a link node
(`L`) instead `str tree, str node` (empty tree: a node of this one). `R` root, `C` condition, `L` condition with links, `D` a cue:
its record starts with the name's offset in the pool. 151 trees' worth of conditions read about a hundred kinds of state; the chance
level (`0x141456930`, +0x24A0C), the excitement (`0x1414574F0`, +0x25C58) and the shot's result (`0x14145D0A0`, +0x24FAC) come from
the object PES's sound listener fills, which does not run here. Next: port that listener's writers of these three; then the trees can
be walked whole, and the excitement cues (`SE_x_EXCITE_*`, `CHANCE_FAILED_*`: the crowd standing for a chance) with them.

A synth item of kind 5 is an outside link: `OutsideLinkTable` names a cue of another bank (`region_yeh_mid`, ...), which the card,
foul, save and miss cues hand on to; it plays with the outer cue's volumes, and its own sends if it has any.

In the banks a track may start its note with command 2003 (note and number) instead of 2000, and several banks name the same cue,
some with silence only: the first that gives a wave plays.
- The side that scored is the one whose opponents' keeper is near the ball; a touch's keeper is the nearest man of its side (slots 0 and 11).
- The crowd's bed is `SE_AMBIENT_NORM`; which ambience PES's `CrowdNoise` starts, and its excitement AISAC, are not read.
- Levels are PES's: each wave's volume commands on its synth, sequence and track (87, hundredths), times the volumes of the
  categories it names (65; `PES2021.acf` `CategoryTable` -> `CommandTable`), times its loudest send (111: bus, ten-thousandths) down
  the first bus setting's `BusTable`/`BusLinkTable` to the master. The unit of 87 is inferred from its range and the category
  values. Not run: the buses' effects, the categories' AISACs and ducking (`ReactTable`), the user's volume options (full), random
  volume commands. The distance fade is still ours (30 m full level): PES sets its 3D source distances from code, not read.
- Referee pack A always (the frame does not say which referee). `CheckProcessingSide USER` is false (nobody plays), so corner kicks use the foot
  cues. Selector labels are fixed at `Normal` and `Fine`.

## Open, with the next step

| Open | Next step |
|---|---|
| Foul, offside, half-time, full-time whistles and the line-out whistle are wired but not heard: the recorded window has none that was captured | Capture around frame 10706 (ball out, `MI+0x1574` 4) with `PES_FROM=10690`, `--sound-log` |
| Crowd reactions from PES's trees | Parse the failing sections of `su_config.bin` (`SU_00`, `SU_01`, ...: their node lists differ) and decompile their condition functions from the table at `0x142953A00` |
| Slides and jostles (`SE_05`) wired to records SLIDING (28) and PLAYER_CONTACT (5), none seen in frames 1-4000 (a fall, record 15, is heard at 330); the sound is placed at the ball, PES's is at the man | Find a slide further on; decode the record's man (words 0 and 1) |
| Footsteps, not ported. Read (`0x141492930`): 25 slots of 0x28 bytes at `0x1437048D0` (one a man: position, `+0xD` speed class 1-4, `+0xE` in use); of the slots within 20 m of the listener (`0x141492F10`, x+z distance) the 4 nearest each loop `SE_PL_FOOT_FAR_01` with `AISAC_Footstep_Speed` at 0.3 / 0.5 / 0.7 / 0.9 by class | Find the writer of the slots' position and class (not `0x1401E6460`, the static init), then run the AISAC's graph on the cue's volume |
| Keeper shouts, player voices, chants, announcements | Not looked at |
| The bounce at frame 379 is found 80 ms before its contact (the other onsets lie within 60 ms after or before theirs) | Capture 370-390 with the crowd bed off and read where the wave starts: a wrong variant in the match, or an earlier sound |
| Ducking, bus effects, 3D source distances | Read `ReactTable`; find PES's calls that set a source's min/max distance |

## Seeing it

The frame grew (`MatchSound`), so a recording made before this has the wrong size: record again with `pes_match STATE IMAGE | head -c ... > FILE` and
set `PES_REC`, `PES_FRAME_BYTES` (18300 here). `--sound-log` prints `SOUND frame F cue C waves N drawn D`.

## PES's own decisions (24-12-26, development build with `PES_SOUND=1`)

The release build runs with it as well (2,849 frames, then its time was up; layer of 72,928). With `PES_SOUND` set, `pes_match` leaves PES's sound listener `0x14147F6D0` in its place instead of answering for it. In a match PES loads then (capture, `match 757 721`),
PES loads its parts and banks, walks its own trees each frame and starts its cues. 4,780 frames, the entrance skipped, 66 cues, among them (C, seen):

| who | cues |
|---|---|
| ball | `SE_PL_BALLHIT_INSIDE_01..04`, `OUTSIDE_`, `INSTEP_`, `INFRONT_`, `GENE_`, `BOUND_01` |
| referee | `SE_PL_WHISTLE_KICKOFF` |
| crowd, home (`H`) and away (`A`) | `SE_AMBIENT_NORM`, `SE_H_AMBIENT_EXCITE`, `SE_H_KICKOFF`, `SE_A_EXCITE_LV3_02`, `SE_H_CHANCE_FAILED_LV2_01`, `SE_A_TURNOVER_02` |
| chants | `SP_BASE_Z0001` |
| players' voices | `SE_PV_OF_PRESS_GENE`, `SE_PV_OF_NEED_PASS_02`, `SE_PV_DF_PRESS` |
| HUD | `SE_HUD_BIG_OUT` |

- Every start goes through `0x141B746F0(order)`; `pes_match` wraps it and the development build prints a line `CUE FRAME NAME`. The order: name `+0x00`, a pointer
  `+0x08` (only from `0x141480F40`; INF: what is heard in space), a number `+0x20` (5 the bed, 6 the two crowds), volume `+0x24`. The answer is negative
  (`0x80000110`), INF: the middleware has no bank loaded. Stops do not pass here: OPEN.
- What was in the way: `strtok_s`; the commentary's files, asked for in a folder `xxx` that stands for its language (the install has `eng`); three functions behind
  the outside check (`src/pes/guarded/sound.cpp`: the chant's name, two questions about the competition); the middleware's ears `0x141489930`, left out.
- The conditions are 99 functions, 24 bytes a row from `0x142952DA8`, called by `0x14144A190`. 23 of them reach hidden code and answer "not so" (RE-APPROX,
  `kUnreadConditions`), `CheckPosession`, `CheckConditionForFoul`, `CheckOwnGoalScoreSideHistory` and `CheckPowewfulTeam` among them: cues that hang on those are missing or wrong.
- A state saved without the listener (all of `states/`, `idle` too) cannot be used with it: the listener missed the match that was taken down (a fault in its first frame).

**How to go on.** The listener is left out by default (`Sound` answers for it); only a program started with `PES_SOUND=1` has it. Development build, from a state whose
match still has PES's own sound (the capture, not one of `states/`), orders `300 match 757 721` and `1000 skip` by `PES_COACH_PLAY`; it came to frame 4,780, where the time was
up. What stopped it on the way, in the order met, and what stands there now:

| stop | what it is | now |
|---|---|---|
| `0x1449BDBC0` | `0x141491440`, the chant's base name of a region | written from the table in memory and its caller |
| `0x15B2B8790`, `0x15B2BA8A0` | `0x141E55E40`, `0x141E55E60`, questions about the competition | "no" |
| owner state 0xD step 3 waits | the commentary's `rc_config.bin` in the folder `xxx` | read from the language the install has |
| `0x14143D0A0` "leaves the image" | no hidden code: it calls a runtime function through the import table, which the emulator does not answer | translated with what it calls |
| a floating-point fault a little later | the outside check, run by the emulator, leaves the control word (MXCSR) broken | 23 conditions answered "not so", `0x141489930` empty |

So a floating-point fault in this build means: a hidden function was run. `break pes_fn_15ABC3522` in gdb stops in it, and the first `pes_fn_14...` below names it.

Next: 1. write out the hidden conditions a match needs first (`CheckPosession`, `CheckConditionForFoul`, `CheckOwnGoalScoreSideHistory`) from the trees that ask them and their
readable neighbours; 2. find where a cue is stopped and how loud it is; 3. what `+0x08` of the order points to; 4. compare the cues with those of `src/pes/sound_rules.*`
for the same frames; 5. a state without a match saved with the listener on, in the place of `idle`.

**Proposed for the frame (not added).** Up to 16 a frame: `struct MatchCue { char name[40]; uint32_t number; float volume; float place[3]; uint8_t has_place, stop; }`,
beside a count. The number is the order's `+0x20`; place and stop only once 2 and 3 are answered.
