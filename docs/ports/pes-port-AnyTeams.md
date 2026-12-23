# AnyTeams: PES's match with two other teams (23-12-26)

Tags: C = read in the capture, in the instructions (decompile named by address) or seen in a run; INF = inferred; OPEN. Capture:
`live2/pid1916686/seq28042`, team 721 at home against 749.

**State: unfinished.** Two other teams play in the running match (section 3; that code is in this branch's history, not in the program). The way
that is to stay, PES's own load with `--home TEAM --away TEAM`, stops while PES takes the old match down (section 4). No picture and no test yet.

## 1. The records of a team and of its men

Chain (C): database > match data > owner's setup > registry > the men's objects. Each step is a function of PES's that copies or derives.

| short name | address |
|---|---|
| DB | `D = *0x143705E10` (getter `0x1414B6A60`); DB = `*(D+0x48)`: every team, player and formation of the install, edit data applied |
| T | `*(D+0x50) + 0x35960`, 0x99A8 bytes, constructor `0x1414C1450`: the two teams of the match |
| ML | `*0x1437F89E0`, `game_mode::MatchListener`, the owner |
| setup | `ML+0x140`; team s at `ML+0x1A8 + 0x3A10 s` |
| match | `*0x1436F3F78` |

| record | where | written at load by | from | read during play |
|---|---|---|---|---|
| team record: key, name, squad ids (`+0x14C`, 8 bytes each), shirt numbers (`+0x29A`, 2 bytes each), squad size (`+0x426`, 7 bits), kit colours (`+0x5D8`) | `T+0x138 + 0x690 s` | `0x1414C09D0`, called by `0x141522C30(team << 14, side, 0)` | DB team, found by `0x1414BCA80` | HUD kit colours (`0x1414C3A80`); others OPEN |
| match key of a team: the id with its low 14 bits set to 0x3FFD or 0x3FFE | team record `+0` | `0x141523180`, end of `0x141522C30` | the argument | T's own searches |
| formation, positions, tactics (three plans, 0xA0 bytes each from `+0x40`), line-up (`+0x220`, 40 bytes: squad index by place) | `T+0xE58 + 0x258 s` | `0x1414C0980`, called by `0x141522C30` | DB formation, found by `0x1414BC780` | through the game plan; places of captain and takers in it: OPEN |
| player record: key (`+0x2C`), names, abilities packed in bits, condition for the day (`+0x144` bits 24 to 26, 2 = normal) | `T+0x1308 + 0x188 (40 s + i)` | `0x1414C09A0`, called by `0x141522C30`; empty ones reset by `0x140AA1700` | DB player, found by `0x1414BC9A0` | OPEN |
| kit and keeper's kit chosen | `T+0x120 + 4 s`, `T+0x128 + 4 s` | setters `0x1414C2010`, `0x1414C2020` | the menu's choice, not `0x141522C30` | HUD colours |
| game plan: line-up now, tactics | `*` of the getter `0x1408E1AF0`, side s at `+0x14 + 0x248 s` | `0x1408E3ED0`, only while its word `+8` is 2 or 9 | T | copied to the registry by `0x141FBAC10` |
| owner's copy: team key, player keys, shirt numbers (`ML+0x34`), colours, names | `ML+0x1A4E8 + 0x170 s`, `ML+0x1A850 + 0x40 s` | `0x141FB5120` | T | shirt numbers go into the setup |
| setup of a man, 0xF0 bytes: key, abilities as bytes (`+0x08`), condition (`+0x58`, `0x141FC1380`), number (`+0x86`), name (`+0x9C`) | `ML+0x1A8 + 0x3A10 s + 0xF0 i` | `0x141FE3830` (owner state 8, step 2) | T; ratings by place from the game plan | copied on, then not read by the frame (INF) |
| setup of a team: key, two kits (`+0x1470`, `+0x1474`, `+0x1478` of its block) | setup team `+0x2580` | `0x141FE3830` | T | copied on |
| `TeamInfo` of the registry: 40 squad places, 40 men of 0x128 bytes | match `+0x6B0 + 0x28 s` leads to it, two buffers 0x2F00 apart | `0x140A3B3A0` from `0x14041C280` from `0x14041C3D0(match, setup)` | setup | the man's row, `0x140A3AF60(info, i)` |
| team's match data | match `+0x660 + 0x28 s`, block at `+0x8E08` | `0x1404175A0` from `0x14041CE80` | setup | every frame |
| `match::Player`: id (`+0x20`), number (`+0x7C`), name, height | `*(0x1436F3FC0 + 8k)` | `0x14041A390` > `0x140922D40` > `0x1408BE840` (match steps 6 to 27; step 31, or 32 to 52, does it again) | his `TeamInfo` row | every frame; his own copy, so the men must be set up again after a swap |
| condition for the day | install's player record, then T | `0x141526F70(key, 5, 0, 0)`, at random, from the menu `0x140AA8850`; the setting is `T+0x130 + 4 s` (5 = at random in the capture) | clock and chance | through setup and `TeamInfo` |
| kits drawn | `draw::util::Uniform::Impl` `+0x10` | `0x141FB4610(owner, kit, keeper, kit, keeper)`; returns at once while the old `Uniform` lives | setup | the frame we send |
| appearance, print name | DB, by player id | already there for every player (C for the table, `pes-port-MatchPeople.md` 1) | edit data | by id, so they follow the men |

The HUD's team names (`*0x1436F9B38 + 0x90`) and crests belong to `menusystem::utility::Symbol`: its constructor `0x140E5DEA0` takes the names from T
(INF: the rest of it only draws), `0x141FB4610` makes one when there is none. `*(D+0x58)` (0x1B98 bytes) holds the two teams' appearance records and
the texts of the match; `0x141FE20A0` step 7 fills it.

Not placed yet (OPEN): sleeves' competition code, AI level, stamina at the start, captain,
set-piece takers, entrance and scene people (`FixDemoEnv`, `0x1A3520C0..`), and the tables of ids at `0x2E013C3C`, `0x2CB63128`, `0x7FF5D9E90094`.

## 2. Proof on the captured pair (C)

PES's functions fed with 721 and 749 again, then every word of the process compared with the state's file:

| after | differs from the capture |
|---|---|
| `0x141522C30` for both sides (T) | one word for 11 + 8 men: the condition, which the menu had rolled |
| `0x1408E3ED0` (game plan) | nothing |
| `0x141FB5120` (owner's copy) | 22 numbers made from the clock (`ML+0x1A62C`, `+0x1A79C`) |
| `0x141FE3830` (setup) | the condition; padding inside the team's block (`+0x7C0` on); the match info's `+0x1168..0x118F`, put back to before the kick-off |
| `0x14041C3D0`, `0x141FBAC10` (`TeamInfo`) | the condition; byte 1 of man `+0x5C`, 100 against 77 to 99 in the capture, which has 41 s of play behind it (INF: strength left) |

All abilities, names, numbers, line-ups, places and tactics are the captured ones byte for byte.

## 3. Swap inside the running match (C, works; superseded)

Between two frames: roll the condition, `0x141522C30`, kits by `0x1414C2010` and `0x1414C2020`, game plan (`+8` = 2 for the call), `0x141FB5120` with the
key found in T, `0x141FE3830` with the match info's 0x28 bytes at `+0x1168` kept, `TeamInfo+0x2EEC` = 0, `0x14041C3D0`, `0x141FBAC10`, match step 31.
Step 30 stops the match (`0x1050004`) and nobody starts it again. Run: 743 against 757, 3,000 frames, their ids, names and numbers, every man moving
70 to 290 m, a set piece and a stoppage. Still the old teams' there: the four kits of the frame and the HUD's names.
The code: `git log -- apps/pes_match_teams.cpp`, first version.

## 4. PES's own load (unfinished)

`pes_match STATE IMAGE ROOT --home TEAM --away TEAM` sends `0x1050005` in its first frame, waits until the owner stands in state 0 without a match,
writes T (`PutTeams`) and gives the owner the command `match_start` (`StartMatch` > `0x141FBFBC0`: state 2). From there everything of section 1 is PES's
work: state 6 (`0x141FB2980`) calls `0x141FB5120` for both sides, state 8 the rest. The message `0x105001A` (rematch) must not be sent: it sets
`owner+0xDA`, and the exit then keeps the game plan, kits and names of the old teams.

**Where it stops (C).** Owner state 0x15 step 5, frame 20, the frame never ends: destructor `0x140456980` (reached from the listener `0x140A8EEE0`) >
`0x1404AB5B0` > packed `0x143F33BB0`; rcx = 0x2CB46130, rsp = 0x2295DB80. After 48,000 blocks the packed code does at `0x15A8934AE`
`push 0x6F15B05B9D10; jmp 0x6F15B04A7995`. Both lie in the state's copy of `steam_api64.dll` (base 0x6F15B04A0000, 0x11E000 bytes).
- Ruled out: a wrong translation or a wrong hand-over. With the function wholly in the emulator (`PES_FORGET=143D14000`) it hangs at the same place.
- PES's code and that DLL alone in an emulator, on the captured memory, run through and return (48,676 blocks).
- Cause: `apps/pes_match_emulate.cpp` never fetches code outside PES's (`OnUnmapped`, `InCode`), and `Emulate` then tries the same address for ever.

**Next step.** Let `OnUnmapped` fetch from the DLL's range too (a module of the state, no model of ours for it), and make `Emulate` stop with the
address when a fetch fails twice. Then the same run again; what states 0x15 step 6 to 8 do is untested. OpeningWhistle meets the same exit.

```bash
off/emubuild.sh OUT WORKTREE            # the build with the emulator
PES_FOUND=FILE OUT STATE IMAGE ROOT --home 743 --away 757 > frames.bin   # the owner's states appear on the error output
```

Then: the captured pair (the men's setup against section 2), another pair for 3,000 frames with kits and HUD names, one picture, the test of the writer
(`PutTeams` for 721 and 749 leaves T as captured but for the condition), and `--home`/`--away` in `src/gdext/pes_match.cpp`.
