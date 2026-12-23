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

**GF should run this listener, not fill records.** The next test is the same thing whole: destroy, then state 8 on, which needs files.

## 4. The replay system's open questions, answered (C)

| question (`pes-re-replay-system.md` §9, ReplayRecorder4 §5) | answer |
|---|---|
| who records | `RecordListener` (`0x14042B9F0`, `0x14042E120`), in every frame: node "analyze" of the frame plan |
| the cursor | `0x140A8D190` (+1 modulo 660), after `0x141EB1310` counts the frame total |
| when it stops | from the ball going out to the restart; `0x140A8ED70` (from `0x14042E120`) begins a new take at each restart |
| what keeps the goal | `0x140A8B6A0(manager, 6, 0, 0)` from `0x140464B9F`, 271 frames after the goal: unit 0 into unit 6 |
| what starts the scenes | `0x14044C880` > `0x140446390` > `0x140446B20` > `0x14047C830` > `0x141F59050` > `0x141F59380` > `0x141F420B0` > `0x141F2F450` |
| what they need | `cpk_dat/common/demo/fixdemo/goal/cut_data/`: `goal_celebrate_0077_{base,mayaL0x,mayaL1x,outH10,outH11}.fdc`, then `goal_celebrate_0118_{base,mayaL0x}.fdc`, `goal_A_flag_sniper00_RB.fdc` |

Without those files the scenes time out (`0x141F2F340` polls each frame), and none of the playback functions (`0x142174140`, `0x142175540`,
`0x14217DEF0`, state 7) ran. Next: answer the file requests from the user's install, then see whether a goal reaches them.

## 5. The tool

`native_replay.py run CAPTURE --frames N` with `--word` (values that changed after a frame), `--hook` (every call of a function, with arguments),
`--set`, `FRAME@ADDRESS=VALUE`, `--call`; `watch --word` names the instruction that writes a word. A question "who calls it, when, with what"
over minutes of play takes seconds here and needed a rig session before.
