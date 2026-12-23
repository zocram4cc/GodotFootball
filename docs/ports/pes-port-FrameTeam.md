# FrameTeam: PES team frame job 0x14041ECF0 (read-only; 2026-12-23)

Tree `gf-Throughput` 3d6e1c05d, not edited. CONFIRMED = instructions/capture/code read this session. INF = inference.

## 0. Verdict
- **The whole job ran to completion** (unicorn, PES bytes) from `0x14041ECF0` on capture `live2/pid2998104/seq024`: return reached, rsp balanced, both team ticks and the planner. 458 functions entered: **401 committed, 51 only in `whole` (+ the entry `0x14041ECF0` = 52), 6 in neither** (CONFIRMED).
- Live-in: about 17,960 bytes (~15,300 heap, ~2,700 image). GF cannot run the team tick on its window today. It can run the job's frame shell (step 1 below).

## 0.1 The capture
Hook `teamsel_1404FB2A0` (entry `0x1404FB2A0`, `seq024/index.json`): **below** `0x14041ECF0`; it covers only step 40c of one side. I used its full process memory and started emulation at `0x14041ECF0` with rcx = H = `*0x1436F3F98` (`0x29977b50`), a sentinel return, and the capture's other registers.
Caveats: (a) the state is mid-tick, not frame start: earlier steps of that side's tick had already run; (b) `S+0x4b0` was 1, so I forced 0 on its first read to include the S init; (c) pages that are zero were unpacked sparse and are treated as captured; (d) one frame, one branch set: other match states read more; (e) a byte is attributed to its FIRST reader only.
Scratch `gf-FrameTeam-scratch (work drive)`: `runh3.py`, `run3.json` (live-in with first step and RIP, written set, blocks), `roots.json`, `comp.txt` (ranges), `gaps.txt`. Unpacked memory deleted.

## 1. Step list of 0x14041ECF0 (disassembled to 0x14041EF25)
Marks: **T** = GF runs PES's translation; **S** = GF stand-in (hand port or GF code); **M** = missing. Layer: c = committed, w = whole only.

| # | VA / call site | What | Layer | GF |
|---|---|---|---|---|
| a | `41ED02` -> `0x140A49C50(S=H+0x488)` | builds the context S if `S+0x4b0==0`: 40 flag bytes `S+0x488..`, jump table `0x140A49D5C` of 0x15 binders (`14087B3D0, 14042A6D0, 14042A740, 140426950, 140A49040, 1404DC3F0, 140871CC0`, 22x `140A48EF0`) | w | S: per-side ctx with MA/E only (`pesworldrecord.hpp` ctor) |
| b | `41ED15` | `MI+0x1168 == 10` -> skip to f (CONFIRMED) | - | M |
| c | `41ED48-41EDA5` | per side: if `[H+0x970+28s]==0`, vt+0x10/vt+8 of `H+0x968` then `0x14041B9F0` (lazy handle); if `[H+0x988+28s]==0`, T_s = `[[H+0x978+28s]+0x10]+0xC148` | w | M |
| d | `41EDD7` | `0x1404F6C30(brain=[H+0x450+8s], S, T_s)` for s=0,1, brain non-null | c | M (see 1.1) |
| e | `41EDE6-41EE57` | if `[H+0x460]`: lazy `H+0x940` (`0x14041F010`), `+0x960 = [[H+0x950]+0x10]+0x1150`, `0x1404405D0(planner, S, {T0,T1}, [H+0x960])` | w / c | M (no GF reference to the VA outside the translation) |
| e2 | `41EE62-41EEEB` | release the 1+2 handles (`xchg [obj+0x18],1`; `0x141B55830` job manager, vt+0x88) | c | M |
| f | `41EF11` `0x1405069A0(H+0x18, S)`; `41EF25` jmp `0x140A484F0(S)` | frame tail; S teardown | w ; c | M |

### 1.1 Team tick 0x1404F6C30 (call order from the instructions; all callees committed except `1404FBB70` w and `14159F3E0` neither)
| Call site(s) | Callee | What (teamtick docs) | GF |
|---|---|---|---|
| F6CA5-F6D02 | 141E5D4C0, 1423E7FD0, 140A0C3E0, 14051C840 | step 1-4 (undecoded) | M |
| F6D0A, F6D20, F6D28 | 140501260, 1404F6720, 1404F7AD0 | per-tick flags; offside trap arm | S `teamAIcontroller.cpp:2883-2887`, `:3855`; 4F7AD0 M |
| F6D48 | 140A42580 | frame stamp T+0x21C | S `teamAIcontroller.cpp:3019` |
| F6D50, F6D58 | 1405008E0, 140502190 | stopped select, clear delays | S `pesteamtick.hpp:91,98`, run at `teamAIcontroller.cpp:2862-2863` |
| F6D60 | 1404FE9C0 | possession latch T+0x255 | S `team.cpp:524` |
| F6DA5 | 1404FEDC0 | support weights head | S `teamAIcontroller.cpp:2871` |
| F6DB8 | 14051E910 | strategy decider | S `teamAIcontroller.cpp:2902-2939` |
| F6DD3 | 1404F8350 | attack level drift, flags | S `teamAIcontroller.cpp:2876-2881` |
| F6DF8 | 1404F6680 | box attackers | S `teamAIcontroller.cpp:1831,3339` |
| F6E00 | 1404FA840 | counters | S `:2885` |
| F6E08, F6E10 | 1404FA720, 1404FBCA0 | step 14 | M |
| F6E62 | 140500200 | off-ball quota | S `pesoffball.hpp:282` (wiring not checked) |
| F6E6A-F6EA0 | 1404FF8B0, 1404F7BA0, 1404FD4B0, 14053B860, 1404F87D0 | undecoded | M |
| F6EA8 (F6EAD) | 140500B90 | in-play sheet plan | S `teamAIcontroller.cpp:3274` |
| F6EE8 | 14051D9E0 | role arrays / shape | S `teamAIcontroller.cpp:3217`, `team.cpp:618` |
| F6EFF-F6F37 | 14051B3E0, 140A42A70, 1404FBB70, 14051E350 | restart arm; designation publisher | S for 14051E350 (`team.cpp:621`), 140A42A70 (`:2943`); others M |
| F6F42, F6F4A | 140581980, 14057AC20 | counter / stoppage pair | M |
| F6F8C-F763E | 140A3E190, 140537AC0, 11x 140A40240, 140A84E30 | events, resets | M as PES (event query hand-ported, `pesevents.hpp`) |
| F7673, F7698 | 140579840, 140579BF0 | team concepts, executor | S `teamAIcontroller.cpp:2359` (RunConcepts) |
| F76AC | 1404F61E0 | mark table | S `teamAIcontroller.cpp:253` |
| F76B9, F76CC | 14057D240, 1404F9DC0 | role build | 4F9DC0: S `pesroles.hpp:77` (wiring not checked); 57D240 M |
| F7739-F77F2 | 140A40050, 140A3E190, 140A429A0 | supporter slot loop | S `teamAIcontroller.cpp:3125` |
| F7817 | 140501160 | 2-CF designator | S `pesdesignation.hpp:114` (wiring not checked) |
| F781F, F783E | 14057BBB0, 14053B110 | undecoded | M |
| F7846 | **1404FB2A0** | pass-target selector | **T** `pesworldrecord.cpp:1340` (from `team.cpp:647`) |
| F7851-F7871 | 14057B6B0, 14057C190, 1404F8C70, 140500A00, 1404FAD30 | undecoded | M |
| F78B5 | 140525530 | run manager (odd/even side) | S `teamAIcontroller.cpp:3842` |
| F78CF | 140538050 | mode 1-6 dispatcher | M |
| F78F9 | 11x 140A40820 | run release | S `pesrunslots.hpp:66` (translation also called, but only from RunMatchUp, `pesworldrecord.cpp:1663`) |
| F7955 | **140535C60** | MA build + press dispatcher | **T** `pesworldrecord.cpp:1706` (from `PesPressTick`, not in PES order) |
| F795C-F79A0 | 140CA1A50, 1404F88D0, 1404FC720, 140509170, 1404FC4D0, 14057BA50, 14057D240 | set-piece events, T+0xB6DE | M |
| F79A8 | 140580630 | release/claim | S `teamAIcontroller.cpp:2947` (PesStep48, verdict stubbed; INF that it is this callee's subtree) |
| F79D3-F7A09 | 140539ED0, 2x 140421F40, 4x 141863350 | stubs | M (no effect INF) |
| F7A23-F7A57 | 140520930, 14053C6E0, 140A408C0 | takers/subs | M |
| F7A66-F7A8F | 140A48A30, 14051B3E0, 140A42A70 | tail snapshot | S `team.cpp:676` |
| F7AA9 | 14159F3E0 | security-cookie check (INF) | - |

Also in `Team::Process` with no PES counterpart in this job: `CalculateManMarking`, `CalculateDynamicRoles`, `teamController->Process` (`teamAIcontroller.cpp:310,1024`): delete at cutover.

## 2. Live-in set
Roots are from the capture (`roots.json`). Ranges are hex offsets; several instances are merged (full list `comp.txt`). "GF filler" comes from a scan of store statements using `k*Offset` constants, so computed-offset writes can be missed (INF for "nobody"). "Self" = bytes the job also writes (state carried by the job itself: needs a ctor once, not a per-frame filler).

| Object (PES base) | Live-in ranges | GF filler | Nobody: PES writer / ctor (layer) |
|---|---|---|---|
| H (`*0x1436F3F98`), 245 B, self 153 | a4; 450-468; 6a8-9b8 (+698.. from S init) | **nobody**, no H object | ctors `0x14041E4D0`, `0x14041E960` (w) |
| S = H+0x488 (X), 104 B, all self | 18-200 (built by a, torn down by f); flags `S+0x488..0x4AF` all 1 in PES; `S+0x4b0` | ctx per side: MA, E only (`pesworldrecord.hpp` ctor) | binders in step a (w, `140426950` c) |
| brain x2 (`[H+0x450+8s]`, 0x6E00), 1664 B, self 176 | 0-238; 478-48e; 6d8-6f4; 9fc-a00; bc8-d1c; ffc-1048; 272c-3ad0 (run manager); 425c; 5db0; 6034-617a; 62b8-6bb4; 6c48-6d80 | +8, +6D48 (`pesworldrecord.hpp:931-932`), +6D50 (`pesworldrecord.cpp:1332`), +4254.. (hpp ctor) | rest: ctors `0x1404F0530`, `0x1404F0B40` (w) |
| T tick copy x2 (owner+0xC148, PES stride 0xC144), 3944 B, self 1306 | 0-141; 218-6ec; 4758-4c2c; 875c-8eb4; 9130-92b0; 9d00-9e80; a240-a55c; b6df-b8d8; c12b | +0,4,78 (`pesworldrecord.cpp:175-178`), 7c (`:184,1665`), f1,21c (`:1536-7`), 255 (`team.cpp:436`), 4b4c (`:1547`), 4c00 (`teamAIcontroller.cpp:2618`), 87d0 (`:1546`), 8e08 sheet (`:1543`), a294/a29c (`:1539-40`), a2a0 (`:1554`), b8a4 (`:1538`) | ctor `0x140A415A0` (w). GF's record is 0xB900: **c12b is outside it** |
| T table copy (`G+0x1928`), 2914 B | 78-141; 218-6f0; 46ec-48f4; 4a20-4c2c; 8758-9678; a26c-a570; b6e0-b994; c12a | same single GF record (`SideVa`) | PES keeps two; copy point OPEN (TeamTick §2) |
| team info (`G+0x1978`), 472 B | 0-1318 (slot stride); 1720-18e0; 5e18 | `BuildTeamInfo` = `pes_fn_140A3B3A0` (`pesworldrecord.cpp:1596`) **T** | field fill after ctor not checked |
| MA (single; `S+0x18`), 804 B | 38-6c; 228d4-228e8; 22a0c-22c59; 22f6c-2393c (200-byte stride lists); 24720-2490c; 24c69; 24d54; 251f8; 25cf8-25d18; 2601c | 22e4c.. (`pesscorerows.cpp:125`), 23f7c (`:126`), ball (`team.cpp:449`, `teamAIcontroller.cpp:247`), 2601c (`team.cpp:440`) | rest nobody. Candidates by disp32 search (INF): 228d4 `0x14045B420`(w)/`0x14045DF70`(c); 251f8 `0x1404507D0`(w); 2601c `0x140457070` (**neither**). Others: writer not located. **GF has one MA per side; PES has one** |
| E (`S+0xE0`), 294 B | 1f48-1f6c; 3208; 8048-8068; 9628; 14870; 233f8-23718; 26ff8-271f8; 17de7c; 180698-180708 (ring); 1829c8-183439 | ring (`pesevents.cpp:185`), stats (`pesworldrecord.cpp:1582`, T) | other ranges: writers not located |
| MI (`G+0x270`), 118 B | 1168-11d8; 14c8; 1554-1568; 173c-1776 | 1168 period, 116c (`pesworldrecord.cpp:184`), 1198 (`referee.cpp:1153`), 1554-1564 (`pesworldrecord.cpp:1466`, `referee.cpp:817-819`), 1748+ (`team.cpp:427`) | 11d4, 14c8, 173c-1747: writers not located |
| man x22 (`G+0x1DD8`), 1070 B | 4-30; 6c-78; 554-580; 5b0; 5d0-5f8 | 554-57c (`teamAIcontroller.cpp:3391-3399`), 5d0 (`team.cpp:427`) | 4-78, 5b0, 5d4-5f8 nobody; writer not located |
| slot x22 (`G+0x25F8`), 856 B | 14-24; 48; 85-12c; 12a4-12bc; 139b-13fe; 1430-1434; 1490-1498 | 61 (`pesstamina.cpp:656`), 70/10f0 (`pesworldrecord.cpp:190`), 134,12a0,1474-14a0 (`:1499-1505`), 1438 (`team.cpp:432`) | 14-4c, 85-12c, 12a4-13fe nobody; writer not located |
| anime x22 (`G+0x19C8`), 153 B | 1-41; 124-128 | 8 (`pesworldrecord.cpp:1486`), 1a/1c (`:1671`, a press stand-in) | rest nobody |
| B (`G+0x40`), 94 B | 4-94; 150; 27a0; 291c-296c; 606c; 6148; 6a46 | sample 0 (`pesworldrecord.cpp:1043`, `team.cpp:443`), velocity (`team.cpp:448`), 2928 (hpp ctor), 279c (`teamAIcontroller.cpp:3695`) | B+4..94, 150, 27a0, 606c+ nobody (B+606c.. are sub-objects) |
| roster (`G+0x180`, 24x0x74), 154 B | 0-a90 | `InitRosterEntry` (hpp ctor): +0x20 = 0xFF | real binder OPEN |
| pitch (`G+0x2AA8`) 36 B; skip (`G+0x3B0`) 5 B | 0-48; 8c-9d | pointers bound, records cleared (hpp ctor); no field writer found | skip writer OPEN |
| planner (`[H+0x460]`), 12 B | 0-1c | **nobody** | ctors `0x140436220`, `0x1404360B0` (w) |
| `[H+0x960]` (match block ~`0x1FCA3A..`), ~208 B | +a72.. | **nobody** | owner `[H+0x950]`+0x10+0x1150; writer not located |
| G header | 40; 180; 1a8; 270; 2c0; 310; 3b0; 400; 1928..2ad8 | 40,180,270,360,3b0, tables, 2aa8, 2ad0 (hpp `PesWorldTables`) | **1a8, 2c0, 310, 400 nobody** (pointers into the `0x10E1xxxx` / match block) |
| objects via `[brain+0x6d68/6d78]` (`0x10E16A20-0x10E187C1`), ~700 B | read by 4FC720, 501260, 57C190 | **nobody** | not identified |
| file registry `*0x1437F4808` -> +48,+78,+5b8,+5d0,+5e0,+618,+620, ~350 B | loaded tables (via `0x141E5CA30`), read by 4F9DC0, 535C60, 579840, 525530 | partial: `ext.globals` used by the PassGet run only | GF must supply entries from the install |
| image globals that differ from the file (45 B) | `1436F3DC8` (G), `1437F4808`, `1437F0AC8` (job system), `1437F0A58`, `1436EFF88`, `143704E38`, `14350B340` (cookie), IAT `14252F340..1425301F2` | G bound (`kWorldGlobalVa`) | the others: segments/import models |

## 3. Deletion table (GF stand-in -> PES function that replaces it; all arrive together with `pes_fn_1404F6C30`)
| Delete | PES |
|---|---|
| `Team::UpdatePesPossession` (`team.cpp:524`) | 1404FE9C0 |
| `UpdateStrategy`, `StepStrategyDecider` (`teamAIcontroller.cpp:2845-2941`), `pesteamtick.*`, `pesstrategy.*` | 1405008E0, 140502190, 1404FEDC0, 14051E910, 1404F8350, 1404FA840, 140501260 |
| `UpdatePesSheetPlan` (`:3274`) | 140500B90 |
| `WriteRoleArrays`, `SetUpRoleArrays` (`:3195-3259`) | 14051D9E0 (1404F5F10) |
| `UpdatePesDesignation` (`:3330`), `pesdesignation.*` | 14051E350, 140501160 |
| `TickMarkTable` (`:253`) | 1404F61E0 |
| `RunConcepts`/`ExecuteConcept` (`:2359-2726`), `pesteamconcepts.*` | 140579840, 140579BF0 |
| `ProcessOffBall`, `ProcessDesignatedSupporter`, `BuildRunWorld`, `ProcessRunManager` (`:3105-3195, 3734-`), `pesoffball.*`, `pesrunslots.*` | 140525530, 140500200, 140538050, 140A429A0, 140A40820 |
| `PesStep48`, `PesStep55` | 140580630 (INF), 140A42A70 |
| `RunPesPassTarget`'s staging and `PesWorld::RunPassTarget` | 1404FB2A0 called from inside the tick |
| `PesPressTick` staging, `StagePress`, `RunPressDispatch`, `RunMatchUp`'s anime-pair stand-in | 140535C60 called from inside the tick |
| `pesroles.*`, `PesBoxMen` | 1404F9DC0, 1404F6680 |
| `CalculateManMarking`, `CalculateDynamicRoles`, `TeamAIController::Process` | no PES counterpart here; players read T+0xa2a0 etc. |

Deletion of a file is only valid once every other caller of it is gone (not checked).

## 4. Switch plan
Test capture for every step: seq024. Check harness to build once: the `pes_teampass_oracle_test` pattern (copy the live-in manifest from the capture into a `PesWorld` at PES offsets, run, compare every written byte with the unicorn write set; `PesMem::miss` aborts). It catches wrong layout or translation. It does NOT catch a field GF forgets to fill, so each step also needs a poison test: fill the window with 0xA5, run GF's staging, and fail if any manifest byte of that step is still poison.

1. **Run `0x14041ECF0` itself, frame shell only.** Translate `14041ECF0, 140A49C50, 1405069A0` + their closure (whole-only) into the committed layer (`closure.py` set, `gen_translated.py`). Add `PesHImage` (size >= 0x9C8) to the window; brains and planner pointers NULL; S flags 0 (no binders); `+0x970+28s`=1, `+0x940+8`=1 (no lazy calls); `+0x978+28s` -> owner record with `[+0x10]+0xC148` = `SideVa(s)` and `+0x18`=1 (no job release). Call once per tick from `match.cpp` (next to line 898). Live-in: `MI+0x1168`, `G+0x270`, the H fields above, `S+0x4b0`. Check: a test that runs it and asserts `[H+0x988+28s]` written then cleared and no `miss`/dispatch abort; with `MI+0x1168`=10 nothing is written. Each pinned flag gets a `ponytail:`. What `1405069A0` reads beyond `S+0x4b0` in this setup: verify with `miss`.
2. **One S, one MA, one E.** Replace per-side `Ctx/MaVa(side)` with `S = H+0x488`, `brain+0x6D48 = S`. Files `pesworldrecord.{hpp,cpp}` and every `CtxVa/MaVa` user. Check: existing press/pass-target oracles stay bit-exact, plus side 0 and side 1 write the same MA.
3. **Full team record** 0xC144 (two copies: table and tick), filled by ctor `140A415A0` (translate) instead of zero. Check: ctor snapdiff; GF window test `T+0x255/+0xB8A4/+0xA298` initial values; existing oracles.
4. **Ctors for H, brains, planner** (`14041E4D0/E960`, `1404F0530/0B40`, `140436220/60B0`) replace step 1's hand pins where possible. Check: constructed bytes equal the capture's over the never-written ctor fields.
5. **Translate the rest of the gap**: the remaining whole-only functions in `gaps.txt` (51) and decide the 6 neither (`1403FBC10, 1403FBCB0, 14159F3E0, 14159FB70, 141B34CB0, 141B34D80`; allocator/cookie/CRT leaves, INF) + job-manager and import models. Check: the oracle harness replays H on the capture with the committed layer: zero `pes_dispatch_missing`, write set bit-exact. This can be done in parallel with 2-4 and needs no GF state.
6. **Input families, one per change**, each with its manifest slice and poison test: MI; man; slot+anime; B+pitch+roster; E; MA (locate writers first: MA 22a0c-2393c, 24720); G+1a8/2c0/310/400 and `brain+0x6d68/6d78` objects (identify first); file registry entries. Writers that are still undecoded are the real blockers.
7. **Shadow run**: after each family, run H with brains bound on a COPY of the window each tick, discard writes; count misses/aborts over a 2-minute seed. Exit: zero.
8. **Planner on** (`H+0x460`), still brains NULL only if the planner tolerates untouched T (INF; else together with 9).
9. **Cutover**: brain pointers bound, delete section 3 and the GF order in `Team::Process`, one change. The team tick is one function: there is no smaller live step. Check: oracle bit-exact, poison test over the full manifest, then match smoke.

## 5. Not checked
- Only one capture and frame; kick-off, stoppage and set-piece arms will read more. Run `runh3.py` on more captures before step 7.
- GF filler rows come from a constant-offset scan, not a run of GF.
- "Undecoded" rows were not decompiled; steps marked "wiring not checked" may be dead in GF.
- The 6 "neither" functions were not disassembled; no build or test was run.
