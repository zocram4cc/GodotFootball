# PES port: ContactPush. FUN_1408C48C0 (push) and FUN_1408C31C0 (gather) are in the committed layer, proven on live calls. The GF call is NOT wired.

Branch `ContactPush` (worktree `<workdrive>/gf-ContactPush`), base `3d6e1c05d`, pushed at `babe9a399`. Match behaviour unchanged, so match numbers are **not measured**.

Merge scenario: the commit as pushed is **M5** (translation records from tool output, no behaviour change). The port it prepares (PES's push in place of GF's AABB separation) aims at **M2**: it removes a GF stand-in and will move men that other stand-ins drive. M1 if the ratchet holds (INF, not measurable yet).

## 1. Proof counts (CONFIRMED)

`native_replay.py check`, PES's own bytes against `wholelib` from the same live state (captures in `live2/pid1748249`):

| capture | entry | functions checked / identical | blocks run | differ | not in layer |
|---|---|---|---|---|---|
| seq1581 | gather (referee) | 7 / 7 | 27 of 168 | 0 | 0 |
| seq1643 `--per 4` | push (slot 21) | 21 / 21 | 132 of 473 | 0 | 0 |
| seq1590 `--per 25` | frame job, listener 0x14041B840 (one man) | 166 / 164 + the 2 lock wrappers | 1496 of 3340 | 0 | 4 (0x141B4C770, 0x141B4CEA0, 0x141B4F930, 0x141B500F0: job plumbing) |

In seq1590: 0x1408C48C0 (35/69 blocks), 0x1408C31C0 (15/150), 0x1408C2760 (21/97), 0x1408C26D0 (9/11), 0x1408C3D10 (12/33) all identical.

Committed-layer records (`prove_bounded.py`, capture-bounded, `results_trapaction.json`):

| root | real calls | bit-exact | own blocks | closure file |
|---|---|---|---|---|
| 0x1408C31C0 | 6 | 6 | 15 of 150 | `closure_contact.json` |
| 0x1408C48C0 | 12 | 12 | 35 of 69 | `closure_contactpush.json` |

**Limit.** No capture has a contact (kick-off frames 168-314, all contact lists empty). So in the committed layer the branches not taken abort: 48C0 calls to the share 0x140A6D670 and to 0x140A4C350, and 31C0's call to 0x140A6D670, are OUT-OF-SET traps. **The layer cannot drive a contact yet.** 0x140A6D670 is not in the layer (0 captures: PES never reached it).

## 2. Open questions, answered

1. **Live caller** (stack return addresses, CONFIRMED). Players (slots 13-21 captured): `0x1409F1640`, call at 0x1409F1696 (ret 0x1409F169B). Officials (22, 23): `0x140A367C0`, call at 0x140A367E4 (ret 0x140A367E9). Above both: 0x141B4F930 -> 0x14041B840 -> 0x140A8F080 (vtable+0x48 of each man, ret 0x140A8F0B3). The gather is called from the push at 0x1408C49C7. `0x1408BD970` and `0x1408BDD80` were on no captured stack.
2. **Order in the man tick** (asm of 0x1409F1640, CONFIRMED): 0x1409F1E70; 0x141EB5170(ap, P+0x624) reads the anime root into the position (0x1409F168E); the push (0x1409F1696); then the position history shifts (P+0x630, +0x63C, +0x648, +0x654, +0x660, +0x66C) and a per-tick difference against P+0x630 is taken. So the push is part of this tick's position and of the velocity derived from it (velocity meaning INF).
3. **Gate byte** (CONFIRMED): `*(0x1437F19C0) + 0xB9A0` (0x141B985E0 is `return *0x1437F19C0`). Value 1 in all 18 captures. The object (0xB9B8 bytes) is created in 0x141B980E0 (global written at 0x141B98130); its constructor 0x141B96960 stores word 1 at +0xB9A0 (0x141B96B19); 0x141B972D0 is the setter (copies +0xB9A1, the requested value, to +0xB9A0: 0x141B972E0, 0x141B9746E). INF: it is the collision world.
4. **Contact object lists** (CONFIRMED by memory read). `c = P+0x7E8 / P+0x7F8`, `m = *(c+8)`, entries `*(m+0x18)` stride 0x48 with key at +0x10, count `*(u32)(m+0x20)`, list table `*(m+0x10)`, list head `*(table[i]+0x10)`, node `{record, ?, next@+0x10}`. P+0x7E8 has 11 keys (1,2,3,4,5,6,7,8,10,12,16; static array 0x1437F19E0), P+0x7F8 has 1 key (7; 0x1437F1D00). The gather also walks `*(*(ap+0x3AA0)+0x20)`. All empty in all 18 captures.
5. **Depth and allowance** (decompile of 0x1408C31C0, CONFIRMED as code; no live value seen). Record: +0x00 key (other slot = key>>16), +0x04 flag bytes, +0x08 depth f32, +0x18..0x20 normal. A record counts when `byte+5 == 7` and `allowance < depth`. `allowance = (0.405 - A(Q)+0x5C) + (0.405 - A(P)+0x5C)` for opponents and 0 for team-mates, `A(x) = 0x140A48910(G, x)`, 0.405 = f32 at 0x1425E4A34. Output `+= mean over counted records of normal * (depth - allowance) * share`.
   **Correction to SepLane1 1.3:** the allowance is not `0x140A6DD30`; 0x1408C31C0 has no call to it (all its CALL targets listed by capstone over its .pdata ranges).
6. **Live-in set** (`readset.py`, empty-list calls, CONFIRMED for this path only).
   - Gather (seq1589): P+0x18, P+0x7E0, P+0x7F8, that container (+8, then +0x10/+0x18/+0x20), `*(ctx+0xB8)` and `[slot]` (1.0 for players; ctx+0xB8 == 0 for officials), G's 0x140A48910 entry for the slot.
   - Push (seq1643, slot 21): gate+0xB9A0; G+0x1A8, +0x270, the slot's 0x140A48910 entry, +0x2AA8; MI+0x134C; ctx+0xB8 and `[slot]`; P+0x18, +0x624, +0x62C, +0x7D0, +0x7D8, +0x7E0, +0x7E8, +0x7F0, +0x7F8; the three containers and their (empty) lists; ap+0x5B0..0x5B8, +0xA04, +0xA08, +0x248C..0x2494; four words not attributed to an object (0xABEEBC8, 0x1FFEA9C8, 0x213DC968, 0x38186ED8).
   - Push writes on that call: P+0x624, P+0x62C, P+0x729, P+0x948, ap+0x248C..0x2494. **With no contact the push still runs its store and zeroes the root offset** (x²+z² < 1e-6 branch, inferred from the decompile for the zeroing).

## 3. Field table

P = PES's `match::Player` (vtables 0x1426329A8 players, 0x1426420F0 / 0x142642348 officials). **GF has no such object.** The trap world's "P" (`pestrapactor.cpp`) is a different record (its +0x3AC0 mirrors P+0x7E0).

| block / field | read by | GF fills it | PES writer |
|---|---|---|---|
| P+0x18 slot | all | nobody (no P) | constructor (not decoded) |
| P+0x624..0x62C position | 48C0, 2760 | nobody. GF has the same quantity in man+0x55C..0x564, `teamAIcontroller.cpp:3392-3395` | 0x141EB5170 from 0x1409F1640; the push |
| P+0x6D8, +0x72C partner records, +0x77D, +0x948, +0x729 | 48C0 | nobody | 48C0 itself (copies by 0x1404313C0) |
| P+0x7CC | 48C0 | nobody | not decoded |
| P+0x7D0 (read on the live push) | 2760 | nobody | not decoded |
| ap+0x5B0..0x5B8, +0xA04, +0xA08 (read on the live push) | 2760 and its joint reader 0x141EB51A0 | nobody for a P's `ap` | anime construction and tick |
| P+0x7D8 anime player `ap` | 48C0, 2760, 31C0 | nobody (the fox-world anime object is not bound to any P) | constructor (not decoded) |
| P+0x7E0 side context | 48C0, 31C0, 3D10 | value exists: `PesWorld::CtxVa(side)`; no P to hold it | constructor (not decoded) |
| P+0x7E8 contact container | 26D0 | nobody | registry by collision world; records by contact callback 0x141B970E0 (`docs/re/pes-re-collision.md` 2.4; that it fills these two containers is INF) |
| P+0x7F0 container | 3D10 | nobody | as above (INF) |
| P+0x7F8 container | 31C0, 2760 | nobody | as above (INF) |
| P+0x20, +0x30, +0x38, +0x98, +0x1A8, +0x7D0, +0xB8, +0xC8 (displacements in 2760/3D10/31C0; base object not separated, INF) | 2760, 3D10, 31C0 | nobody | not decoded |
| ap+0x248C..0x2494 root offset | 48C0 (read-add-write) | nobody | 48C0 and the anime composer |
| ap+0x3AA0 kind-7 contact list | 31C0 | nobody | not decoded |
| gate `*(0x1437F19C0)+0xB9A0` | 48C0 | nobody | 0x141B96960, 0x141B972D0 |
| ctx+0xB8 f32[22] | 31C0 | nobody | not decoded |
| G+0x40 ball, G+0x180, G+0x270 MI, G+0x2AA8 pitch | 48C0, 2760, 31C0 | `pesworldrecord.hpp` `PesWorldTables` (ball, roster, match, pitch) | GF window |
| MI+0x116C play state | 2760, 31C0 | borrowed per call only, `pesworldrecord.cpp:1560` | not decoded |
| MI+0x1198 frame | 31C0 | `referee.cpp:1153` | 0x140A128E4 |
| MI+0x119C | 31C0 | nobody (`pesteamtick.cpp:124`) | not decoded |
| MI+0x134C | 2760 | nobody found | not decoded |
| anime record +1 action, +8 flags | 48C0, 6D670 | +1 keeper stand-in `teamAIcontroller.cpp:3780`; +8 `pesworldrecord.cpp:1486-1488` | not decoded (+1) |
| anime record +0x1C, +0x3C, +0x3F class | 6D670 | +0x1C stand-in only around the press calls (`pesworldrecord.cpp` RunMatchUp); +0x3C, +0x3F nobody found | not decoded |
| anime record +0x5C capsule radius | 31C0 | nobody | not decoded |
| man +0x554 facing, +0x55C pos, +0x574 velocity | 6D670 | `teamAIcontroller.cpp:3392-3399` | 0x1409F1640 family |
| man +0x64C contact velocity | 31C0, 6D670 | nobody | not decoded |
| man +0x661 touching | 31C0, 6D670 | AABB stand-in, `match.cpp:1899` | not decoded |
| slot ability byte +0x28 (physical contact) | 6D670 | `pesworldrecord.cpp:190` (`LoadRosterRow`) | 0x14092AF10 / 0x140A58F00 |
| team key player (`0x140A48A30(G, side)+0x78`) | 6D670 | nobody found | not decoded |

## 4. What was written, and why there is no GF call

Committed: specs, set files, closure files, two records, universe rows, regenerated layer. `match.cpp` is untouched: the AABB separation (`Match::CheckHumanoidCollisions`, `match.cpp:1378`, pair pushes at 1433 and 1586-1587) stays.

The call is left out because these inputs have no source, and the brief forbids stand-ins:
1. **PES's player object P** per man (every row marked "no P" above), held in PES layout for 0x1409F1640's order: root into P+0x624, push, history, velocity.
2. **The collision world**: the singleton at 0x1437F19C0, its registries, `collision::Object` capsules and roots per man, the contact callback 0x141B970E0, containers P+0x7E8/+0x7F0/+0x7F8, the anime list ap+0x3AA0. Without it every list is empty and the push would do nothing.
3. anime +0x5C (radius), ctx+0xB8, man +0x64C: no GF writer.
4. The layer itself: share 0x140A6D670 and 0x140A4C350 need a capture with a contact.

GF's `WalkLane` trap-root fix therefore still waits.

## 5. Rig requests (Main)

The 12 push and 6 gather captures are all contact-free; `contact_share` got 0. Ask for new hooks (new names or raised caps), EVERY 5, in play, only when a list is non-empty:
- push `0x1408C48C0` and gather `0x1408C31C0`: `q(q(q(q(q(rcx+0x7f8)+8)+0x10))+0x10)!=0` (rcx = P; key-7 list head). Cap 12 each.
- share `0x140A6D670`: keep SepLane1's hook; it fires once a contact exists. Cap 12.
Predicate not tested against the rig's expression evaluator. Hook lines from `hooks_for_image`.

## 6. Checks

- `-fsyntax-only` (flags from the Throughput `compile_commands.json`) on the 4 new .cpp and `pes_dispatch_gen.cpp`: all exit 0.
- `gen_translated.py --check` on the commit: 11,275 functions (4,167 recorded bit-exact, 7,108 closure) regenerate byte-identical, exit 0.
- `tools/check_pii.sh`: exit 0.
- No build, ctest, gfsim_run or ALiveBall (Main builds and measures).
- Not checked: the new records were not re-run by `driver.py --check`; no mutation or unit test was added (no GF code changed).

## 7. Next steps, in order

1. Main: arm section 5.
2. With contact captures: re-run `prove_bounded.py` for 0x1408C31C0 and 0x1408C48C0 (adds the share and 0x140A4C350 to the closures), then prove 0x140A6D670 on its own calls.
3. Name an owner for the collision world (kinds 5 and 7 first: capsules r 0.405 and root objects, mask table 0x142AD1EC0). It is the blocker.
4. Bind P in PES layout under the frame-loop work (0x140A8F080 -> 0x1409F1640), then replace `CheckHumanoidCollisions`' separation with PES's call, deleting the AABB code in the same commit.

## Repo state

`ContactPush` = `babe9a399e7c4c6bed1107e72601164f6bbec83f` on origin (`git ls-remote`), one commit on `3d6e1c05d`, 14 files. New in the layer: 0x1408C48C0, 0x1408C31C0, 0x1408C2760, 0x1406E3D80. Not merged.

Scratch `<workdrive>/gf-ContactPush-scratch`: `probe.py` (dumps the inputs per capture), `probe_gather.txt`, `probe_push.txt`, `readset*.{txt,json}`, replay results under `rep/`. Captures were only read, through symlinks.
