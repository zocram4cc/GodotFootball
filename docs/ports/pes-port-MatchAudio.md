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

## PES's own decisions (24-12-26)

PES's sound listener `0x14147F6D0` runs in the match: it loads its parts and banks, walks its own trees (`su`, `se`, `ch`, `sa`, `rc`) each frame, and starts, turns and
stops its cues. `apps/pes_match_sound.*` stands below it in the place of PES's voices and CRI ADX2, and hands every start, stop and level on (`SoundEvents()`).

**What drives it (C).** Two things outside the match's frame, which `pes_match` does once a frame: PES's main loop calls the sound system's update `0x1414814E0`, and
a thread (`0x14148DC30`) opens the cue sheets asked for, one step (`0x141485170`) every 20 ms. Without them the sheets of the old match were closed and none opened, so every
start failed with `0x80000110` ("no such cue in an open sheet", `0x141B7EE70`).

**The open sheets (C, 28 in the capture).** A list at `*0x1437F1820`, walked by the word `+8` (the newest first). A node: CRI's object `+0x18` (its bytes `+0x18`, its name at
`*+0x1F0`), a mask `+0x28` (1 commentary, 2 chants, 0xFFF8 and more the rest), a number `+0x2E`. A cue is looked for by name in the sheets whose mask meets the order's.

**An order (C where not marked).** `0x141B746F0(order, u64* handle)`, 0 when it plays; the handle is written behind the second argument, 0 on a failure.

| at | what |
|---|---|
| `+0x00` | the cue's name |
| `+0x08`, byte `+0x2C` | pairs selector, label, and how many: `Match_Cheer=Normal`, `Match_Chant=Normal`, `Country=Country_231`; they choose among a cue's tracks |
| `+0x10` | a tag for calls to a group |
| `+0x14` | the cue by number, when bit 0 of `+0x30` is set; no order seen does |
| `+0x18` | fade in, ms |
| `+0x1C` | where in the cue it begins, ms (INF: CRI's start time, parameter 0x76) |
| `+0x20` | a number for the player, INF its voice pool: 5 the bed, 6 the two crowds, 0 else |
| `+0x24` | a float, handed on when above 0; 0 in all orders seen |
| `+0x28`, `+0x2E` | the kind (0: a cue by name), the mask of sheets |

There is no volume in it. The level comes later by handle.

**A handle.** Bits 0 to 15 the voice, 16 to 47 a running number (kept at `0x1437F1844`), bit 48. Calls by handle go through `0x141B7FDC0(what, id, argument)`, where the id can
also be -1 (all), bit 49 (a cue: sheet number in bits 32 to 47, cue number below; the cue's index in our voices) or bit 50 (a tag).

| call | the application's | does |
|---|---|---|
| `0x141B7A450(id, ms)` | `0x1414813B0(id, ms, now)`, `0x1414813D0` for all | stops; ms -1 is without the cue's release (INF), 0 with it, else a fade |
| `0x141B79330(id, &flags)` | `0x141480C10` "does it play?" | bit 0x100000, from the start to the end; an unknown handle is an error, which means no |
| `0x141B7A3C0(id, volume, ms)` | `0x141481390` | level; not seen in a match yet |
| `0x141B79C20(id, control)` | `0x1414811A0` | an AISAC control by name, value, ms |

The answer to "does it play?" comes from the cue's `Length` in the sheet, in frames of the match, so a run repeats: 0xFFFFFFFF plays until it is stopped; 0 is a door to a cue of
another sheet, whose length counts. Before that, PES asked again for what it believed not to be heard.

**Controls seen (C).** `AISAC_Excite_Home`, `AISAC_Excite_Away` on the bed `SE_AMBIENT_NORM` and on the chant `SP_BASE_*`; `AISAC_ExciteControl_H` on `SE_H_AMBIENT_EXCITE`,
`AISAC_ExciteControl_A` on `SE_A_AMBIENT_EXCITE`; 0 to 0.8 and between. PES sets them in every frame, `SoundEvents()` has the changes.

**The conditions.** 99 functions, 24 bytes a row from `0x142952DA8`, called by `0x14144A190`. 20 of the 23 that were answered "not so" are PES's own again: their bodies had
only been moved into the packed part (constants there are `xor`ed with a word of data) and translate like any other: possession, foul, own goal, powerful team and
sixteen more. So a jump into the packed part does not mean that a function is hidden; `pushfq` on its way does. Behind the check are (`src/pes/guarded/sound.cpp`):

| function | question | asked by | answer |
|---|---|---|---|
| `0x141467170` | `CheckDerbyId(number, 0)` | commentary | **C.** The match's competition record holds "a derby" at `+0xC31B` and its number at `+0xC320`; 0 asks for any derby |
| `0x141E56200` | the play-offs of the leagues with two half seasons (71, 72, 76, 77) | `CheckCompetitionKindEx`, `CheckPlayoffLeagueVariousData` | **C**, what the readable ones leave |
| `0x14147D6F0` | a cup's finals, knock-out with or without groups before it, not the first leg | `CheckCompetitionKindEx`, kinds 25 to 29 | INF; the match for the third place is still answered no |
| `0x141E55E40`, `0x141E55E60` | a whole cup, a whole league | the champions' music, `BGM1_*_CHAMP_CP_` or `LG_` | INF |

**Derbies.** `Derby.bin` (254 rows of 12 bytes: two clubs, then number in 10 bits and kind) is file 10 of the database (`0x1414F2CE0`). `0x1414BB110` looks two clubs up,
`0x141FC6710` notes the result for the match, in an exhibition too. Clubs that are not in the file have no derby: none of the 210 of the install at hand is.

**Competitions.** The number (0 to 217) is 0 in an exhibition. PES takes it from the match's place in a league or cup (settings `+0x08`, `+0x0A`, 0xFFFF for none; `0x141FC64E0`,
`0x141E53910`), and only in a game mode that has them (`0x141FDFF10`, mode at `*0x143704E38 +0xF0`: 7 is the exhibition). So nothing in our menus can choose one. The conditions'
**kind** (`+0x8C`) is another thing: settings `+0x28`, 1 to 6, from those same modes.

**The commentary is chosen, but never heard (C, OPEN).** In a match PES's `Commentary` part is made, runs every frame and picks sentences (`0x14143E7D0`, `0x1414433E0`; 10 in the first
1,500 frames of an exhibition, 14 with the competition set to the Champions League's knock-out), yet no cue of its sheets is ever asked for. The way from the picked sentence to an
order (`0x141443600` on) has not been followed. That is the next step for the commentary. The derby is only asked about in the introduction (trees `RC_01_*`), which a match that starts
at the kick-off does not reach; `CheckDerbyId` itself was called directly on a derby put into PES's table: yes for its number and for 0, no for another.

**Also in the way, once:** `strtok_s`; the commentary's files in a folder `xxx` that stands for its language (the install has `eng`); the chant's name `0x141491440`; the
middleware's ears `0x141489930`, left out; closing a sheet, where CRI waits for players of its own that play nothing here (`pes_match_sound.cpp`, at the end).
A floating-point fault in the development build means that hidden code was run (it leaves MXCSR broken): `break pes_fn_15ABC3522`, the first `pes_fn_14...` below names it.

**Saved states** hold what plays (`sounds.txt`): the sounds go on with their handles and come once more as starts. A state saved without the listener cannot be used.

## The goal's cheer (solved 24-12-26)

- **The conditions are 290, not 99.** The table goes on: rows of name, function, flag (24 bytes) between `0x142952000` and `0x142955600`; `CheckMatchEvent` is `0x141461860`.
- **The crowd's part queues its cue (C).** `SU_12_A` chooses `SE_H_GL_01` or `SE_A_GL_01`; `0x14143F3A0` puts an order into the list of `0x14147FD40`, `0x14147FC20` asks each order
  every tick, and this one waits 250 ms (`0x141444320`, timer `0x1414965B0`) before it starts the cue.
- **The cause was our clock.** `0x141B34AD0` (clock to ms) answered the match's seed whatever it was asked. Now `0x141B34A30` counts the match's frames, and only the two calls that
  start the random numbers get the seed. In the run the cheer starts 15 frames after the goal.
- **`EC_GOAL_*` makes no sound. It is a timetable (C).** Each cue of `Event_Control.acb` is a track of waits (0x07D1, ms) and marks (0x04E3 with a number, 0x04E5 with a number and a
  text). `EC_GOAL_Z0001`: 41 after 9 s, 42 after 18 s. CRI hands them to `0x14148D3D0` {text `+0x10`, playback `+0x18`, number `+0x20`}, `TellMarks` does it now; `0x1414405D0`
  makes steps of them that `CheckSequenceData` reads. After 41 the chant begins (seen). After 42 the speaker's tree `SA_03` is walked, but nothing of it starts: OPEN.
- **`CheckElapsedSecBackupEvent` (`0x141457410`)** lies in the packer's code and is translated like the rest. It answered no always until the packer's returns were read right
  (`pes-port-KickOff.md`, section 4); now it gives the emulator's answer in 166 of 166 cases (one match, frames 3619 to 6420, every 150; 56 of them with an event of this half). What
  it does, read off its answers: the event comes from `0x141479BF0`, one of another half never counts, and the time is the frames since the record's second frame (`+0x08`) over 54.