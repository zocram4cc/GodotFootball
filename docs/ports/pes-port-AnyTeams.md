# AnyTeams: PES's match with two other teams (23-12-26)

Tags: C = read in the capture, in the instructions (decompile named by address) or seen in a run; INF = inferred; OPEN. Capture:
`live2/pid1916686/seq28042`, team 721 at home against 749.

**State:** PES loads the match of two other teams itself (`--home TEAM --away TEAM`), walks them out, kicks off and plays on (section 4, C, 24-12-26). So far
in the build with the emulator only: the functions the load reaches are not all in the layer.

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

## 4. PES's own load

`pes_match STATE IMAGE ROOT --home TEAM --away TEAM` sends `0x1050005` in its first frame, waits until the owner stands in state 0 without a match,
writes T (`PutTeams`) and gives the owner the command `match_start` (`StartMatch` > `0x141FBFBC0`: state 2). From there everything of section 1 is PES's
work: state 6 (`0x141FB2980`) calls `0x141FB5120` for both sides, state 8 the rest. The message `0x105001A` (rematch) must not be sent: it sets
`owner+0xDA`, and the exit then keeps the game plan, kits and names of the old teams.

What a load needs beyond the layer (C unless marked):

| owner | what it waited for or lacked | here |
|---|---|---|
| 8, step 0xA | the crests' loader `menusystem::utility::Symbol`, done when its `+0x2B4` is 5 | its update `0x140E5E570` runs |
| 0xB, step 3 | the boards' and the stadium's `*.xml`, opened and waited for in the middle of a frame (`0x1414A9730`) | read at once |
| 0xD | the match's sound banks (`0x141481FD0`); Godot plays the sounds, nobody loads them | answers "not busy" |
| 0xE | `fox::ph::Daemon` (`0x1437785B0`), gone with the old match | `__wrap_anime` makes it again |
| 0x10 | the world's first step, a function pointer in `fox::ph::CollisionBroad` (`+0x80`) | `src/pes/guarded/physics.cpp` |

The functions behind the outside check that lie on the way: `src/pes/guarded` (objects, scene settings, match constants, physics).

## 5. The match's settings (24-12-26)

PES's menu of match settings (`0x140AD6270`) writes them into T (section 1), and `pes_match` does the same before the load (`PutTeams`). C, read in the instructions,
unless marked. `0x141FC35B0` makes the running match's settings E of them.

| option | in T | set by | in E |
|---|---|---|---|
| `--minutes` | `+0x1C`, byte; T's constructor puts 10; the menu offers 5 to 15, 20, 25, 30 (`0x14267A5E0`) | `0x1414C1D00` | `+0x58`, float, held to 1 to 30: the whole match's minutes |
| `--extra-time` | `+0x2C`, byte | `0x140A59F80` | `+0x66` |
| `--shoot-out` | `+0x2F`, byte | `0x1414C1E30` | `+0x67` |
| `--stadium` | environment `+0x70`: `+0`, u32; the constructor puts 29 | stored | |
| `--night` | environment `+4`, u32, 0 or 1 | stored | |
| `--weather` | environment `+8`, u32, 0 fine, 1 rain, 2 snow (INF for 2) | stored | |
| `--home-kit`, `--away-kit` | `+0x120`; the kit's number in the low 7 bits of its key | `0x1414C2010` | |

The owner copies the environment (0xA0 bytes, constructor `0x1414C13A0`) in its state 6, step 0 (`0x1414C07B0`). That `+4` is night and `+8` the weather is INF, strong:
`0x141EACD80` takes three words in a row as the stadium, night and rain of a file's name (`0x141ED2F60`), and the match is wet when `+8` is 1 or 2 and one more word is above 1.

**The weather does not change the play (C, 24-12-26).** 757 against 721, seed 1, 5,500 frames from the state without a match: ball and men are the same to the last bit in dry
weather, rain and snow. The ball's rule for the ground (`0x1408723D0`) gets pitch 1 and weather 1 in all three, as in every capture of the running PES (`pes-re-ball-contact-2.md` 3.2).

**Which stadiums load** (24-12-26, 755 against 767, 9 to 25 s of each, so the load and the walk-out, not a match): all 56 tried send frames. Three things stood in the way:

- `0x1414A81B0` puts a pack's name together with a `std::stringstream` (models in `apps/pes_match.cpp`).
- PES mounts the stadium's pack (`0x1414A8420`). `PesVfs` has all of them open, so only the number is kept.
- 13 of them (1, 3, 4, 21, 24, 25, 48, 51, 56, 57, 58, 61, 66) lack `common/render/model/bg/hit/stadium/stNNN/hit_stand.geom`, the shape the ball hits; the install has it for every
  other one tried. PES then asks for it once more through `fox::RawFile` (`0x1402B0360`), whose file the thread of `fox::fs` reads (`0x1403C9890`, commands `0x1403CA4D0`). `pes_match`
  has no such thread and reads the file at once, or leaves the error PES's own thread leaves (`+0x40` = 4, `+0x44` = `0x84E8905C`, `0x1402B00A0`): these stands have no shape in PES either.

**The 13 past the kick-off** (24-12-26, 757 against 721, seed 7, `--minutes 5`): each ran 10,000 frames until its reader closed it. The clock starts between frame 6,069 and
6,927, and 3,073 to 3,931 frames of the first half follow (654 to 1,311 s on the clock). Stadiums 3 and 51 were run twice: all 10,000 frames are the same byte for byte, without
`debug.frame_ms`, the time the frame took to compute. No whole match was played, and nobody has looked at what the ball does at a stand without a shape.

PES's thread answers after `0x1402B0360` has returned, `pes_match` before. The two functions of the layer that call it (`0x1402B0000`, `0x1402B0270`) read only its result code
before they return, and that is 0 both ways. Code further up was not read. Not modelled: PES's errors for a request it cannot make (`0x84E8905B`) and for a read that fails (`0x84E8905E`).

Season, ball, grass, pitch, level, injuries, substitutions and conditions have options too since 25-12-26: `docs/re/pes-re-prematch-menu.md` 4 and 5.

Not known, so no option:

- Environment `+0x10` to `+0x98` but for grass (`+0x74`) and pitch (`+0x78`): `+0x10` is a team's key, `+0x18` to `+0x20` hold 1 to 3 and are carried to the stadium's load; meanings open.
- T `+0x33`.

**Own formations.** At the kick-off of 743 against 757 the 21 men stand on the places of their own teams' plans in the database (section 1), not on
those of the captured pair; in the scenes before it they stand where the captured pair's rematch has them.

**Played through (C, `--seed 0`, from a state without a match).** 743 against 757: clock from frame 6,491 of the recording, half-time at 29,241, end at 51,151
1:1. The men move about 2 km each (the keepers 1.2 km); no jump of a man but where a scene cuts. Then the owner stands in state 0x14
step 3 for good: OPEN what it waits for, the menus after a match (INF). 757 against 721 plays too (9,000 frames). No picture compared yet.

```bash
off/emubuild.sh OUT WORKTREE            # the build with the emulator
PES_FOUND=FILE OUT STATE IMAGE ROOT --home 743 --away 757 --seed 0 > frames.bin   # the owner's states appear on the error output
```

## 6. A team file in place of a team of the install (28-12-26)

`--home-file` and `--away-file` put a team file into the records of its number before PES takes a match's teams from them
(`apps/pes_match_team_file.cpp`), so everything after that is PES's own loading.

- **A man:** a blank record of his number (`0x140A9FD00`, `0x1414BC3C0`), then PES's loader of a save's player (`0x141EF8660`), which also
  writes his looks record. Nothing of the man who had the number stays; a value beyond PES's limits stays blank.
- **Squad and tactics:** written as PES's own loaders write them (`docs/re/pes-re-formation-record.md`). A man the team already has keeps
  his squad slot, because PES names men by slot and the file's order is the line-up's.
- **A team or men the install lacks** are added. PES adds men and formations itself (`0x1414BC3C0`, `0x1414BC270`) but never a team, so the
  team table is opened by hand, at most 750 teams. A new team has no kit colours of its own.
- The manager and the kits stay the install's: a team file does not hold them.
- `PES_TEAM_FILE_DIFF=1` prints every byte of the team's records that the file changed.
