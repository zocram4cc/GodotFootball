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

## 3b. A man's record (C, 26-12-26)

"Individual Match Records" is film `general/resultPlayerStats.bin`; the panel's "Player Ratings" is `pauseMenu_playerStats` (rows `0x1404ECA50`, a place for each
side by turns). Both take the side's list `0x1404EAD30` builds: at most 17 men who have been on (byte `+0x18EC` of his record, 0xFF: never), those who began by
position, then those who came on by their minute (`0x1404EACC0`).

His record is the man's block of `registry::EventInfo` (side every `0x59650`, man every `0x2134` from `+0x64D8`). The page's rows, `0x1404DCA70`: goals (kind
0), penalties and free kicks scored (3, 2), assists (4), shots and those on target (6, 0x11), passes (0x16, 0x17), crosses (0x1E), fouls and offsides (0x37,
0x38), free kicks (0x3D), corners (0x3F), interceptions (0x4E), minutes (`+0x18ED` less `+0x18EC`), touches (0x43), distance dribbled (`+0x1B90`), average speed
(`+0x1B6C`), tackles won (0x31, 0x32), clearances (0x36); a keeper (`+0x18FC`) has shots faced (0x83, 0x84) and saves (0x85), others a dash.

- **Rating:** float `+0x1934`, position `+0x18F8`. PES keeps it all through the match and shows it only when the match is over (period 10), "-" before.
- **Man of the match** (the star): the key of 8 bytes at record `+0x108DA4`, found among the side's squad records' keys at `+0x30` (`0x140A3AE50`).
- **Play area:** 14 rows by 10, counts from `+0x1938` with their total 0x230 further; the display's top row is the data's last. A cell's share takes the first of
  the five steps `0x1425B69E0` it does not pass (`0x1404DC690`), labels `playDistance_1` to `_5`: the film's yellow (`ffff00bf`, in the shape's own colour) at
  the step's alpha.
- A film's own shapes carry a fill colour in their `GE2D` draw command; most are clear. A placement with a clip depth is a mask and is not painted. PES's
  program hides some of the filled ones (a `fullHDChecker` in the settings' list, the game plan's twelve area panels), so ours paints them only for the
  records' film (`PesMenu.paint_shapes`).
- **SEEN:** ours beside PES's pictures at half-time and after the match (`gf-pes-screens/half_records*`, `full_records`, `full_menu`), one minute match /vt/ against
  /k/: the rows, the order of the men, the star and the yellow of the goal area agree in kind; the matches are not the same one. INF: the plates of the page.

## 3c. The areas (C, 26-12-26)

The panel's pages, in PES's order: pause: statistics, ball winning, attacking; full time: ratings, ball winning, attacking, events (its pictures `p_tab*`,
`full_tab*`). INF: half-time's are statistics, ball winning, attacking, events.

- **Attacking areas** (`pauseMenu_attackingArea`, `0x1404EE590`, `0x1404EE490`): a side's block (`+0x59650` a side) `+0xAE8`, five grids of 14 rows by 10
  words, one `0x11A0` after the other (`0x1408C9770` sums them). `0x1408C8980` counts the low half of each word of the five rows next to the other goal: columns
  0 to 2 left, 3 to 6 centre, 7 to 9 right. `0x1408C85A0` cuts the shares to whole percent and gives the points missing from 100 to the largest
  remainders. The largest number has the label `percentText_normal`, the others `percentText_weak`; text `0x2320027` "%d％".
- **Ball winning areas** (`pauseMenu_ballWinning`, `0x1404EECE0`): at `+0x6308` of the side a ring: how many, the next slot, 32 floats along the pitch
  and 32 across (`0x1408CB2E0`). A win stands at x = across, y = 1 - along of the pitch's box (`0x1404EEE50`), marked with `pauseMenu_plot` at its own 30 x 30.
- **SEEN:** ours beside `p_tab1`, `p_tab2`, `full_tab1`, `full_tab2` (/vt/ against /k/, three minutes, other matches than PES's): the boxes, the thirds, the
  stronger letters and the marks' size are PES's. Read back from the running match: the dots and shares change as the match goes.

## 4. Ours

`src/pes/match_report.*` reads the record, `MatchFrame::report` carries it, `PesMatch.report()` hands it to `godot/match/hud/pes_match_report.gd` (the screens).
`pes_menu_page.gd` holds what all of PES's pages share, `pes_setting_list.gd` is PES's list of settings, `pes_system_settings.gd` says what is in it and what a change does.

- **The pause's buttons**, in PES's order (a picture of the running game): Select Sides, Help, Game Plan, Replay, Camera Settings, System Settings. Game
  Plan is chosen first. The icons stand in a table at `0x1425BA520`. Here Select Sides is the page of the menus before a match, over the pitch, and Camera
  Settings a page of the system settings. Replay is PES's own replay of the play so far ([pes-re-match-replay.md](pes-re-match-replay.md)). Missing: Help
  (PES's command list, for steering a man). Top Menu stands last.
- **Compared with pictures of PES** (29-12-26): the pause's and the half-time's panels have the same places, sizes, rows and texts. The competition's emblem
  on the half-time statistics was not seen here, as the match tried had no competition.
- **Pause:** Godot stops asking for frames, so PES's match, clock and sound stand still.
- **Half-time:** the program waits in PES's own break. The order `breaks wait` makes it wait for `continue`; without it a break ends by itself after 600 logic frames, so
  `--one-match` and runs nobody watches go on as before. The game always gives it, except while it records a film.
  PES's own order (`0x141FBF060`, the owner's messages): 0x105001C "a period is over", the menus answer 0x105001E; 0x105001F "ready", and only when the menu
  is closed do they answer 0x1050020, which sets the owner's step to 3. Until 25-12-26 our stand-in for the menus sent that last answer at once, so PES went
  through the break in four frames. It is now sent by "continue" (`PressContinue`).
- **Highlights** (C, 26-12-26, state after a half and after full time): the break menu's button (`0x1404D1E36`, "match_highlight") sends the owner **0x1050037**.
  That makes the replay's kind (byte `+0x2D`) 2 and sets the byte `+0x2C`; the owner goes to its replay (state 0x11), shows PES's clips with PES's own caption
  ("Match Highlights", minute, scorer), and, after the last one, starts again with the first: unattended it does not end (6000 frames watched). The byte `+0x2C`
  (read by `0x141FDB520`) ends things: 1 the clip that plays ("Next"), 6 all of them ("Return", which is what PES's replay's own return writes at `0x141FDAAAF`).
  Then PES is back at the same break, and its menu shows the panel, not the statistics. After a half with nothing to show (no shot) it is back by itself after
  57 frames. The earlier try (25-12-26) wrote only the byte and 0x1050020, so the kind
  stayed 1 and the replay left after 16 frames. Orders: `highlights`, `highlights next`, `highlights end`. In the scene the break panel has the button, and while
  they play only "Return" (Escape) and "Next" (Enter) stand at the foot.
- **After the match:** PES waits in the same place with period 10 (`over`); the menus or the rematch leave it.

Not here, or different:

- Help has no page of ours, so its button is left out.
- **The highlights' music** (C for the files, seen 26-12-26): PES's `Playlist.xml` has a list `Highlight` beside `Menu`, with `OffsetStart`: each song begins at its
  `Offset`. The bar with title and artist is the film `cmnBgmBar` of `system/cmnPartsHud.bin`; it flies in, stays 2,416 ms and leaves (`0x140E7E9D0`). Ours keeps
  the list's order from any song on (INF: PES's order is not read). Seen at half time (/vrpg/ against VGL 23, seed 917242457, two shots): the clips, their captions,
  the bar as in PES's picture, and back to the panel.
- The card beside a booked man's name: the film names `cmnIconPenaltyCard`, which was not found in the containers searched (`parts`, `system`, `general`).
- Window, full screen, resolution scale and anti-aliasing: PES sets most of this outside the game, so these rows are ours in PES's list. Never tried in a window on a desktop.
- The music's volume acts on PES's category `DefVol_Menu_Music`.

## 5. The game plan

Has a page of its own: [pes-re-game-plan.md](pes-re-game-plan.md). Pictures and keys of the real one: `pes-re-live-captures.md`.
