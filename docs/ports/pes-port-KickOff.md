# KickOff: a match that PES loads itself (23-12-26, OpeningWhistle)

Tags: C = seen in a run or read in the instructions; INF = inferred; OPEN. **PES loads a new match and walks both teams out; the
kick-off itself is next.** Owner = `game_mode::MatchListener` (`*0x1437F89E0`), state `+0x28`, step `+0x29`. Its states: `pes-port-MatchLife.md` 3.

## 1. How PES starts a match (C)

PES's menus queue messages at the mode controller, `0x14149B790(controller, message, text)`; its listener `0x14149B870` sends them at the next tick.
In `pes_match` a stand-in does that; a line `post FRAME MESSAGE` in `start.txt` queues one.

| wish | messages | what the owner does |
|---|---|---|
| the same two teams again ("Rematch", pause menu `0x1404DDA60`) | `0x105001A`, `0x1050018`, `0x1050005` | `+0xDA` = 1; state 0x15 keeps kits, game plan and team data; state 0 goes to 2 by itself |
| other teams | `0x1050005`, then in state 0 `0x1030009` with the text `match_start` | `+0xDA` = 0: everything goes; `0x141FBFBC0` reads the text, state 2; state 6 (`0x141FB2980`) sets both teams up |

Message 4 (the old attempt: 4 written at `0x143519830`) is no new match: the owner's step 3 only puts the men back (match steps 0x37 to 0x3B).
Other texts of `0x1030009`: `match_enable`, `match_disable`, `rematch`, `match_direct`, `match_1on1`, `match_training`, `match_online`, ...

The way of a rematch: 0x15 (down) > 0 > 2 > 3 > 4 > 5 > 6 > 8 (makes the match) > 0xC (its world) > 7 > 9 > 0xA > 0xB > 0xD > 0xE (the entrance, when the setting
`+0x6D` is 1; it is 1 in this capture) > 0xF > 0x10, which sends `0x1050001` and `0x1050003`: play.

## 2. How far it gets (C, run of 23:12)

PES takes the captured match down, loads the new one and walks both teams out. It falls over in state 0x10, step 2, frame 6471.

| frame | state, step | what happens |
|---|---|---|
| 3 to 21 | 0x15, 1 to 6 | the screen fades out; HUD, camera, listeners, match and replay go; `*0x1436F3F78` = 0 from frame 22 |
| 23 to 80 | 0x15, 8 | counts `+0xEC` down |
| 81 to 126 | 0x15, 0xA > 0, 2, 3, 4, 8, 0xC, 7 | both teams set up, the match object and its world made |
| 127 to 132 | 9, 0xA, 0xB | kits, faces, stadium; step 3 waits for the file threads |
| 134 to 137 | 0xD | the sound loads |
| 139 to 205 | 0xE, 0 to 5 | match steps 0 to 0x1D: cutscene tables, 22 men and three officials, the entrance's files |
| 206 to 6465 | 0xE, 7 | the entrance (104 s) |
| 6467 to | 0xF, 0x10 | the kick-off's state |

**Skipping the entrance.** The scenes hang at owner `+0x18F38`. Their player `0x141F59380` (step at `+0x1D8`; 6 = a scene runs, 7 = the end) looks at `+0x56`, "a button was
pressed": with everything loaded (`+0x21C` = 0x1F) and `+0x4B` ("may be skipped", which the owner sets) it sets `+0x55`, and all scenes end. `pes_match` writes `+0x56` for the
order `skip`, and by itself while a match waits to be left, because the owner takes `0x1050005` only from state 0x10 on.

What PES waited for that is not here, and what answers it now (`apps/pes_match.cpp`):

| place | wait | answer |
|---|---|---|
| 0x15 step 0xA (`0x14149D1D0`) | every movie closed | `StopMovies`: a movie asked to stop says it did |
| 0xB step 3 (`0x14149ACB0`) | the lists of `sys::FileReadProcessThread` (`*0x143705DC8`) and `sys::FilePostProcessThread` (`*0x143705DD0`) empty | a file read or unpacked is taken out with PES's own `0x1414B0DE0` |
| 0xD step 3 | the sound's `0x10B0002` (`0x14147F3D0`), asked for with `0x10B0001` | `Sound`, in the place of the listener `0x14147F6D0` |
| 0xE step 1, match step 1 (`0x141F5EF60`) | `fixdemo::DataManager`'s bodies loaded | `0x141F42060`, the last step of PES's main loop (`0x1404019B0`), once per frame |

`0x14195C270` (a packet for the renderer, frame 132) is left out: the renderer's allocator has no memory for it here.

## 3. Functions hidden behind the packer's check

Some of PES's functions run only through a check that leaves PES's image (`0x15A8934AE`, one of four such places). That code is not PES's; it is not run
or translated. What such a function does is written out in `apps/pes_match.cpp`:

- `0x1404AB5B0`, destructor of `match::Analyze` `+0x40`: nothing to do. C: its constructor `0x1404AAFC0` makes plain values and three objects whose
  destructors only set a table.
- `0x14041C8F0(match, rematch)`: sets `match+0x7BC`. INF, strong: the function is 7 bytes long, exactly `mov [rcx+disp32], dl; ret`; it is called after the
  constructor and before the destructor; `+0x7BC` is the only byte the class reads that nobody else sets.

Expect more while a match loads. `0x1404AB980` (Analyze's reset, reached from its constructor `0x140456390`) lies in the packer too; whether it takes the check
is not known. A run that reaches one now stops with "leaves PES's image", with the address it entered.

## 4. Found in the emulator

- A `ret` below the stack slot a function was entered with is never its return. Without that test `0x14041C8F0` came back in the middle with rbx = 0 and the owner read
  address 0x130.
- **The translated layer had the same gap (solved 24-12-26, C).** The packer jumps with `push target; ret`, and a `ret` was taken for the return whenever the target lies behind a
  call instruction. In `0x141457410` that is `0x15A356457`: the function came back halfway, with its registers and rsp inside its frame, and always answered no. 622 of the 14,274
  packed addresses listed then lie behind a call. The emulator, entered in the middle of a function by a translated piece, took that piece's depth for the function's.
- The depth that counts is the slot of the function's own return address. A function is cut into pieces that jump to one another, and a piece may pop what an earlier one pushed, so
  the slot is handed from piece to piece (`src/pes/translated/pes_packed.hpp`; test `test_packed_depth.py`).
  Of the functions in `recorded.txt`, the 95 that enter packed code directly still answer bit for bit like the emulator; the other 3,925 have not been compared since.
- An address outside PES's code ended in an endless loop; it is named now.

- **The seed reached no player (solved 24-12-26, C).** With `idle_snd`, 757-721, seeds 1 and 2 played the same match to the last bit up to frame 6500: only two of PES's six
  places that start random numbers from the clock got the seed, and the clock here counts frames. Now all six get it, and the program's own generator (`*0x1437066A8`, the men's
  condition for the day), which comes with a saved state, starts from it too. Seeds 1 and 2 differ from frame 1147, one seed played twice does not, and without `--seed` every
  start is another match.

- **A match from a state taken in PES's menus (solved 24-12-26, C).** The owner (`0x141FBFBC0`) takes `match_start` only while its byte `+0xD5` is 1. The order `match_enable` sets it,
  `match_disable` clears it; after a match it still stands, in the menus it does not. `StartMatch` sends both now. The word `+0x10C` was no obstacle, `match_start` clears it. Two more
  things such a state needs: Windows' page of shared data at `0x7FFE0000` (`0x140A3B640` takes the time out of it), and start-up code that had run already in every older state
  (`0x141EB6840`: its table was declared with one entry of 17).
  OPEN: play stops after the first goal. 757-721, seed 7: 1:0 at frame 8091, then the men move on the spot, ball and camera stand still, and the owner stays in state 0x10, where
  it goes to 0x11 (goal scene, replay) about 300 frames after a goal in a match from the older state. A foul's break before that (frame 5771) went through.

## 5. Run

State directory: that of `pes-port-MatchInGf.md` 5, `start.txt` with these lines more. Build with `PES_EMULATE`; every change of the owner's state is printed.

```
post 2 105001a
post 2 1050018
post 2 1050005
```

No frame is written while the owner is in state 0x15 or 0 to 0xD: the reader sees nothing then. Not tested: whether the reader (`PesMatch`) waits that long.
The library must be built with the two functions of section 3 as replaced ones; `build_layer.py` finds them in `apps/`.
