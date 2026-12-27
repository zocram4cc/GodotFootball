# A match without the captured menu state: what it reads, who made it, what would replace it

26-12-26. Tags: C = measured or read in the instructions; INF = inferred; OPEN.

The owner's order: no more need of `PES_STATE` (1.9 GB, PES waiting in its main menu), later none of `PES_EXE` (463 MB). This is the list that
comes before any building, and what it says about the size of the job.

## The answer

- A whole match reads about **12 to 13 MB** of the 1.9 GB (C). 7.5 MB of it is one sound cue sheet, about 3 to 4 MB are animation files: both come from
  the install. What is left, about 1.7 MB, belongs to PES's menus (1.1 MB) and to some dozen managers of the game.
- All of it hangs on about **185 words** of the program's own data that point to an object; the 40 biggest hold 99.9 % (C).
- PES makes these objects itself, in 15 named steps (`status, platform, base, foxsys, havok, debug, dispatcher, render, sound, movie, other, game, hid, other`).
  So the way is to **run PES's own start**, not to rebuild objects by hand (INF).
- Tried from a blank memory: 6,811 of the 6,842 static initializers ran, and of the 12 steps that do something four, among them `game` (C).
- `PES2021.exe` of this install is not packed: its code is byte for byte the image's (C). So the image can go the same way, from the file.

## How it was measured

`pes_match_reads` guards every page of the state; each access is noted once per word, with the function of PES's that made it. Two whole matches:

| match | frames | pages touched | bytes read from the state | roots |
|---|---|---|---|---|
| day, stadium of the state | 25,514 | 10,619 | 12.1 MB | 181 |
| night, rain, stadium 29, coach's orders | 46,381 | 11,342 | 13.5 MB | 187 |

`tools/dev/state_reads.py` adds the file up, `tools/dev/state_roots.py` gives every byte to the root it hangs on and names the functions that store that
root. The byte figures are a lower bound: a page that shows nothing new for 400 accesses stays open for the next 500 frames, so single words in busy pages
are missed. A state with only the listed words, the rest 0xCC, falls in its first frame. The pages are complete for the first match: with the 9,355
pages of the state it touches (38 MB) kept and every other byte 0xCC, all its 24,828 frames are byte-equal to those from the whole state (C).

```
cmake --build build --target pes_match_reads
PES_READS="reads.bin 500" build/apps/pes_match_reads STATE "$PES_EXE" PES_ROOT --home A --away B --one-match > /dev/null
python tools/dev/state_reads.py reads.bin build/apps/pes_match_reads STATE "$PES_EXE" --out list.json     # needs capstone
python tools/dev/state_roots.py list.json STATE "$PES_EXE"                                                 # needs numpy
```

## The list

First match; bytes and blocks as read. "Made by": the functions that store the root.

| root | bytes | blocks | what (class names from the virtual tables) | made by |
|---|---|---|---|---|
| `0x143AAB620` | 7,546,468 | 55 | sound library; 7.46 MB is one cue sheet, copied once in frame 122 (`0x141B811A0`) | `0x1422EEBA8` |
| `0x1437CEAA0` | 2,289,212 | 1,446 | `And::ResManager`: the animation clips and their containers | `0x141B01230`, step `havok` |
| `0x1436CF7E8` | 321,788 | 1,068 | `fox::anim`: open animation files by path | `0x1401B5B00`, a static initializer |
| `0x14372D5D8`, `0x14372CF10`, `0x14372D3F0` | 914,394 | 12,619 | the menus' movie player: movies, sprites, textures' records | `0x14004A630`, `0x140016C00` |
| `0x1436F9AC8` | 208,452 | 8,140 | `menusystem`: the tree of the open menu, its texts and fonts | OPEN |
| `0x143704E88` | 60,708 | 57 | `sys::TaskManager`, fonts | `0x14149B090` |
| `0x143705E10` | 45,602 | 3 | OPEN | `0x1414B60A0` |
| `0x1436ED448` | 37,596 | 1,446 | OPEN; as many blocks as `ResManager` | OPEN |
| `0x1436F4FB8` | 33,248 | 4 | `fixdemo::DB`: the table of the scenes | `0x140A7C880` |
| `0x1437F89E0` | 24,195 | 1 | `game_mode::MatchListener`: the owner of the match | `0x141FB03D0` |
| `0x1436DCD68` | 12,596 | 181 | OPEN | `0x143DF9B10` |
| `0x1437F0AC8` | 7,788 | 131 | the game's registry and job graph | `0x141B55E70`, step `game` |
| `0x1437012E8` | 6,035 | 270 | `sound::chant::Player` | OPEN |
| `0x1436F0278` | 4,175 | 30 | `HidMan`: the pads | OPEN, step `hid` (INF) |
| `0x1436F9A68` | 3,847 | 1 | `menusystem::BgLoading` | `0x140E4A650` |
| about 165 more | under 3 KB each | | | |

Another 170 KB hang on no root by pointers the match read. Beside the heap a match reads 134 KB of the program's variables (`.data`).

## PES's own start

`WinMain` (`0x140227990`) is an init (`0x1403FF7A0`), a loop around `0x1403FF860` (one frame; the job graph we run today lies below it) and an end. The init goes
through a table at `0x1434452D0`: 15 entries of 0x20 bytes, a name and three functions. Before it the runtime calls 6,842 static initializers (`0x142530878`).

Branch `Boot`: `tools/dev/blank_state.py` makes a state from `PES2021.exe` and the image alone (untouched variables, one thread, an empty stack);
`pes_match_emulate` with `PES_BOOT=1` runs the initializers and the steps, each in a copy of the process first.

| piece | result on the blank state |
|---|---|
| static initializers | 6,811 of 6,842 ran. 28 of the 31 others wait for one more relocated flag test of a family of which four are read already |
| `0x1404064D0` before the steps | ran |
| `dispatcher`, `game` | ran; `debug` and `movie` have nothing to do |
| `status` | stops in the relocated `0x1414A1310`, a constructor's helper |
| `base`, `foxsys` | stop below `0x141B36230`, the start of PES's thread library |
| `platform`, `havok`, `render`, `hid`, last `other` | fall over what the steps before them did not make |

Functions the layer lacks: 581 for the init and the frame loop, 4,918 for the initializers, by direct calls; it holds 75,706 (C). What is called through
tables comes on top (OPEN).

### The sound

The first version of this start left the sound library out whole, and the match was silent: PES looks for each cue in the open cue sheets, and none could open.
Godot plays the sounds, so what is needed of the library is only what opens a sheet (`StartSound` in `apps/pes_match_boot.cpp`): its lock (`0x143AAB690`), the size of its
record of a sheet (`0x141B7E780`), room for the records, and the first half of PES's thread for the sheets (`0x141484E90`, whose scrambled part `0x141490B60` marks the table
of 64 sheets as ready). PES's own layer above it refuses every order until the top bit of `0x1437F1340` is set, then steps its voices (none: `0x1437F18E0` below 0) and
its listener (`0x1437F1918`, `0x1437F1930`). Checked: the cues of the walk-in are the captured state's, two matches after each other open and close their sheets.

## What it means for the job

Realistic, and smaller than feared. In this order:

1. **Initializers and the steps without graphics** (`status` to `dispatcher`, `game`, `hid`): Windows calls to answer, functions to add to the layer, and three
   obfuscated places to classify by what they do. Those that test the processor's trap flag (below `0x1423A7500` and `0x1419F9030`) are left out, not run.
2. **`render` and `sound`**: PES asks Windows for a graphics device and a sound device. Today's state brings finished ones along; here a stand-in must answer.
   The biggest unknown.
3. **From the start to the first match**: PES then loads its menus, the teams and the options, about 1.1 MB of the list being menus. Either its own way through title and
   main menu, or straight to the match as `StartMatch` does today, with the menus' parts left out where the match only looks at them. To be decided by
   which of them the match cannot do without: OPEN.
4. **Proof:** the same match from the blank start and from the captured state, frame by frame. Whatever depends on addresses or on the order of
   allocations may differ (OPEN).

Not known: whether another copy of PES has an unpacked `PES2021.exe` as well.
