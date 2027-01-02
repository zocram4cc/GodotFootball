# Changing the code

Read [architecture.md](architecture.md) first: it explains the words used here (image, VA, layer, logic frame). The rules for contributions (no personal
data, no PES files, no magic numbers, test first, look at every picture you make a claim about) are in [AGENTS.md](../AGENTS.md).

This page covers where each part is, replacing a PES function with your own, adding functions the program lacks, finding out why a match stops, and which
tests to run.

## Where which part is

| you want to change | look in |
|---|---|
| reading PES files (archives, models, textures, animations, databases) | `src/pes/`, tried with `apps/pesfmt_dump.cpp` |
| skeletons and posing | `src/rig/` |
| running PES's match: memory and options | `apps/pes_match.cpp` |
| serving PES's files, answering for its menus, breaks, saving | `apps/pes_match_files.cpp`, `pes_match_answers.cpp`, `pes_match_flow.cpp`, `pes_match_state.cpp` |
| the coaches' orders | `apps/pes_match_coach.cpp`; keys and lists: `godot/match/hud/pes_coach.gd` |
| popup screens, debug values, loading a scene's light | `apps/pes_match_popups.cpp`, `pes_match_debug.cpp`, `pes_match_drawing.cpp` |
| who the players are and how they are dressed | `apps/pes_match_people.cpp`, `pes_match_builds.cpp` |
| what goes from the match to Godot | `src/pes/match_frame.hpp` |
| Godot classes (characters, lighting, crowd, HUD data, audio, cameras) | `src/gdext/` |
| the scene, HUD drawing, audio playback, shaders, post-processing | `godot/match/`, `godot/shaders/`, `godot/post/` |
| a PES function rewritten by hand | `src/pes/<topic>/` (`ball_flight` is the worked example) |
| the translator and the layer build | `tools/dev/translate/`, `tools/build_pes_layer.sh` |
| capturing a running PES | `tools/dev/rendezvous/` |

How PES itself does something: [re/README.md](re/README.md). What was built here and what it left open: [ports/README.md](ports/README.md). How smoothly it
runs, how that is measured and what is open: [render/pes-render-Smoothness.md](render/pes-render-Smoothness.md).

## Replace a translated PES function with your own

A function written by hand takes the translated one's place for every caller: the build marks exactly those translated functions as *weak*, so your
definition wins when the program is linked. `src/pes/ball_flight` (gravity, drag, spin, bounce, roll) is the worked example; its
[README](../src/pes/ball_flight/README.md) says which number changes what, and
[ports/pes-port-LayerBuild.md](ports/pes-port-LayerBuild.md) how to choose the next part of PES to rewrite.

1. The function's VA must be in `tools/dev/translate/layer_addresses.txt`, or the layer build refuses.
2. Write the behaviour in plain C++ under `src/pes/<topic>/`, taking structs and numbers, not registers.
3. In `src/pes/<topic>/pes_adapter.cpp` (this file name, one directory below `src/pes`, is what the build searches) turn registers into arguments and
   name the function it replaces, with every range of memory PES's version writes:

   ```cpp
   // (ball, track)
   void Predict(PesState& s) { PredictTrack(At<BallState>(s.gpr[RCX]), At<BallTrack>(s.gpr[RDX]), ...); }
   PES_REPLACE(140876020, Predict, {s.gpr[RCX], sizeof(BallState)}, {s.gpr[RDX], sizeof(BallTrack)})
   ```

   PES follows the Windows x64 convention: arguments in `rcx`, `rdx`, `r8`, `r9` (`s.gpr[1]`, `[2]`, `[8]`, `[9]`), floats in `xmm0` to `xmm3`,
   further ones on the stack above the return address and four empty slots. Take every argument out of `s` before anything calls into PES, also
   from a constructor: a call changes these registers. The check does not see a store that then goes to a wrong place through `At<>`.
4. Add your `.cpp` files to `_pes_by_hand` in `CMakeLists.txt`. They compile with `-ffp-contract=off`: PES's arithmetic is reproduced to the last bit
   only with `float` and the same order of operations.
5. `cmake --build build --target pes_match` (the set of replaced functions changed, so the layer is translated again). Do not link a library made
   before the change with `GF_PES_FRAME_LAYER`.
   If your function calls PES's, do it from PES's depth of the stack: `pes::StackRoom room(s, BYTES)`, its pushes and what it takes off `rsp`. Some of PES's functions hand on a byte they
   never set, which is what an earlier call left there; from another depth it is another byte, once in a hundred thousand calls. `tools/dev/translate/check_depth.py` lists functions to look at.
6. Prove it equals PES's before you change behaviour. Both check builds run PES's function and yours on the same state and print where memory or
   registers differ:
   - on random states, without a match: `tests/pes_ball_flight_check.cpp` is the pattern
     (`cmake --build build --target pes_ball_flight_check && build/apps/pes_ball_flight_check "$PES_EXE"`, seconds);
   - in a match: `cmake --build build --target pes_match_check`, then run the scene with
     `--pes-program "$PWD/build/apps/pes_match_check"`; the call counts come when the match is closed.

   What no match reaches is tried in a match all the same: a case in `tests/made_up/` calls the function in a copy of the running match, hundreds of times with arguments it makes up
   (`PES_MADE_UP=3000` tries each case every 3000 frames; [made_up.hpp](../tests/made_up/made_up.hpp) says how to write one). `-DGF_PES_COUNT_LINES="folder;folder"` builds a
   `pes_match_check` that counts the lines of these folders of `src/pes` for `gcov`, to see that every one has run.

   A function that gives orders (starts a film, sends a message, writes the next step) cannot be run twice on the same match: use
   `PES_REPLACE_ORDERS`, which compares nothing, and write into the module's README how it was proven.

   "PES also writes" means PES's function changes memory you did not name in `PES_REPLACE`: name it, or your function leaves something out. Memory
   it takes from the heap and gives back itself does not count.

   `python3 tools/dev/translate/check_calls.py build/pes_layer` finds calls of PES's functions that leave an argument out. The check builds see that
   only when the register happens to hold something harmful.

   **A rewritten function is taken in only when it is 1:1 with the machine translation:** 0 differ in at least two different matches, every line of it run
   in a comparison (what no match reaches, with made-up situations), and a whole match the same in every frame, byte for byte. The module's README gives
   the numbers.

   Then let it play along with the original game, if you have recordings of it ([real_match](../tools/dev/real_match/README.md)): the strictest judge there
   is. Two functions that had been the same in thousands of compared calls and in four whole matches answered otherwise than PES in a case only the
   original's matches held. Where a recording parts, save your match's state a few steps before (`PES_SAVE="FRAME FOLDER"`) and start `pes_match_check`
   from it: it names the function in seconds.

   After a wanted change they differ, of course. Such a change is a setting of its own, and with the setting off the match is PES's.

## Add functions the layer lacks

The match program ends with `frame N reaches a function the layer does not hold` and `untranslated (0x...)`.

- One address: `"$GF_DIFF_PYTHON" tools/dev/translate/grow_layer.py --exe "$PES_EXE" VA` (a Python that has `capstone`) adds it and everything it
  calls to `layer_addresses.txt`; build again.
- All of a run's at once: `cmake --build build --target pes_match_emulate` (needs unicorn, `pip install unicorn==2.1.1`), run the scene with
  `PES_FOUND=found.txt` set and `--pes-program "$PWD/build/apps/pes_match_emulate"`: it runs what is missing in an emulator and names it in the file.
  Then `grow_layer.py --exe "$PES_EXE" $(sort -u found.txt)` and build again.

Commit the longer list: it holds addresses only.

## Find why a match stops

The match program says why it stopped on the terminal that started Godot; the scene then reports `PES's match ended after frame N; starting over`.

| message of `pes_match` | meaning | next |
|---|---|---|
| `untranslated (0x...)` | a function the layer lacks | grow the layer (above) |
| `Segmentation fault at 0x...` (or another signal) | a null or missing object, or a translator fault | see below |
| `loops at ...` | one frame took more than 20 s | see below |
| `a call returned with another stack pointer` | translator fault | `insn_check.py`, `native_replay.py check` |
| no message, nobody moves | PES waits for something: a file, a menu answer, the end of a film | the debug overlay |

- **Get to the spot again** without playing minutes: `PES_SAVE="FRAME DIR"` a little before it, then start from `DIR`. Without Godot:
  `build/apps/pes_match DIR "$PES_EXE" "$PES21_ROOT" >/dev/null` runs until it fails; it can be run under a debugger.
- **Name an address** of the program itself (`pes_match+0x...`): `nm -n build/apps/pes_match`.
- **Debug overlay** (`F3`, or `--debug` at start): logic frame, clock and period; the state and step of PES's match controller (play, replay, break);
  replay angle; the running scene's file and step; files PES is waiting for and the last one your install lacks; ball position and speed; the man in
  control on each side; frame times; the commit of the program and of the extension.
- **Against PES's own code** (needs a capture, see `native_replay.py`'s help text): `check CAPTURE --lib build/pes_layer/libpestranslated.a` runs
  every translated function one frame reaches beside PES's machine code and names those that differ; `run CAPTURE --frames N` with `--word VA` and
  `--hook VA` shows which values change and who calls what; `watch CAPTURE --word VA` names the instruction that writes a word.
- **The translator's instructions:** `tools/dev/translate/insn_check.py --image "$PES_EXE" --out-dir DIR` compares each instruction form on the CPU
  with its translation.

## Which tests

Run what covers your change. Test programs are in `build/tests/` (`cmake --build build --target NAME && build/tests/NAME`); tests that need PES skip
without what they need:

| set | what then runs |
|---|---|
| nothing | formats, poses and scripts on made-up data, the scan for personal data |
| `PES21_ROOT` | the readers and Godot classes on your install (a minute); `PES21_EDIT_SAVE` for the EDIT save |
| `PES_EXE`, `GF_DIFF_PYTHON` with `capstone` | the translator; `translate_insn_check` takes a minute or more |
| the same Python with `unicorn` too | `readset_windows_test`, `translate_recorded_call_test`, `translate_sqrt_model` |
| all three and a built `pes_layer` (run `cmake` again after it) | `pes_layer_answers_like_pes`: half an hour; `pes_native_heap_test` |

| part | tests |
|---|---|
| file formats | `pes_formats_test`, and the `pes_*_test` named after the reader (`pes_stadium_test`, `pes_editsave_test`, ...) |
| rig and poses | `pes_rig_test`, `pes_joint_pose_test`, `pes_clip_pose_test` |
| match drawing and sound | `pes_lighting_test`, `pes_audience_test`, `pes_turf_test`, `pes_shown_clock_test`, `pes_sound_bank_test`, `pes_match_popups_test` |
| Godot classes and scenes | `ctest --test-dir build -R '^godot_'` (none of them runs `pes_match.tscn`: look at it) |
| layer build | `ctest --test-dir build -R '^translate_(layer_list\|build_layer\|grow_layer)'` |
| translator | `ctest --test-dir build -R '^translate_'`; some tests are not registered with ctest, e.g. `$GF_DIFF_PYTHON tools/dev/translate/test_computed_ret.py` |
| hand-written PES functions | `pes_ball_flight_check`, `pes_match_check` (above) |
| the layer's functions against PES's | `ctest --test-dir build -L layer`, once `pes_layer` is built |
| every commit | `ctest --test-dir build -R repo_pii_scan` (no personal data, no machine paths, no PES files) |

The whole suite is `ctest --test-dir build`.
