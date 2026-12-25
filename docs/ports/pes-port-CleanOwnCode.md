# Our own C++ cut into readable parts (branch CleanOwnCode)

Owner's order of 25.12: readable C++, no logic changed. This branch covers the program that runs PES's match and the readers of
PES's files. It is **not merged** yet: it starts from 7b21e6be0, and four of its files have changed on OpeningWhistle since.

## Next step

Merge the current OpeningWhistle into this branch and carry the others' changes into the new files. Known on 25.12 (branch
merge-1225, a4704d2a3), found with `git diff 7b21e6be0 <theirs> -- <file>`:

| Conflicting file | What the others changed | Where it goes here |
|---|---|---|
| apps/pes_match.cpp | `#include "pes/match_report.hpp"`, `ReadReport` | pes_match_hud.cpp (or a file of its own), declared in pes_match_frame.hpp |
| | `Send`: `frame.at_break`, `ReadReport(frame.report)` | pes_match_frame.cpp, `ReadNews`; `WaitsAtBreak` has to be declared in pes_match_flow.hpp (it is file-local now) |
| | `PressContinue` asks `AskedContinue`/`BreaksWait`, `kBreakShown_frames`'s comment | pes_match_flow.cpp |
| apps/pes_match_coach.cpp | orders `continue` and `breaks wait`, `AskedContinue`, `BreaksWait` | same file, `Take` (the function was cut up) |
| src/pes/sound_bank.cpp | `SoundMix`: category names, `SetVolume`, the set level in `Gain` | src/pes/sound_mix.cpp |
| CMakeLists.txt | the source lists are now one name a line | add the new names below to them |
| src/pes/lighting.cpp (may merge silently) | `kStripsRig` in `LightRigPath` | stays in lighting.cpp |
| | `BlackBody`, `LampLight`, `FitCone` | src/pes/sun_sky.cpp (it has `kPi`) or a file of their own |

apps/pes_match_drawing.cpp (`__wrap_draw_layer`) merges by itself. For pes_match.cpp: keep this branch's file
(`git checkout --ours`) and type the hunks above into the parts. Then prove it again (below) against the merged tree *before* the merge
commit: a pes_match built from OpeningWhistle and one built from the merge must write the same frames.

New names for CMakeLists.txt:
- `pes_match` (apps/): pes_match_{answers,crt,dispatch,files,flow,frame,heap,hud,men,overrides,people,process,state,streams}.cpp
- `pesfmt` (src/pes/): atsh, sun_sky, hca, sound_mix, afp_movie, afp_player, afp_font, vfs_sider, uniform_parts, uniform_shader (.cpp)
- where `pes_match` lists lighting.cpp, sound_bank.cpp or vfs.cpp: also atsh, sun_sky, hca, sound_mix, vfs_sider

## Where the code went

### apps/pes_match.cpp (1,775 lines): now options and the frame loop

| File | What it has (old names where renamed) |
|---|---|
| pes_match.cpp | `ParseOptions`, `FixAddressLayout`, `CatchFaults`, `SetUpCpu`, `Orders`, `TakeOrders`, `CarryOutOrders`, `SolveLight`, `PlayFrames`, `main` |
| pes_match_process | `Die`, `Run`, `CallPes`, `CallBack`, `CopyText`, `g_capture` (was g_start), `g_cpu` (g_state), `g_frame_number` (g_frame), `g_seed` |
| pes_match_memory.hpp | `At`, `Store`, `Text`, `Bytes`, `MsvcString`, the register names, std::map node links: once for all modules |
| pes_match_addresses.hpp | the addresses and offsets more than one part reads |
| pes_match_state | `LoadState` (was Map and main's loading), `StartScript` (start.txt), `SaveStateIfAsked` (Save) |
| pes_match_heap | `Heap`, `__wrap_alloc`, `__wrap_free`, `__wrap_region_free`, `pes_native_block` |
| pes_match_files | `GameFiles`, `ReadFiles`, `__wrap_file`, fox::RawFile (`pes_fn_1402B0360`), the file-wait and file-operation wraps |
| pes_match_crt.cpp, pes_match_streams | the C runtime and Windows models with their table; the MSVC stream models |
| pes_match_overrides.cpp | PES functions written out (pose, renderer, clock, seed, animation, sound busy), `SeedProgram` |
| pes_match_dispatch.cpp | `__wrap_lookup`, `__wrap_missing`, `LayerHolds`, `PesGuarded` |
| pes_match_answers | the stand-ins for the menus' and the sound's listeners, `SendToMatch`, `StepSounds` |
| pes_match_flow | `ScreenFades`, `RunFrame`, `MatchRuns`, movies, walk-in skip, breaks, `TraceOwner` |
| pes_match_frame | `SendFrame` (was Send): `ReadNews`, `ReadReplay`, `ReadPlay`; ball, camera, `MatchStands`, sound cues. `frame_ms` is an argument, no global |
| pes_match_men.cpp, pes_match_hud.cpp, pes_match_people.cpp | `ReadMan`/`ReadScene`; `ReadHud`; `ReadPeople` |

In the other modules: coach (`Take`, `Write`, `ReadCoachBoard` cut into steps; `Between` is `RecordBetweenFrames`, `Inside`
`CallInside`, `Arrived` `ArrivedLines`), teams (`ListForMenus`, `PutTeams`), sound (`pes_fn_141B811A0`, `pes_fn_141B7FDC0`), light
(`SolveStadiumLight`).

### Readers (headers unchanged unless said)

| Old | Now |
|---|---|
| lighting.cpp | lighting.cpp (rig from fox2), atsh.cpp, sun_sky.cpp; `FpkArchive::Fox2Member` replaces the two `Fox2In` (lighting, stadium) |
| sound_bank.cpp | hca.cpp + hca.hpp (`HcaWave`), sound_bank.cpp (cue sheet), sound_mix.cpp; big_endian.hpp |
| afp.cpp | afp.cpp (container), afp_movie.cpp, afp_player.cpp, afp_font.cpp; afp_bytes.hpp, afp_movie.hpp |
| vfs.cpp | vfs.cpp (cpks), vfs_sider.cpp (sider.ini, Lua modules); vfs_text.hpp |
| uniform.cpp | uniform.cpp (table, kit records), uniform_parts.cpp (parts, boots), uniform_shader.cpp |

## How it was proven

- Match program, old against new, byte for byte with `debug.frame_ms` and `debug.commit` left out: 3,000 frames from the menu state
  (757 against 721, seed 7), the same with a file of coach orders (plan edits, changes, a second match), a goal state, a saved and
  resumed state, `--teams` and `--menu` output, the light of stadium 13, a whole match (39,270 frames). Same speed (1,500 frames, three runs each).
- Readers, old against new: every field of every installed light rig and the sun and sky hourly; 60 cue sheets with decoded samples;
  every kit of 6,000 team numbers; the file list with and without sider and each gameplay mod; 40 menu containers, 14 fonts.
- ctest without pes_layer_answers, translate_insn, SimMatch and gfsim_run: 336 of 338 pass (3 of them skip), and
  godot_post_compose_test and godot_post_meter_test could not start (no GPU was to be used).

Not proven or not built: `pes_match_emulate` and `pes_match_check` (the changed files compile with `-DPES_EMULATE`); the Godot
extension was built and tested by ctest only, no picture was compared. Not done: src/gdext (pes_character, pes_model, pes_match,
pes_audience, pes_hud), the `pes_adapter.cpp` files over 400 lines.
