# The formation record (0x258 bytes)

PES keeps one record per team for its game plan, in the database: `DB + 0xC4CA0C + i * 0x258`, `DB + 0xD0BCF0` of them, at most `0x514`
(`0x1414BC780` finds one, `0x1414BC270` inserts or replaces one, `0x1414C5FF0` resets one). `DB = *(*0x143705E10 + 0x48)`.

C = read in the instructions of the flat image (`.pdata`-anchored decode). INF = inferred. OPEN = not known.

## How PES fills it from a save

| step | address | what it does |
|---|---|---|
| all edit data into the database | `0x141EF7C60` | calls the steps below (C) |
| the manager's data, per team | `0x141EF8120` | finds or makes the record (`0x1414C5FF0`, `0x1414BC270`) and copies the name (`+0x08`) and the fields at `+0x36`, `+0x38`, `+0x3A` field by field (`0x141F12D90`) (C) |
| the tactics, per team | `0x141EF8C00` then `0x141F14F70` | takes a block of at most `0x218` bytes and copies it to the record's `+0x40..+0x258` (C) |

The block is the save's tactics record without its first four bytes (the team's number). That the two are the same bytes is INF: PES's copy
and the field offsets of 4cc-studio's PES20/21 tactics schema (`pes_savefile/src/schema/pes20.rs`, MIT or Apache 2.0) agree on every field
both know. So **record offset = save tactics offset + 0x3C**.

`0x141F14F70` copies the three presets with `0x1408E0DB0`, which leaves out their bytes `+0x6A`, `+0x6B` and `+0x9D..+0x9F`, and then copies
`+0x220..+0x258` whole (C).

## The record

| offset | size | field | verdict |
|---|---|---|---|
| `0x00` | u16 | the record's first key (0 for a team's) | C (compared by `0x1414BC270`) |
| `0x04` | u32 | team number | C |
| `0x08` | text, 0x2E | manager's name | C for the copy, INF for the meaning |
| `0x36`, `0x38`, `0x3A` | | manager's fields | OPEN |
| `0x40` | 3 × 0xA0 | the three presets (below) | C |
| `0x220` | 11 u8 | starting eleven: the squad index of the man at each place | C |
| `0x22B` | 29 u8 | bench, then reserves: squad indices | C |
| `0x248` | u8 | long free kick taker | INF (4cc-studio) |
| `0x249` | u8 | short free kick taker | INF |
| `0x24A` | u8 | second free kick taker | INF |
| `0x24B`, `0x24C` | u8 | left and right corner takers | INF |
| `0x24D` | u8 | penalty taker | INF |
| `0x24E..0x250` | 3 u8 | players to join the attack (`0xFF`: nobody) | INF |
| `0x251` | u8 | captain (squad index) | C |
| `0x252` | u8 | automatic substitutions | INF |
| `0x253` | u8 | automatic offside trap | INF |
| `0x254` | u8 | automatic preset change | INF |
| `0x256` | u8 | automatic attack/defence levels | INF |

A reset record has the line-up 0 to 39, the takers 9, the joiners `0xFF` (`0x1414C5FF0`, C).

## A preset (0xA0 bytes)

| offset | size | field | reset value |
|---|---|---|---|
| `0x00` | 11 u8 | positions of the eleven places, first phase | the default eleven |
| `0x0B` | 11 × 2 u8 | their places on the pitch (y, x) | |
| `0x21`, `0x2C` | | the same for the second phase | |
| `0x42`, `0x4D` | | the same for the third phase | |
| `0x63..0x69` | u8 each | attacking style, build-up, attacking area, positioning, defensive style, containment area, pressuring | 0 |
| `0x6C` | 2 × {u32, u32} | attacking instructions: instruction, player | 0 |
| `0x7C` | 2 × {u32, u32} | defensive instructions | 0 |
| `0x8C..0x90` | u8 each | support range, numbers in attack, defensive line, compactness, numbers in defence | 5, 2, 5, 5, 2 |
| `0x91..0x9B` | 11 u8 | one byte a place; 4cc-studio does not name them (OPEN) | `0xFF` |
| `0x9C` | u8 | fluid formation | 0 |

Positions, the bytes and the reset values are C (`0x1414C6410`, `0x1408E0DB0`); the names from `0x63` on are INF (4cc-studio).
