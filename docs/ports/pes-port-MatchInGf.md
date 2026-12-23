# MatchInGf: PES's own match, drawn by Godot (23-12-26, Main)

Tags: C = read in a capture or in the instructions; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.

## 1. How it fits together

`apps/pes_match` (a process of its own) runs PES's frame in the translated C++ and writes one `pes::MatchFrame` (`src/pes/match_frame.hpp`) per logic
frame to a pipe. `PesMatch` (`src/gdext/pes_match`) reads one per 1/54 s and poses the characters between the last two. `godot/match/pes_match.tscn` is the
scene. GF's own sim (`GfMatch`) is not involved.

- Own process: PES's memory must sit at the addresses it had. A fixed layout promises that; inside Godot any library may lie there.
- No page of PES's memory is executable in it, so no instruction of PES's can run. `native_replay.py cpp` still ran PES's own heap
  (`PesOwnService`), which the count of borrowed functions did not say. Here GF's heap answers.
- 11 calls of the C runtime have no model in the layer (`atol atof _free_locale _create_locale fmodf ceil floor strcmp isdigit isalpha iscntrl`); the
  program models them. The three listeners of `native_replay.py` SKIPPED_LISTENERS return at once.

## 2. Where the drawing's data is (C)

| what | where |
|---|---|
| the match | `*0x1436F3F78` |
| 25 men | `*(0x1436F3FC0 + 8k)`: 0-10 home, 11-21 away, 22 the referee, 23 and 24 his assistants |
| PES's player number | man `+0x20` (also `+0x2C`); team = number / 100. This capture: 721 against 749 |
| finished pose | man `+0x7D8` = `match::AnimePlayer` P; `*(P+0xA08)` = A; rotations `*(A+0x20)`, positions `*(*(A+0x88)+0x50)`, 16 bytes a joint, 20 joints |
| place and heading | `*(A+0x188)`: z row of the world matrix at `+0xC0`, position at `+0xD0`; equal to P+0x20 in degrees |
| ball | `*(match+0x118) - 0x72A0` (vtable `0x14259AF10`), position at `+0xBC` (sample 0 of the 250 predicted ones, 0x28 apart) |

The header G (`*0x1436F3DC8`) holds the ball at `+0x40` only while a frame runs; between frames the slot is 0.

## 3. The pose on the rig (C)

The engine's rotations are in bone frames (x along the bone); the rig's are world-aligned. `R_rig = q_engine * inverse(F_joint)` with F of
`pes-re-collision.md` section 4. Hip, neck and clavicles have no capsule: F follows from the bone directions and the neighbours' axis (`src/rig/joint_pose.cpp`).
Checked on 25 men: every offset is the rig's rest offset times the man's height (knee 42.7 cm against 42.0), knees turn about x only, elbows about y only.

## 4. OPEN

1. The match starts from the capture, so it always starts at the same moment with the same teams. PES's loading replaces that (`pes-port-MatchLife.md` 2, 3).
2. The layer of the whole frame (about 68,000 functions) is not committed; it is built from the user's image (`pes-port-LayerBuild.md`).
3. The ball's turn, the hands and the faces: `pes-port-ManDetails.md`. Cameras, replay and scenes: `pes-port-MatchCamera.md`.
4. GF's heap instead of PES's: blocks get other addresses than in PES's run. Whether anything in the match depends on addresses is not tested.

## 5. Run

```bash
export PES_EXE=/path/to/pes_full.bin        # tools/pes21_import/README.md
cmake -S . -B build -G Ninja && cmake --build build && cmake --build build --target pes_match
tools/godot.sh res://match/pes_match.tscn -- --pes21-root DIR --pes-state DIR
```

`--pes-state`: `mem.bin`, `native_ctx.bin`, `native_maps.txt` (the last two by `native_replay.py stack CAPTURE --image "$PES_EXE"`) and `start.txt`
(`set ADDRESS VALUE`, `tick ADDRESS`, `at FRAME ADDRESS VALUE`; format in `apps/pes_match.cpp`). `../architecture.md` says what that means.
