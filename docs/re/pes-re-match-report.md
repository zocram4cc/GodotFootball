# PES 2021's screens during and after a match (25-12-26)

C: read in the code or the files of the install; INF: concluded, mostly from pictures of the real game.

## 1. The way through (C)

PES describes its menus' flow in the install: `common/script/flow/Match/*.json`. Each file names the ways on (`events`: name, `to`), and the buttons' texts by section and number
(`G3_W_029` is number 29 of section `G3W` of `all.str`). `MatchPause` leads to replay, camera, leaving, system settings, command list, team select, game plan and sides;
`MatchHalfTime` to the next period, game plan, player statistics, highlights and top menu; `MatchResult` to rematch, team select, highlights and top menu.
`MatchStatsHalf` and `MatchStatsResult` come before the last two: the statistics alone over the picture.

## 2. The films (C)

| screen | film | filled by |
|---|---|---|
| statistics after a period | `licence/resultTeamRecord<licence>.bin`, eleven rows `c_item_0` to `_10` | rows `0x1404E1380`, title and score `0x1404E24B0` |
| the panel's head | `general/pauseMenu.bin`, `pauseMenuInfo` | `0x1404E8040` |
| its pages | `pauseMenu_teamRecord` (ten rows), `_timeline`, `_playerStats`, `_attackingArea`, `_ballWinning`, `_rollControll` | rows `0x1404EB2F0`, values `0x1404EB4E0`; course `0x1404EC000`, built by `0x1404EBD10` and `0x1404EBB00` |
| its buttons | `pauseMenuSelect3` for three, `pauseMenuSelect4` for any other number | `0x1404E60C0`; pictures `general/matchMenuIcon_tex/` |
| system settings | `mode/editSettingList.bin` for the list that leads on, `system/settingList.bin` for the settings (up to 15 in sight), `cmnSlider` for a volume | INF, by the measures of PES's pictures |

A chosen button's picture is drawn in one colour: the film multiplies it by nothing and adds the colour.

## 3. The numbers (C)

PES's match record is `registry::EventInfo` (`*(*0x1436F3DC8 + 0x2A28)`, its block at `+0x10`, behind a head of 8 bytes) `+0x750D0` (`0x140A3E8A0`). In it:

- **Counts:** a side every `0x59650`, its 40 men from `+0x64D8` every `0x2134`; a man has 177 kinds of event of nine numbers each, one a stretch of the match and the last for the
  shoot-out (`0x1408CA920`). A row is the sum over the men (`0x1408C8F50`); which kind stands in which row: `src/pes/match_report.cpp`.
- **Possession:** by minute, one list a side (`0x1408C70E0`).
- **Goals, cards, changes:** three lists of records of `0x28` bytes at `+0x108DBC`, `+0x10ACB0` and `+0x10B2F4`, each with its length behind it; the course of the match merges
  them by their running number.

Proven on two saved matches, one at half-time and one after the end: all 13 numbers of each side equal what PES's own functions return on the same memory (run in an emulator).

## 4. Ours

`src/pes/match_report.*` reads the record, `MatchFrame::report` carries it, `PesMatch.report()` hands it to `godot/match/hud/pes_match_report.gd` (the screens).
`pes_menu_page.gd` holds what all of PES's pages share, `pes_setting_list.gd` is PES's list of settings, `pes_system_settings.gd` says what is in it and what a change does.

- **Pause:** Godot stops asking for frames, so PES's match, clock and sound stand still.
- **Half-time:** the program waits in PES's own break. The order `breaks wait` makes it wait for `continue`; without it a break ends by itself after 600 logic frames, so
  `--one-match` and runs nobody watches go on as before.
  PES's own order (`0x141FBF060`, the owner's messages): 0x105001C "a period is over", the menus answer 0x105001E; 0x105001F "ready", and only when the menu
  is closed do they answer 0x1050020, which sets the owner's step to 3. Until 25-12-26 our stand-in for the menus sent that last answer at once, so PES went
  through the break in four frames. It is now sent by "continue" (`PressContinue`). The byte `+0x2C`, which "continue" wrote before, means the highlights:
  with it at 1 step 5 leads to the replay (state 0x11) instead of the next period. The menu's button "Highlights" is therefore that byte and then 0x1050020 (INF).
  Tried 25-12-26, after a half with a goal: PES does go to state 0x11, but leaves it after 16 frames and starts the next period, showing nothing and without coming
  back to the break. So the replay is asked for something first, probably by the menus (`MatchHalftimeHighlight`): OPEN, and there is no such button.
- **After the match:** PES waits in the same place with period 10 (`over`); the menus or the rematch leave it.

Not here, or different:

- Buttons without a page of ours are left out: sides, help, replay, camera, highlights. The panel has two of PES's pages, the statistics and
  the course of the match; ratings, attacking areas and ball-winning areas are not here, nor the individual match records (pictures: `pes-re-live-captures.md`).
- The card beside a booked man's name: the film names `cmnIconPenaltyCard`, which was not found in the containers searched (`parts`, `system`, `general`).
- Window, full screen, resolution scale and anti-aliasing: PES sets most of this outside the game, so these rows are ours in PES's list. Never tried in a window on a desktop.
- The music's volume acts on PES's category `DefVol_Menu_Music`.

## 5. The game plan

Has a page of its own: [pes-re-game-plan.md](pes-re-game-plan.md). Pictures and keys of the real one: `pes-re-live-captures.md`.
