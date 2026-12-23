# Step 3: PES's frame above the per-object jobs (FrameLoop, 23-12-26)

Evidence: disassembly of `pes_full.bin` and the live captures `live2/pid1748249` (one match, open play, `MI+0x116c==1`, frame `MI+0x1198` 170..183). Nothing was run natively by me, no code changed. Tags: C = read in the instructions or the capture; INF = inferred.

## 0. Verdict

- A PES logic frame is one run of a `cobra` job graph: 20 scheduler nodes, 15 message queues, 83 listener actors (C).
- One call runs it: **`0x141B4F730(graph, frameCtx)`** (graph live `0xab9da90`). It resets the queues, delivers last frame's messages, runs the DAG, waits (C). GF's frame function should be the match part of this DAG, in PES's own single-thread order (§5).
- Actors of one node run in parallel; nodes are ordered. All 22 players, the referees, the ball, the team AI and MatchControl are **in the same node** (C).

## 1. Dispatch and registry

### 1.1 Mechanics (C)
- Worker `0x141B376D0` -> `0x141B64BD0` -> `0x141B62AC0` (pop job) -> `0x141B4B350` -> `0x141B4F930(actor)`.
- Actor = `cobra::game::impl::JobExecListener` (vt `0x142AC4658`, 0x50 bytes): `+08` input queue, `+10` output, `+18` input 2 (the broadcast queue `0xab9fe20`), `+28` actor id, `+38` user listener.
- `0x141B4F930`: runs the listener's vtable slot 2 `(listener, ctx, msg)` for every record of input 2, then of input 1, where `(id & msg.mask) == msg.value` (`0x141B500F0`); then once more with the static update record `0x143519830` = `{type 2, size 0, value 0, mask 0, 1.0f, 1.0f}`, unless a handler returned non-zero (all match handlers read return 0 on update).
- `ctx` (rdx) = 5 qwords copied from the queue's frame context; `+8` = the actor's output writer. Posting is `0x141B4B560` (seen at `0x14042a92a`).
- Messages posted in frame N go to queue `0xab9fed0`; `0x141B4F730` (`0x141b4f89a..0x141b4f8c8`) moves them to the broadcast queue for frame N+1.
- Gate for every update: the listener's env predicate `vt+8`. For ExecListener it is `ParallelListener` `0x140426C10` = byte `DAT_1436f09c2` (1 live).
- ExecListener update (`0x1404334E0`): `dt = env[+0x5c] / *(float*)0x14351AE54` = 1.0 / **54.0** (C, env and constant read from the capture), passed in xmm2 to slot `+0x10` of each member of the vector at `listener+0x30` (`0x140A8EFF0`). Gate off -> slot `+0x18` (stub) (`0x140A8F0F0`).

### 1.2 Message types (C: handler compares; names unknown)
| type | ExecListener `0x140433760` calls member slot |
|---|---|
| 2 update | `+0x10` |
| 4 | `+0x78` |
| 0x105000d / 0x105000f / 0x1050029 / 0x1050001 / 0x2000001 | `+0x60` / `+0x68` / `+0x58` / `+0x50` / `+0x88` |
| any other | `+0x80`, then `0x140426CD0` (the shared env/message handler) |

Other listeners: ExecDraw also takes `0x1ff0002`; analyze takes `0x1050012`, `0x1050029`, `0x105000e/f`, `0x105002c`; every non-update type ends in `0x140426CD0`.
**What one frame sends:** the update record only, plus in 5 of 40 captures a broadcast `0x1050047` (value 0, mask 0 = everyone) posted the frame before (C). No stoppage was captured, so restart-time messages were not observed. The sender of `0x1050047` was not traced.

### 1.3 Registry (C; identical in seq1583 and seq1637: 83 actors, same addresses, vtables, queues, vectors)
"Node" = scheduler node = stage of §3. Handler = listener vtable slot 2.

| node | id(s) | listener class (name) | vtable | handler | members (slot-2 VA) | class for GF | GF today |
|---|---|---|---|---|---|---|---|
| 2 | 01000000 | `ResetListener@sys` | 0x142969DC8 | 0x14149F2F0 | - | neither (engine) INF | none |
| 2 | 04050000 | `Client@onlinesystem` | 0x1428B0350 | 0x141217400 | - | neither | none |
| 3 | 04020080 | match `BeginListener` | 0x142598FB8 | 0x140426EA0 | - (update calls 0x140A49DB0) | **match** INF | none |
| 4 | 04020004 | `CommandListener` | 0x142599D18 | 0x14042A890 | - (vt+0x28 0x14042A4B0, vt+0x30 0x1404294C0: players' commands) | **match** | `controller/elizacontroller.cpp:986`, `teamAIcontroller.cpp:310` |
| 5 | 0402008c | `sound::app::core::ExecListener` | 0x1429612B0 | 0x14147F6D0 | - | presentation | GF audio |
| 5 | 04020005,07,..,2f (odd) | `ExecListener` "PlayerListener" ×22, player 0..21 | 0x14259B1A8 | 0x140433760 | one `match::Player` each (0x140925750) | **match** | `match.cpp:940-941` -> `team.cpp:614` -> `player/player.cpp:461` -> `humanoid.cpp:352` |
| 5 | 04020031 | `ExecListener` "RefereeListener" | 0x14259B1A8 | 0x140433760 | RefereeChief, Linesman, Linesman (0x140A36760) | **match** | `officials.cpp:52`, `referee.cpp:264` |
| 5 | 04020033 | "BallListener" | 0x14259B1A8 | 0x140433760 | `BallControl` (0x140424BC0) | **match** | `ball.cpp:294` |
| 5 | 04020034 | "MatchMainListener" | 0x14259B1A8 | 0x140433760 | `match::Main` (0x14041E2B0 -> 0x140435B30, RandomInfo) | **match** | `randomInfoProducer->Tick()` in `match.cpp:863-871` |
| 5 | 04020035 | "MatchSubListener" | 0x14259B1A8 | 0x140433760 | `match::Sub` (0x14041ECF0: team AI, `0x1404F6C30` per side) | **match** | `match.cpp:927-941`, team controllers |
| 5 | 0402003d | "MatchControlListener" | 0x14259B1A8 | 0x140433760 | `MatchControl` (0x140421BC0) | **match** INF | parts of `match.cpp:1049-1165` |
| 6 | 04020036 | `CollisionInitListener` | 0x14259A150 | 0x14042B800 | - (update 0x14042B6C0, takes dt) | **match** INF | `match.cpp:2193` CheckBallCollisions, `:1378` CheckHumanoidCollisions |
| 7 | 04020037..3b | `CollisionListener` ×5 | 0x14259A130 | 0x14042B830 | - (update 0x14042B770, job index `listener+0x30`) | **match** INF | same |
| 8 | 0402003c | `CollisionEndListener` | 0x14259A170 | 0x14042B7D0 | - (update 0x14042B640) | **match** INF | same |
| 9 | 04020006,08,..,30 (even) | `PostCollisionListener` ×22 | 0x142596DE8 | 0x14041B840 (-> 0x140433570) | one Player, slot +0x48 = 0x1409F1640 | **match** | inside `humanoid.cpp:352`, `match.cpp:1841` ProcessPesContacts |
| 9 | 04020032 | `PostCollisionListener` (officials+ball) | 0x142596DE8 | 0x14041B840 | +0x48: referees 0x140A367C0, Ball 0x140424C90, MatchControl 0x140421DB0 | **match** | `referee.cpp:264`, `ball.cpp:294` |
| 9 | 01000000 | `Ansel@win@sys` | 0x142969400 | 0x14149C1B0 | - | neither | none |
| 10 | 04020003 | `CommitRegistryListener` | 0x14259B1D8 | 0x1404336C0 | update 0x140432D30: members slot +0x20 (Player/ref 0x1409299A0, Ball 0x140424F70), then publishes the registries | **match** | none (GF has one state, no commit) |
| 11 | 0402008d | `RecordListener` "MatchRecordListener" = the analyze "ten steps" | 0x14259A350 | 0x14042B9F0 | - | **match** INF (detectors, events) | `matchevents.cpp:142` ProcessPesEventStage |
| 11 | 04020083..8a; 15: 0402008b | `mob::Listener` ×9 (crowd) | 0x142614938 | 0x1408CC240 | - | presentation | GF crowd |
| 12 | 01000000 | `FlowListener@flow` | 0x142BB6F48 | 0x141FA0770 | - | neither | GF menus |
| 13 | 01000000 | `TaskManager@sys` | 0x142969310 | 0x14149B870 | task units | neither (engine) INF | none |
| 14 | 04020082 | `RecordReplayListener` | 0x14259A708 | 0x14042E2B0 | - | presentation | GF replay |
| 15 | 04020001 | `ExecDrawListener` | 0x142596E30 | 0x140433700 | 22 Player, 3 officials, Ball, MatchControl; member slot +0x28 | presentation | `match.cpp:1167-1182` UpdateBodies |
| 16 | 04020002 | `CameraListener` | 0x142599578 | 0x1404279B0 | - | presentation | GF camera |
| 17 | 01000000 | `game_mode::MatchListener` | 0x142BBA650 | 0x141FBF060 | - | neither (mode flow) INF | GF match flow |
| 18 | 01000000 | `DrawListener@menusystem` | 0x1427CE738 | 0x140E934F0 | - | presentation | GF UI |
| 19 | 01000000 | `FadeListener@fade` | 0x142B9E628 | 0x141F15B20 | - | presentation | GF fade |
| 19 | 04020081 | match `EndListener` | 0x1425991E8 | 0x1404271C0 | - (update 0x140427100 with dt, 0x140A48630) | **unknown**: not decoded | none |

Live per-capture objects (which actor each framejob capture entered): 1583 player 14, 1584 collision 4th job (0x3a), 1586 mob, 1587 MatchSub, 1588 player 7, 1590 post-collision player 20, 1591 post-collision player 2, 1592 mob, 1594 player 18, 1596 post-collision player 13. So Main's "about 800 functions" = a player's Exec job, "about 660" = team AI, "about 164" = PostCollision, "about 119" = crowd, "11" = one collision job (C).
Every capture shows its queue with exactly one reader left: the other workers drained the node while the hooked thread was held (C: counters; INF: the reason).

## 2. Object order
- Each player is its own actor with a one-member vector; there is no single 22-player walk (this closes `pes-re-teamorder.md` §2.5 "caller of the 22 slot-2 calls").
- Player index = slot in `M+0x10` = `0x1436f3fc0+8k` (`M=*0x1436f3f78`). Actor id = `0x04020005 + 2k` (C).
- Vectors with more than one member, in order: RefereeListener = chief, linesman, linesman. PostCollision 0x32 = chief, linesman, linesman, Ball, MatchControl. CommitRegistry = players 0..21, chief, linesman, linesman, Ball. ExecDraw = the same + MatchControl (C).

## 3. Parallel and ordered

DAG (node -> successors; node 0 = start, node 1 = end with 18 dependencies) (C):
`3 Begin -> 4 Command -> 5 Exec(28 jobs) -> 6 CollisionInit -> 7 Collision(5) -> 8 CollisionEnd -> 9 PostCollision(24) -> 10 Commit -> {15 ExecDraw+mob, 16 Camera -> 17 game_mode -> {11 analyze+mob -> 14 Replay -> 19 Fade+End, 18}}`; 3 -> 12 Flow -> 13 TaskManager -> 7.
- **Ordered:** a node starts when all its predecessors finished (queue writer counts; node dependency counter `+0x94`).
- **Parallel:** jobs inside one node, on 4 logic workers (in seq1583: tid 1008 running, 996/1000/1004 asleep in `0x141B37DA0`).
- **PES's single-thread order** inside a node: a node's jobs sit in an array `[node+0x58]` in ascending actor id and are popped **from the end** (`0x141B65D90`, batch 1). So node 5 = MatchControl, MatchSub, MatchMain, Ball, Referees, players 21..0, sound; node 9 = officials+ball, players 21..0, Ansel; node 7 = collision jobs 4..0 (C). This explains the live "descending 21..0" order and the side tick entering before player 21 (`pes-re-teamorder.md` §2.3).
- **Race in PES itself:** node 5 runs team AI, ball and players concurrently (live timing in `pes-re-teamorder.md` §2.3 shows them overlapping). The Commit node after it suggests each reads the previous frame's published state, so order inside node 5 would not matter (INF, not proven).
- Correction: the analyze listener `0x14042B9F0` runs **after** Commit, at the end of the frame, not before the team tick (`pes-re-tick-order.md` §3 is wrong for this).

## 4. Frame-start hook and replay (C unless tagged)
- `0x141B4F730`: called only by the logic driver thread (tid 1032: `0x141B3F840 -> 0x141B55FB0 -> 0x141B4F730`, parked in the graph wait `0x141B65E70`). At entry the previous run has been waited for and nothing of the new one is posted. Once per logic frame: INF.
- Single-thread mode: write u32 0 to `graph+0x78` before the call; `0x141B66D90` then kicks `0x141B66DB0` with priority 0, which drains every job on the calling thread (`0x141B66EE0..0x141B66F04`).
- A replay must still stub the waits and signals: `0x1423D90E0` (wait, infinite), `0x141B38A10` and `0x141B37E50` (signals; `0x141B65A10` calls the latter for every node it releases, even in this mode).
- Second choice of boundary: handler `0x1404271C0` (EndListener), but Fade shares its node.

## 5. GF's frame function

Call PES's **listener handlers** (not the member slots), so PES's gate, dt and message switch stay PES's. Signature `u32 handler(Listener* rcx, JobCtx* rdx, const Msg* r8)`. A static table of (handler, listener) in this order replaces the job graph:

```
pesFrame():
  broadcast = pending; pending = {}                       // 0x141B4F730
  for actor in table:                                     // serial order below
      for m in broadcast, then the actor's queue: if (actor.id & m.mask) == m.value: handler(l, ctx, m)
      handler(l, ctx, &update)                            // {2,0,0,0,0,1.0f,1.0f}
```

| # | actor (listener handler) | reaches | replaces in `src/sim/onthepitch` |
|---|---|---|---|
| 1 | Begin `0x140426EA0` | `0x140A49DB0` | - |
| 2 | Command `0x14042A890` | pad/COM commands | `elizacontroller.cpp:986`, `teamAIcontroller.cpp:310` |
| 3 | MatchControl `0x140433760` | `0x140421BC0` | period/flow parts of `match.cpp:1049-1165` (INF) |
| 4 | MatchSub `0x140433760` | `0x14041ECF0` | `match.cpp:907-945` (holder recompute, mental image, score rows, team controllers), designated-owner and stalemate block `match.cpp:948-1045` (GF scaffolding) |
| 5 | MatchMain `0x140433760` | `0x140435B30` | `randomInfoProducer->Tick()` |
| 6 | Ball `0x140433760` | `0x140424BC0` | `ProcessBallStage` `match.cpp:852-861`, `ball.cpp:294` |
| 7 | Referees `0x140433760` | `0x140A36760` ×3 | `ProcessRefereeStage` `match.cpp:840-850`, `officials.cpp:52`, `referee.cpp:264` |
| 8 | Players 21..0 `0x140433760` | `0x140925750` | `match.cpp:939-941`, `player.cpp:461`, `humanoid.cpp:352`, the `Write*/RunPes*` calls (`teamAIcontroller.cpp:3459-3700`) |
| 9 | CollisionInit `0x14042B800`, Collision ×5 `0x14042B830` (4..0), CollisionEnd `0x14042B7D0` | `0x14042B6C0`, `0x14042B770`, `0x14042B640` | `CheckBallCollisions` `match.cpp:2193`, `CheckHumanoidCollisions` `match.cpp:1378` |
| 10 | PostCollision officials+ball `0x14041B840`, then players 21..0 | `+0x48` slots | `match.cpp:1841` ProcessPesContacts, goal-line/goal check `match.cpp:1069-1125` (INF) |
| 11 | CommitRegistry `0x1404336C0` | `0x140432D30` | - (new: required before anyone reads next frame) |
| 12 | Analyze `0x14042B9F0` | ten steps | `matchevents.cpp:142`, and its early position in `match.cpp:881-889` |
| 13 | End `0x1404271C0` | `0x140427100` | keep until decoded |

GF keeps (presentation, fed after step 13): UpdateBodies `match.cpp:1167-1182`, camera, replay, crowd, audio, UI. The GF clock/frame lines `match.cpp:1049-1058` go when PES's own counter `MI+0x1198` is written by the calls above (which call writes it was not checked here).

Needs GF's memory to hold, besides the objects: the listener objects with their vectors at `+0x30`, env refs (`+0x28` predicate, `+0x48..` MatchEnv ref), `DAT_1436f09c2 = 1`, and a `JobCtx` with an output writer that `0x141B4B560` can append to.

## 6. Which order matters, and the proof
**Done, 23-12-26 (Main):** the order inside node 5 matters (221 to 326 words of about 64,000 a frame) and PES's next frame agrees with the
serial order; figures in `tasks/23-12-26.md`. The node list of a capture at the hook is the vector at graph+0x2C0.
- Between nodes: fixed by the DAG; keep it.
- Inside node 5 and node 9: PES does not fix it. Capture pair test: two consecutive `0x141B4F730` entries A and B (every=1). Replay the graph from A three times with `graph+0x78=0`: (i) PES's serial order; (ii) job array of node 5 reversed; (iii) players first, team AI and ball last (swap entries in `[node5+0x58]`). Diff (i)/(ii)/(iii) against each other: identical logic memory = order-free, GF may use (i). If they differ, the differing words name the shared state, and only those decide: compare with B. A word that B matches in none of the orders is either a real PES race or input from outside the graph (pads, other threads: render, streaming, audio keep running between A and B), so compare logic memory only.

## 7. Not checked
- Decompiled bodies of Begin, End, CollisionInit/Collision/End, TaskManager, game_mode: their match/presentation class is INF or unknown.
- Message type names and the sender of `0x1050047`; any stoppage or set-piece frame (other messages may appear, and `DAT_1436f09c2` may drop).
- Node 5 data dependencies (who reads whose same-frame writes).
- Which team players 0..10 are. The GF line ranges in §5 are from reading `match.cpp:838-1203` only; GF's per-function content was not compared with PES's.
- That the menu/loading screens use this same graph; another match has other addresses (take `graph` from `rcx` at the hook).

Scripts (read-only over captures): `gf-Throughput-scratch/frameloop/ (work drive)` (`reg.py` registry, `q11.py` node job order, `nodes.py`/`q9.py` queues and records, `threads.py` all thread stacks, `asm.py` disassembly).
