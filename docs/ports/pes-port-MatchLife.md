# MatchLife: a PES match's life, run offline (23-12-26, Main)

Everything here comes from one capture (`live2/pid1916686/seq28042`) carried on natively by `native_replay.py run`: no rig, one core.
C = observed in such a run or read in the instructions; INF = inferred.

## 1. The match plays by itself (C)

- 3 frames in a row against PES's own captures: 22 of 22 animations and both team AIs identical after each; players 14, 7, 1 of 22
  (the stack-padding words of `tasks/23-12-26.md` add up; 23 words of all match objects differ for another reason, the same 23 each time).
- 9,000 frames: ball out at 2267 and 4163, set pieces ready 181 frames later and taken, goal at 6976, celebration, kick-off, play at 8778.
  About 2.1 ms a frame.
- What the run needs from the system: memory, locks, handles (`AnswerTheSystem`). No thread, no file, no clock.
- From the second frame on it enters at `0x141B55FB0` (the kernel's frame: registry, then the graph) and sets `graph+0x78` = 0 each time: the graph
  takes that word and leaves "all workers".

## 2. Loading (C)

`match::Match` (`*0x1436F3F78`) steps its load in `0x14041AAE0`, one step a frame, the step at `+8`:

| step | does |
|---|---|
| 0 to 3 | waits for the database and the resources (`0x141E943B0`) |
| 4 | `0x1404187B0` constructs 22 `Player` (`0x1409211E0`) and 3 officials (`0x140A35A00`); `0x140418940` constructs and registers the listeners |
| 5 | `0x14041CF80`: match info, resets |
| 6 to 27 | `0x14041A390(match, side, man)`: one man a step: `0x140922D40` sets him up from his record and gives him model and `AnimePlayer` |
| 28 | waits until every man's model is ready (`0x140419E80`), broadcasts `0x10B0003` |
| 29 | idle: the match runs |
| 30, 31; 32 to 52; 53 | loads all men, or 21 of them one by one, again (kits, half time: INF) |
| 55 to 59 | restart: `0x14041A710` places the men, then waits; 59 broadcasts `0x1050003` |

Test: the live match put back to step 4 with its 22 player slots emptied. PES constructed them in one frame, set them up in 22 and was idle again
after 25 (0.1 s). The rebuilt `Player` 0 lacks none of the live one's objects but five that its first tick fills (`X+0xAD20`, `+0xAD28`,
`+0xC6F8`, `+0xC700`, `+0xC708`), and its `AnimePlayer` none.

- **`0x1050001`** ("ready") must reach the men before their first tick: slot 10 (`0x1409224D0`) builds the ragdoll's bodies. Without it the tick reads a
  null array in `0x141AF71D0`. Senders: `0x141FD15C0`, `0x141FD1690`, `0x141FD4ED0`.
- With it the rebuilt men stand at the touchline and walk on, each with his own height, for about 50 frames. Then the contact code
  (`0x1408C31C0`) loops: the old players' listeners were still registered beside the new ones (INF). So this is not yet a match from nothing.
- The gate `DAT_1436F09C2` is recomputed by `0x140426C60`; it is shut while a match loads.

## 3. The owner (C for the calls, INF for the names)

`game_mode::MatchListener` (`0x142BBA650`, update slot 2 `0x141FBF060`) steps the whole life in `0x141FD5200`, states 0 to 21. State 8 creates the
match (`0x141FE20A0` > `0x141FE34C0` > constructor `0x1404123A0(this, 0x4020000)`), state 12 its world (`0x141FE8D10` > `0x140419250`), 14 on: the
pre-match. The match's destructor is `0x1404133C0`. States 4 to 11 load files.

**GF should run this listener, not fill records.** The next test is the same thing whole: destroy, then state 8 on, which needs files. `run --files DIR`
answers them (the six CRI calls and the reader's two worker stages); written, not yet compiled.

## 4. The replay, from the recorder to the playback (C)

Seen in one offline run: goal at frame 6976, replay at 8603, 25 recorded people read from the buffer at 8607.

**Recording** is part of the frame. `RecordListener` (`0x14042E120`) writes one frame of unit 0 (`0x140A8D190` moves the cursor, modulo 660;
`0x141EB1310` the total) while the director's flag `+0x27DF` is 1 (copied to `MI+0x11B7`). `0x14044B5F0` decides it each frame:
- on, when no screen fade runs and play is 1; `0x14044BFB0` also begins a take at a restart (`0x140A8ED70`);
- off, when a fade runs, or 4 s (`0x141E532E0` x 4: INF seconds) into a stoppage.

**The clip** of a goal is kept by `0x140A8B6A0(manager, 6, 0, 0)`, 271 frames after it.

**The director** `0x14044C880` (`*0x1436F3F88`) runs a script of step numbers (`+0x878`, the current one at `+0x8F0`): step > byte table 0x14044CD50 >
address table 0x14044CCC4. The scripts seen:

| stoppage | script |
|---|---|
| goal | 3 4 45 **1d** 3 11 8 23 16 12 13 14 15 e 34 19 1a |
| ball out | 3 b 45 1e 10 23 16 12 13 14 15 d 34 19 1a |
| ball out, with a replay (`live2/pid1267009/seq53249`, the capture older notes call the goal replay) | 3 b 45 a 11 **1d** 23 16 12 13 14 15 e 34 19 1a |

3 to b, 8: scenes (`0x140446390` > `0x14047C830` > the FixDemo manager `0x141F59050`); 45: recording off; **1d: replay**.

**The start.** Step 1d (`0x14044B1D0`): if the last two frames of unit 0 hold people (`0x140A8D4C0`), sends `0x1050004` and **`0x105000B`**, else goes on.
The match owner (`0x141FBF060`) sets the replay's kind (1, `+0x2D`) and state 17; its first step sends `0x105000D` (`0x14042F000`: the recorder closes the clip
and answers `0x105000E`), which starts mode 4 (`+0x2B`): `0x141FDB520` > `0x1420B2B70` > the playback `0x142174140` > `0x142175540` > `0x14217DEF0` for
each person. The end (`0x141FDB440`) sets state 16 and sends `0x1050003`. Other kinds: `0x105000A` 0, `0x105000C` 4 to 6, `0x1050038` 3.

**What it needs from outside the frame:**
1. A tick (`0x141F16540(fade, seconds)`) for the wipes: PES holds one until its film has played, which it does not here, and the replay waits for the end
   (state 5). PES's drawing (`0x141F17B70`) ticks the cross-fades itself; one tick more halves every change of scene.
2. The renderer's release of a pose buffer (`0x14195D010` waits for it).
3. Files. The goal scenes ask for `cpk_dat/common/demo/fixdemo/goal/cut_data/goal_celebrate_0077_{base,mayaL0x,mayaL1x,outH10,outH11}.fdc`, then
   `goal_celebrate_0118_{base,mayaL0x}.fdc` and `goal_A_flag_sniper00_RB.fdc`; without them they time out. The playback stays in one state after its
   first frame. INF: it waits for the people's models.

## 5. The frame in our C++ (C, unfinished)

`native_replay.py cpp` runs a frame twice on one capture, as PES's code and as the layer, and compares all memory. What the layer lacks is lent from
PES's code and named, so it can be translated and tried again.

- Two runs of PES's own code differ in 5 or 6 words of 69,163: the measure's floor.
- The whole-scope pass had missed what only the job graph's tables name: 352 functions of seq28043. With those, what they call and three rounds of
  the loop (1,529 functions, 14 s to translate, the last 8 not compiled yet), the layer runs seq28042 until a jump to address 0: 68,154 of 69,265
  words are PES's (what the stopped frame did not reach counts as different). INF: the stop is the lent `0x140039813`, a label inside a body: PES's
  code returns through the frame the layer pushed, whose return address is 0.
- The function check's 142 differences in seq28043: 64 reached a function the library lacked. All 42 that differ in graphics memory first, and the
  reference counts beside them, skip a draw command, because `0x141957C50` (the device's allocator) answers 0 by design (`stubs.json`). The rest are the
  models of locks, clock, thread number and signals. **One is unexplained: `0x140A364F0`** (officials): the pointer at 0x339A8F40.

## 6. Plan for GF

1. The frame in C++ to its end, then many frames, against PES's code on the same capture (section 5): no GF change needed for the proof.
2. A match from nothing on a capture: `0x1404133C0` destroys, `MatchListener` states 8 to 14 create and load; files from `--files`.
3. The same calls on GF's `PesMemory` after `PesBoot`: the boot already runs PES's constructors, file reader and anime engine on the mapped image.
   So the `.rdata` window of `pes-port-TranslatorGaps.md` section 4 is not needed: the image serves those reads. What GF must supply is what PES's
   menus leave for state 0: the teams, the men and the match settings. **Open: the list of what states 0 to 13 read from outside.**
4. GF draws from the match's objects, and the old paths go (`pes-port-FrameLoop.md` section 5, deletion lists in FramePlayer and FrameTeam).

## 7. The tool

`native_replay.py run CAPTURE --frames N` with `--word` (values that changed after a frame), `--hook` (every call of a function, with arguments),
`--set`, `FRAME@ADDRESS=VALUE`, `--call`; `watch --word` names the instruction that writes a word. A question "who calls it, when, with what"
over minutes of play takes seconds here and needed a rig session before.
