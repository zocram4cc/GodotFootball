# KickOff: a match that PES loads itself (23-12-26, OpeningWhistle)

Tags: C = seen in a run or read in the instructions; INF = inferred; OPEN. **Unfinished: PES takes the captured match down to its last wait; no new match is
loaded yet.** Owner = `game_mode::MatchListener` (`*0x1437F89E0`), state `+0x28`, step `+0x29`. Its states: `pes-port-MatchLife.md` 3.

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

## 2. How far it gets (C, run of 21:48)

| frame | state 0x15, step | |
|---|---|---|
| 3 to 18 | 1 | the screen fades out |
| 19, 20 | 2 to 5 | HUD, camera, listeners go (message 8, mask `0x4020000`) |
| 21 | 6 | match, replay deleted; `*0x1436F3F78` = 0 from frame 22 |
| 23 to 80 | 8 | counts `+0xEC` down |
| 81 on | **0xA** | **waits for ever** |

**Step 0xA waits for `0x14149D1D0(*0x143704EA8)`**: every movie of `sys::MovieManager` (list at `+8`) must have `+0x3C` = 4, or 0 with `+0x10` = 0. The capture
has one `MovieManager::Movie` (vtable `0x142969C88`) in state 2. INF: it is the movie of the screen wipe, and nothing in `pes_match` plays or closes movies. The list
in the stopped run itself was not read.

**Next:** read who moves a `Movie`'s `+0x3C` (its methods `0x14149C940`, `0x14149D400`, `0x14149C9B0`; users of the manager `0x141F16920`, `0x141F16E90`,
`0x141F17110`, `0x141EAB080`), and give the manager its tick, or an ending for a movie nobody plays. Then states 0 and 2 to 0xF.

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
  address 0x130. `pes_packed_ret` (`pes_dispatch.hpp`) has the same gap: it asks `pes_behind_call` without looking at `entry_rsp`. OPEN.
- An address outside PES's code ended in an endless loop; it is named now.

## 5. Run

State directory: that of `pes-port-MatchInGf.md` 5, `start.txt` with these lines more. Build with `PES_EMULATE`; every change of the owner's state is printed.

```
post 2 105001a
post 2 1050018
post 2 1050005
```

No frame is written while the owner is in state 0x15 or 0 to 0xD: the reader sees nothing then. Not tested: whether the reader (`PesMatch`) waits that long.
The library must be built with the two functions of section 3 as replaced ones; `build_layer.py` finds them in `apps/`.
