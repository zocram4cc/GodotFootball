# Step 3: PES's per-player frame job on GF memory (FramePlayer)

Tree `gf-Throughput` 3d6e1c05d, read-only. Capture `live2/pid3798748/seq075` (`pdrvw_140925750`), replayed in the emulator (one man, one frame).
Scratch: `gf-Throughput-scratch/step3-player/` (`livein.txt` = every block with offsets and reader functions, `xp.json` = X and P bytes with reader PC, `entered.json` = the 482 functions, `p.txt` = P ranges against GF constants; the scripts beside them).

## 0. Verdict

- The wrapper cannot run on GF's memory yet. Live-in: **17,582 bytes outside stack/TEB** (CONFIRMED by replay; the replay returned, err None). GF builds only part of the P object and the side ctx. It builds nothing of the job's own object X.
- The job enters **482 functions; 480 have a `pes_fn` in the committed layer**. `14159F3E0` and `14159FB70` have no file in committed or `whole` (both appear in `tools/dev/translate/results*.json`; import model INF). Only 16 of the 482 are called by GF directly today.
- Committed `pes_fn_1406EE3D0` has two arms that abort: `OUT-OF-SET CALL 0x1407246E0` and `0x1406EE640`. This capture does not take them. Both exist in `whole`.

## 1. Corrections to the brief and PressLane9

- X is `match::Player` (vtable 0x1426329A8; wrapper = slot +0x10 of 0x1426329B8). Allocated 0x1A5E0 bytes (`docs/re/pes-re-press-owner.md` §7). CONFIRMED.
- `[X+0x7D8]` = `match::AnimePlayer` (vtable 0x1425E34D8), `[X+0x7E0]` = `registry::match::AnalyzeInfoRef` (vtable 0x14259D590). CONFIRMED in the capture. So "P" (GF's trap P) **is** PES's AnimePlayer, and GF's ctx (`CtxVa`, +0x18 MA, +0xE0 E) is the AnalyzeInfoRef (the offsets match: INF).
- GF holds **two** AnimePlayers per man: the trap P at `PVa(slot)` (hand-built, `pestrapactor.cpp:253`) and a ctor-built one on the heap (`matchevents.cpp:118-128`, `PesAnimePlayerOf`, FUN_1406E03D0). Only the second's `+0xA08` chain is copied into the first (`pesworldrecord.cpp:545`). PES has one.
- The wrapper, the driver 0x140925470 and the tick 0x140928FC0 are all committed now (PressLane9 §3.1 is stale).
- Wrapper order (`pes_fn_140925750.cpp`, CONFIRMED): `[X+0x10]++`; `1408BF090(X)` (= `1406EE3D0(P)` if P != 0); `140925470(X, rdx)`; `1408BFCF0(X, ...)` (flag = counter % 25 == `[X+0x18]`); `call [[X]+0x40]`.

## 2. Live-in table

Offsets are read-before-write bytes. "rw" = also written by the job (state carried between frames). Reader VAs are function starts (`?` = leaf without pdata).

| Block (capture address) | Live-in bytes (rw) | Offsets | GF filler | PES filler | Status |
|---|---|---|---|---|---|
| X `match::Player` 0x36883dc0 | 4073 (1443) | listed below | **nobody** | alloc 0x1409211E0 (`whole` only) → ctor 0x14091E9F0 (committed, unproven), 0x1409227D0, 0x140921F70, 0x142101960(X+0x980) (`whole` only); M ctor 0x14091EDB0 (committed, proven 6/6) | missing |
| X +0x0..0x1c | 16 (4) | vtable, +0x10 counter, +0x18 slot | nobody | ctor | missing |
| X +0x610..0x630 | 28 (0) | readers 140A75C40, 140439E50, 1409F34A0, 1409F20C0 | nobody | writer not traced | missing |
| X +0x780..0x86e | 62 (4) | +0x7C8 flag, +0x7D0 `util::draw::Human`, +0x7D8 P, +0x7E0 ctx, +0x7E8/7F0/7F8 `AnimeCollision` ×3 | nobody | writer of +0x7D8/+0x7E0 OPEN (PressLane9 §3.2) | missing |
| X +0x940..0x95d | 17 (1) | M base pointers | nobody | ctor | missing |
| X +0x3d20..0x4758 | ~200 (0) | pointer objects, reader 14210E5F0 | nobody | 0x142101960 (INF) | missing |
| X +0x4be0..0x5482 | 2179 (4) | reader 1409322D0 (think chain 1409257B0 > 1409F4DB0 > 1409322D0), 1406E1D60 | nobody | not traced | missing |
| X +0xac08..0xad33 | 31 (4) | A2 area (X+0xACE8) | nobody | M ctor + the tick | missing |
| X +0xbe2d..0xc40c | 1310 (1310) | rotated in place by a leaf copy (history ring, INF) | nobody | the job itself; initial value from ctor | missing |
| X +0xc55d..0xc795 | 115 (84) | readers 140A01BE0, 14092AF10, 1409F20C0 | nobody | job state | missing |
| X +0xcbf8..0xcc79, +0x19e98 | 28 (0) | readers 1405140E0, 14092AF10 | nobody | ctor / action setup (INF) | missing |
| X +0x1a280, +0x1a45c..0x1a598 | 71 (24) | +0x1a498 `UPlayerInfo` ref, +0x1a4e8 `BallExternalForce` ref, +0x1a588 `VPadInput` ref | nobody | registry bind (INF); writers not traced | missing |
| P `match::AnimePlayer` 0x3dbe8a00 | 583 (86) | 56 ranges, `p.txt`: +0x0..0x24, 0x354.., 0x420.., 0x4a0..0x5a4, 0x730..0x770, 0xa00..0xa10, 0xaa8..0xae2, 0xc50..0x2458 (action table), 0x2458..0x2898, 0x3314..0x35ff, 0x3725..0x3778, 0x3aa0..0x3ae8, 0x3b90/0x3ba0 | `ConstructActorP` `pestrapactor.cpp:253`; `WriteActorP` `:203`; `ConstructActionTable` `:347`; real ctor on the second object `matchevents.cpp:128` | ctor 0x1406E03D0 (committed), then the per-tick writers inside 1406EE3D0 | partial. 14 ranges (98 bytes) match no GF constant or store table: 0x760, 0x278c, 0x27c0, 0x27e4, 0x2890, 0x2bac, 0x3314, 0x3344, 0x335c, 0x33a8, 0x342c, 0x34f0, 0x3725, 0x3ae0. A matched name means GF knows the offset, not that its value is PES's |
| ctx `AnalyzeInfoRef` 0x34e6d440 | 32 (0) | +0x18, +0x68, +0xb8, +0xe0 (8 each) | `CtxVa(side)`: +0x18, +0xE0 only (`pesworldrecord.hpp:488-489`) | registry ref ctor; not traced | +0x68, +0xB8 nobody |
| `UPlayerInfo` copy 0x2f5b2420 (via X+0x1a498) | 94 | +0x10..0x158; readers 140922FF0, 140A58550 | nobody at this pointer (GF has slot-record stamina, `teamAIcontroller.cpp:3507`) | registry copy; not traced | missing |
| `BallExternalForce` ref, `VPadInput` ref | 17, 12 | +0x10..0x201; +0x10, +0x88 | nobody | registry | missing |
| Match-world records via the table at 0x1F700000 (0x2f54ff14, 0x2f4c2354, 0x2f4c4608) | 214, 124, 68 | readers 140A62850, 1409F5530, 140927470, 140A55D40, 14092FF60 | GF's world window holds G/match info/ball (`pesworldrecord.hpp:971-999`); per-offset coverage **not checked** | PES's match managers | unchecked |
| Stride-0x28 vec3 table 0xabe8b04 (ptr at 0x1F700050) | 3038 (0) | 12 bytes every 0x28, to +0x2953; reader 140677700 (under 14092ED30) | nobody found | not traced | missing |
| Heap via `ctx` chain (0x7ff5dfd00018, 0x7ff5e0134844) | 148, 187 | to +0x271f7; readers 1409F1BB0, 1409243F0 | MA window `MaVa(side)` in part (INF) | not checked | unchecked |
| Fox animation: `BodyAnimControl`, `AnimControl`, `gr::Model`, `cobra::And` plugins (look-at ×3, adjust-IK, modify, sync, move, ragdoll, leg-IK...) | 1355 (122), 27 objects | per block in `livein.txt` | fox world: ctor chain under `ConstructAnime` (`pesfoxworld.hpp:121`); which plugins it builds is **not checked** | ctor 1406E03D0 subtree; per-tick 141AF**** | partial (INF) |
| Physics: `RigidBodyCore` ×16, `RigidBodyEntity` ×16, `PhPrimitiveCollisionCallback` ×16, `RagdollEntity` ×2, collision objects | 1522 (140), 55 objects | RigidBodyCore +0x158..0x160, 0x190..0x1d8, 0x284 | **nobody**: GF passes collision 0 (`matchevents.cpp:124-128`); no rigid bodies built | collision setup 0x1406EB670 + ragdoll ctor; not traced | missing |
| Constants and think units (`ThinkUnit*`, `AvoidArea`, `constant::*`) | 267 (46) | per block | nobody for the think units | boot/AI ctors; not traced | missing |
| Remaining vtable-less heap (fox pools 0x29xxxxxx, 0x1f2xxxxx) | rest of 9,084 | per block | unattributed | fox allocations under the ctor | not attributed |

## 3. GF stand-ins on the player path

"In job" = the function was entered in this replay (CONFIRMED). Branches this frame did not take are INF.

| GF stand-in | PES function in the job | Delete when |
|---|---|---|
| `RunPesActorCounters` `match.cpp:903`, `teamAIcontroller.cpp:3647`, `AdvanceActorTickCounters` `pestrapactor.cpp:299` | 1406F6790 (in job) | step 4 |
| `RunAdjusters` → 141EB5E70 (`pesworldrecord.cpp:1255`) | 1408BFCF0 (in job) | step 1 |
| `WriteActorP` action id / previous pair (`pestrapactor.cpp:214-221`) | 1406EEBB0 (in job) | step 4 |
| `WriteActorP` `MoveTopRate` (`:245`) | 1406F99F0 (in job) | step 4 |
| `WriteActorP` slot pointer (`:228`) | 140925470 (in job) | step 3 |
| `ConstructActorP`, `ConstructActionTable`, `pes*_stores.inc` (`:253-357`) | ctor 1406E03D0 (not in the job; already run by `ConstructAnime`) | step 2 |
| `RunPesTrapTicks` (140797CD0), `RunPesDribbleTicks` (1407B37D0) `match.cpp:898,902` | 1406E5FC0's action table (1406E5FC0 in job; these two ticks not taken: INF) | step 4 |
| Dribble decision stand-in `teamAIcontroller.cpp:3618-3642` | think 1409257B0, 14092ED30, frame builder 1409F20C0 → 1409F1F20 (all in job) | step 3 |
| `IssueMotion` / `PlayIssuedClip` mirroring (`matchevents.cpp:132`, trap/dribble issue) | motion flush under 1406E5FC0 (in job) | step 4 (the humanoid then reads PES's pose) |
| Direct calls `RunTrapAdmit` 1406B4C10, push gate 1406E68C0/1406B0ED0, `RunCarrierUpdate` 14210E5F0/14063C9F0 | same VAs in job (this man's frame) | step 3/4, per caller; team-level callers not checked |
| GF walk / movement commands for this man (`elizacontroller.cpp`, `pesmovestep.cpp`) | action driver 1405141F0, solver 1406B9270 (in job) | after step 5, measured; not before: the velocity integrator 1407D1E60 is **not** in this job |

**Stays (not in this job):** body scan 1406EDCE0, joint writer 141EB49B0 (`RunAnimeJoints`), 1406F6CE0 (`RunPlayerUpdate`), 141EB5810 (G), 1406D8BF0 (locomotion class), 1406EB250/1406EB670 (setup), kick start 140724CC0, match-up dispatcher, `WriteAnimeRootPoint` source.

## 4. Switch plan

No single small step can run the wrapper: it unconditionally updates the whole AnimePlayer (1406EE3D0, fox + physics) and `1408BFCF0` dereferences `[X+0x7D8]` even when null. So the wrapper's three callees are adopted one at a time, smallest first; the wrapper replaces them last.

Common check for every step ("no missed read"): before PES's constructors/GF fillers run, fill the new region (X, later P) with 0xA5 instead of zero; run the callee twice (0x00 fill and 0xA5 fill) on one man and require identical writes. A missed read makes them differ or faults. No new infrastructure.

0. **Layer.** `tools/dev/translate/gen_translated.py`: add 0x1406EE640, 0x1407246E0 and X's chain 0x1409211E0, 0x1409227D0, 0x140921F70, 0x142101960 (and 0x140926890, `whole` only, driver state-2 arm). Check: `gen_translated --check`, `native_replay check` on seq075 reports no out-of-set VA.
1. **X exists; `1408BFCF0` runs on it.** Files: `pesworldrecord.hpp/.cpp` (new per-slot region of 0x1A5E0 in the window, `XVa(slot)`; `kWorldBytes` changes). Bytes needed: X+0x7C8, +0x7D8 = PVa, +0x940 = 0; P+0xA07. Replace the direct 141EB5E70 call in `RunAdjusters` with `pes_fn_1408BFCF0(X)`. Check: unit test, joint block after `RunAdjusters` bit-equal to before for one man; with X+0x7C8 = 0 the adjusters must not run (test fails if X is not read).
2. **One AnimePlayer.** Files: `matchevents.cpp:118-128`, `pestrapactor.cpp:253-357`, `pestrapworld.hpp`. Run `ConstructAnime(PVa(slot), 0)` on the window's P (PesTrapImage.p is 0x3BC0, the heap one 0x3C00: grow it); delete `pesAnimePlayers`, `BindAnimeChain`, `ConstructActorP`, the action-table stores. Check: a test comparing P's vtables and action table with the old store rows before deleting them; existing trap/dribble tests.
3. **Driver.** `pes_fn_140925470(X)` for one man. Files: `pesworldrecord.cpp` (call X's ctor chain 14091E9F0.. instead of poking; X+0x7E0 = CtxVa; ctx +0x68/+0xB8; registry refs X+0x1a498/0x1a4e8/0x1a588; the 0x1F700000 table entries it reads, incl. the stride-0x28 table), `teamAIcontroller.cpp`. Blocks: every X row in §2, ctx, UPlayerInfo, match-world rows. Check: the 0x00/0xA5 test plus a local (uncommitted) comparison of the X ranges the driver writes against the capture. Sub-split if it faults: state query 0/1 first (no tick), then the tick.
   Deletes: slot-pointer store; dribble decision stand-in (only after the think's output drives the frame).
4. **AnimePlayer update.** `pes_fn_1408BF090(X)`. Blocks: all P rows, fox animation and physics rows. Needs a collision object and ragdoll bodies (0x1406EB670 setup chain) first; list them by running `readset.py` on a capture of 0x1406EB670 (none held: hook needed, or trace the ctor in the image). Deletes: `RunPesActorCounters`, `RunPesTrapTicks`, `RunPesDribbleTicks`, action-id stores.
5. **Wrapper.** `pes_fn_140925750(X, rdx)` per man from GF's tick at `match.cpp:896-904`; `[[X]+0x40]` must be in the dispatch table. Delete the three separate calls. Check: ankle tests, PesStallQuick, ALiveBall.

Open before step 3: who writes X+0x7E0 and the registry refs; X ctor proof (hooks `pw_14091E9F0` never delivered); what `rdx` (float pointer, dt INF) holds.

## 5. Not checked

- One capture, one man, not the presser, no trap/dribble/kick. Other states read more.
- Emulator run: writes made by Python import models are invisible to the memory hooks, so a few "live-in" bytes may be model-written first (INF).
- Block owners come from the loaded pointer at or below each address; vtable-less rows can be merged or split wrongly. `path=stack:...` in `livein.txt` means the pointer was first seen reloaded from the stack.
- Per-offset GF coverage of G/match info/ball/MA, and which fox plugins `ConstructAnime` builds.
- No GF build or test run.
- Tool note: unpack with `zstd --no-sparse`; a `--sparse` unpack (as `native_replay.unpack` writes) makes `readset.py` stop with "page not captured".
