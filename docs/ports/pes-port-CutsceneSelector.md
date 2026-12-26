# Cutscene selector: state and hand-over (26-12-26)

Branch `CutsceneSelector`, from `origin/main` 12bf2abf1. **Unfinished (WIP).** The owner's order: two rows at the bottom of General Settings, "Cutscenes : Entrance" and "Cutscenes : Full Time", "Normal" first, copied from PADS's PES 2017 design (`Rigbot/twelfth-man`, read only). The reverse engineering is in `docs/re/pes-re-cutscenes.md` section 9.

## Done

- **PES 2021's pickers and competition numbers** are found and written down (section 9).
- **Forcing a choice** in the match: `src/pes/cutscenes/` (`PES_REPLACE`-style wrappers of `0x1423F0AE0`, `0x141F608F0`, `0x141F4D2F0`, `0x1404879B0`).
- **The match program** takes six settings, as options and in the order `match HOME AWAY NAME VALUE...`: `entrance-scene entrance-cup entrance-stage ending-scene ending-cup ending-stage` (decimal). A scene of 0, or nothing, leaves PES alone. `godot/match/pes_match.gd` passes them on.
- **One entrance seen on film**: `--entrance-scene 65559 --entrance-cup 8 --entrance-stage 5` (ENT_CUPCLUBEUR_FIN, Champions League, final): the walk-in shows a cup on a plinth, the tunnel and the line-up behind it. The cup renders almost black; whether that is this cup's look or a fault of our material is open.

## Not done

- **No menu rows, no list, no storing, no tests of the feature, no player's document.**
- **No ending has been seen on film.** Headless, a forced ceremony at full time (seed 2, 1:0, END_CUPCLUBSOUTH) now runs until the match is taken down, after `0x1420F2110`, `0x1420F2120`, `0x1420F2050` and their table's other methods went into the layer's list. After a shoot-out (seed 1) the ceremony was chosen (`0x70013`) but that match last stopped on `0x1420F2110`, before the last addition; it has not been run since.
- "A draw plays no ending" is by the code (`Winner()` answers 2) and by headless runs that drew; not filmed.
- The winner at full time comes from PES's scoreboard record (read as 1:0 and 0:1 in headless runs).
- Retirement (`0x70027`), runners-up and relegation sides are written from PADS's design and have never run.

## Exact next step

1. Run the shoot-out ceremony headless until it ends without `untranslated` (commands below); add what is missing with `tools/dev/translate/grow_layer.py`. Other ceremonies may reach more.
2. Film one ending and look at it (cup, boards, flags). `ENDING_LAYER` below.
3. The list: C++ beside `src/pes/match_lists.cpp` (`PesMatchLists`), entries `{name, table scene name, scene, cup, stage, condition value}` from the table in section 9.2. Offer an entry only when the install's table holds that scene name, its cuts hold the condition value, and their `.fdc` files exist. Sudamericana and Recopa have no cuts of their own.
4. The rows: `godot/match/hud/pes_match_choice.gd` (`_add_settings`), options `{text, set: {…six names…}}`. The film `matchMenuSettingList` was laid out for nine rows: look at what eleven do. Store the chosen *names* in `user://` (as `pes_system_settings.gd` does); an unknown name is "Normal".
5. Tests (every entry resolves; unknown name gives Normal), player's document, the six entrances, six endings, a draw and the menu page on film.

## Traps

- **Merging needs a new translated layer.** The four wrapped functions must be weak in the layer, or the link fails with `undefined reference to pes_generated_1423F0AE0`. The prebuilt layers (`GF_PES_FRAME_LAYER`) do not have them. `tools/dev/translate/layer_addresses.txt` also grew.
- In the translated match **every competition number reads 0x22** (AFC Champions League): section 9.1. "Normal" therefore walks in with the Asian choreography. This is not caused by this branch and was left alone, because "Normal" has to stay as before.
- The ending picker also runs for half-time and full-time scenes (`0x600xx`): replace only `0x70001`, `0x70002`, `0x70027`. Replacing by `<= 0x70002` made half time play a ceremony and crash.
- The two goal numbers in `*(*0x1436F3DC8+0x310)+0x18` are the shoot-out's kicks, 0:0 at full time.
- A rematch skips the walk-in: test with new matches.

## Commands

```
cmake -S . -B build -DGF_PES_FRAME_LAYER=          # own layer in build/pes_layer (copying another tree's runs/ units/ obj/ saves the translation)
cmake --build build -j6 --target pes_match

# headless, one short match that ends in a ceremony (seed 2 ends 1:0; with --shoot-out 1 seed 1 goes to the kicks)
build/apps/pes_match STATE $PES_EXE $PES21_ROOT --home 701 --away 702 --minutes 1 --one-match --seed 2 \
  --ending-scene 458770 --ending-cup 23 --ending-stage 5 > /dev/null

# film a walk-in
PES21_ROOT=... tools/capture_viewer.sh --scene res://match/pes_match.tscn --movie --frames 1500 --out DIR -- \
  --pes-state STATE --pes-program build/apps/pes_match --home 701 --away 702 --seed 1 \
  --entrance-scene 65559 --entrance-cup 8 --entrance-stage 5
```

`ENDING_LAYER`: the ceremony of seed 2 begins near logic frame 17000, so a film of it needs about 10000 pictures (3.5 GB as `--movie`), or a driver that keeps 3D off until then.
