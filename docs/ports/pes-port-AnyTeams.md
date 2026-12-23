# AnyTeams: PES's match with two other teams (23-12-26)

Tags: C = read in the capture or in the instructions (decompile named by address); INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`,
team 721 at home against 749. No run has confirmed the swap yet: section 3 is a plan.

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
| player record: key (`+0x2C`), names, abilities packed in bits | `T+0x1308 + 0x188 (40 s + i)` | `0x1414C09A0`, called by `0x141522C30`; empty ones reset by `0x140AA1700` | DB player, found by `0x1414BC9A0` | OPEN |
| kit and keeper's kit chosen | `T+0x120 + 4 s`, `T+0x128 + 4 s` | setters `0x1414C2010`, `0x1414C2020` | the menu's choice, not `0x141522C30` | HUD colours |
| game plan: line-up now, tactics | `*` of the getter `0x1408E1AF0`, side s at `+0x14 + 0x248 s` | `0x1408E3ED0` when there is none; else only taken over | T (INF) | copied to the registry by `0x141FBAC10` |
| owner's copy: team key, player keys, shirt numbers (`ML+0x34`), colours, names | `ML+0x1A4E8 + 0x170 s`, `ML+0x1A850 + 0x40 s` | `0x141FB5120` | T | shirt numbers go into the setup |
| setup of a man, 0xF0 bytes: key, abilities as bytes (`+0x08`), condition (`0x141FC1380`), number (`+0x86`), name (`+0x9C`) | `ML+0x1A8 + 0x3A10 s + 0xF0 i` | `0x141FE3830` (owner state 8, step 2) | T; ratings by place from the game plan | copied on, then not read by the frame (INF) |
| setup of a team: key, two kits (`+0x1470`, `+0x1474`, `+0x1478` of its block) | setup team `+0x2580` | `0x141FE3830` | T | copied on |
| `TeamInfo` of the registry: 40 squad places, 40 men of 0x128 bytes | match `+0x6B0 + 0x28 s` leads to it, two buffers 0x2F00 apart | `0x140A3B3A0` from `0x14041C280` from `0x14041C3D0(match, setup)` | setup | the man's row, `0x140A3AF60(info, i)` |
| team's match data | match `+0x660 + 0x28 s`, block at `+0x8E08` | `0x1404175A0` from `0x14041CE80` | setup | every frame |
| `match::Player`: id (`+0x20`), number (`+0x7C`), name, height | `*(0x1436F3FC0 + 8k)` | `0x14041A390` > `0x140922D40` > `0x1408BE840` (match steps 6 to 27; step 31, or 32 to 52, does it again) | his `TeamInfo` row | every frame; his own copy, so the men must be set up again after a swap |
| kits drawn | `draw::util::Uniform::Impl` `+0x10` | `0x141FB4610(owner, kit, keeper, kit, keeper)`; returns at once while the old `Uniform` lives | setup | the frame we send |
| appearance, print name | DB, by player id | already there for every player (C for the table, `pes-port-MatchPeople.md` 1) | edit data | by id, so they follow the men |

Not placed yet (OPEN): crest, short team names of the HUD (`menu+0x90`), sleeves' competition code, AI level, stamina at the start, captain,
set-piece takers, entrance and scene people (`FixDemoEnv`, `0x1A3520C0..`), and the tables of ids at `0x2E013C3C`, `0x2CB63128`, `0x7FF5D9E90094`.

## 2. Which way (a or b)

**(a): feed the source, call PES's own functions.** Evidence: PES has the same short path itself. `0x141FDC530`, in the running owner, calls
`0x141522C30` for both sides, sets the kits, writes the setup and calls `0x141FB5120`. The database already holds every team, so no record has to
be written by us: a team's number is the whole input.

(b), owner states 8 to 14, builds a new match beside the old one, whose destruction (state 0x15) and files are untested. It stays the way to a
match from its first minute.

## 3. The calls (plan, not run to the end)

1. `0x141522C30(team << 14, side, 0)` for both sides; kits by `0x1414C2010`, `0x1414C2020`.
2. `0x141FB5120(ML, side, team << 14, 0)` for both sides; `0x141FE3830(ML)`; `0x141FBAC10(ML)` for the game plan.
3. `0x14041C3D0(match, ML+0x140)`; the men again by match step 0x1E.
