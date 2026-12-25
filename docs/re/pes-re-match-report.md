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
  **OPEN:** played from shortly before the half-time whistle, PES passed through the break in four frames, so no page came. The break is `0x141FD08F0` (the owner's state 0x13):
  step 0 starts the scene behind the menu, 1 waits until it is loaded, 2 waits until the owner's `+0x2C` is 1, then 3, 5 and 7 lead on. So the byte was 1 already, or step 2 found
  no scene (`+0x18F40`); which, and since when, is not known (saved states of 23-12 wait). Next: watch that byte from the whistle on.
  Also open: `continue` writes that byte alone. PES's own word 0x1050037 calls `0x1421763B0` with 2 before it does so (`0x141FBF359`); without that a saved state inside the
  break stayed in period 2 (that this is why: INF).
- **After the match:** PES waits in the same place with period 10 (`over`); the menus or the rematch leave it.

Not here, or different:

- Buttons without a page of ours are left out: game plan, sides, help, replay, camera, highlights. The panel has two of PES's pages, the statistics and the course of the match.
- The card beside a booked man's name: the film names `cmnIconPenaltyCard`, which was not found in the containers searched (`parts`, `system`, `general`).
- Window, full screen, resolution scale and anti-aliasing: PES sets most of this outside the game, so these rows are ours in PES's list. Never tried in a window on a desktop.
- The music's volume acts on PES's category `DefVol_Menu_Music`; the menus play no music yet.

## 5. The game plan: what PES's screen holds (C); nothing of it is built

Its opening view, field by field: [pes-re-game-plan.md](pes-re-game-plan.md). Pictures and keys: `pes-re-live-captures.md`.

Films: `general/gamePlan.bin` (47; the page is `gmPlanBase`, with `gmPlanMain` and `gmPlanSubMember` in its places) and `general/gamePlanAnime.bin` (the animated pitch beside an
instruction). Its states, by the names in the code:

- a main menu of five symbols; preset tactics (`TacticsPlan`), formation at kick-off, with and without the ball (`TacticsFormation`, `TacticsSelectFormation`), attacking and
  defensive instructions (`TacticsConcept`), advanced instructions with their value and man (`TacticsTeamTactics*`), copying a preset (`TacticsCopy`);
- player settings: substitution, position (`SelectPositionEdit`, 13 areas), marking (`SelectMark`), takers of set pieces and who joins them (`SelectSetPlay*`), captain;
- support settings (`SupportSetting`, `EasyAutoMemberSetting`), saving and loading (`DataManage*`), the other side's plan (`PitchEnemy`);
- on each man: name, position, ability, condition, stamina, card, injury, captain, level; a page of his own (`gmPlanPlayerDetail*`), the team's spirit.

Pictures of the real screens show how these hang together:

- opening view: both teams side by side, each with pitch (portrait, position, rating, name, condition, captain), bench, changes left, formation and seven instructions, the symbols below;
- presets: formation three times over, attacking (four choices and the support range), defensive (three choices, line and compactness), advanced (two in attack, two in defence),
  marks, fluid formation, copy; player settings: captain, long and short free kick, second taker, both corners, penalty, who joins the attack;
- support settings: simple settings, switching presets, automatic level, changes, offside trap and presets; data: save, load, default.

**Next step:** a page `godot/match/hud/pes_game_plan.gd` on `pes_menu_page.gd` that shows the pitch with the eleven and the bench. `PesMatch.coach()` has the men with position,
stamina and shirt, and the tactics; it lacks each man's place, ability, condition, cards and the captain. The orders of `apps/pes_match_coach.hpp` already change tactics, men and
places. Then a button for it in `CHOICES` of `pes_match_report.gd` and in `BUTTONS` of `pes_match_menu.gd`.
