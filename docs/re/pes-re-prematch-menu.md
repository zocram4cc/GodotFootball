# PES 2021's menus before a match (25-12-26)

Tags: C = read in the instructions, in the install's files or seen in a run; INF = inferred; OPEN. PES's own pictures: frames of a running PES 2021 of an
earlier session (1280 x 720) of the team select at the league step, the match menu, the match settings, the stadium settings and the strips.

## 1. The way through (C from the films and pictures, the order of the first two screens INF)

Team select (league, then team, for each side) > match menu (`Strip`, `Stadium`, `Kick Off`, game plan, match settings, camera, ...) > one page for each of them
and back > kick-off.

| screen | film (`common/menu/`) | code |
|---|---|---|
| background | `system/systemBgAnime.bin`, pictures `system/systemBgAnime_0_tex.bin` | labels `bg_wait`, `systemBg_0` to `_3` |
| team select | `general/teamSelectMatch.bin`: two places, `teamSelect_home`, `teamSelect_away` | `0x140C9EE00`; exhibition `0x140AEADE0` |
| the list in each | `parts/cmnTeamSelect.bin` | `0x140C92EE0`, filled by `0x140C95420` |
| match menu | `general/matchMenu.bin` | `0x140AA4480` |
| match settings | `general/matchMenuSettingList.bin` | `0x140AD55E0`, rows `0x140AD5960`, written `0x140AD6270` |
| stadium settings | `general/matchMenuStadium.bin` | `0x140AB7CC0`, rows `0x140AB8500` |
| strips | `general/matchMenuUniform.bin` | `0x140AAADA0` |
| background of the match menu and its pages | `system/systemBgTexture.bin` with `system/systemBg_tex/systemBgMlFavoritePlayers.bin` (by PES's pictures) | |
| the way from page to page | `cmnFrameAnime` in `system/cmnPartsComposite.bin`: `frameIn`, `frameOut` (from the right, to the left), `returnIn`, `returnOut` | |
| the pad's buttons at the foot | `cmnFooter`, there too; the buttons are letters of `font/ext_fnt.bin` | |

## 2. How the films work (C)

Unlike the HUD's, these films are layouts: empty rectangles by name, which PES fills with other films, texts and pictures.

- **Plates** are films of 100 x 100 stretched to the rectangle (`system/cmnPlate.bin`); PES numbers them `0x2B` to `0x3D` (table `0x1427D0680`): `0x2B` ChoiceArea,
  `0x30` ChoiceLine, `0x34` HelpBox, `0x37` HeadlineList, `0x3B` ListHeader. Which plate stands in which rectangle was not read in the code: the ones used agree with
  PES's pictures (INF).
- `system/cmnPartsPrimitive.bin`: `cmnHeadline` (a page's title), `cmnSelector` (a row's value between two arrows, `cmnArrowH`).
- **Masks**: what lies between `mask_start_N` and `mask_end_N` is cut to the first one's rectangle.
- **Recolouring**: multiplied by nothing, plus a colour. The background is (29, 15, 74) this way, a chosen row's icon (0, 169, 139).
- **The list** has nine places: `listItem_large`, four above, four below; the outermost only show while it turns. It is filled anew first, then `scroll_up` (to the
  next entry) or `scroll_down` runs from 63 pixels beside its place and comes to rest in four frames. Rows change between `_color_0` and `_color_1`. Choosing a team
  plays `state_select_to_ready`: the others fade in 10 frames, the open entry moves up, the bar `ready` comes below it. The list does not go round (picture).
- Fonts: rows font 0 (`pes`) at scale 1, headlines and the open entry `matchBold` at scale 1 (widths in PES's pictures against the fonts' advances). Colours:
  near black, white, the chosen one's teal (measured (0, 168, 139)).
- `ext_fnt.bin` is a font of 32 bits a pixel: 139 pictures (pad buttons, condition arrows) as the characters U+E000 on, which the texts of `all.str` use.
- **Gauges**: a bar is as wide as its value lies between the rectangles `gauge_min` and `gauge_max`; the stars are a clip held at the value's part of its time.
- Sounds (C): `0x140E51290` asks for one by its row in the 172 names from `0x1427B6660` on (16 bytes apart: name, whether it may join others), waves in
  `menu/acb/SE_System.acb` and `SE_Mode.acb`. The pad (`0x140E3C810`): `SE_SYS_DECIDE`, `_CANCEL`, `_ERROR`, `_PAGE_CHANGE` for L1 and R1, `_L2R2`, `_L3R3`; a value
  changed `SE_SYS_VALUE_CHANGE` (`0x140E3EAA0`); the kick-off `SE_DECIDE_KICKOFF` (`0x140DD5E72`); another formation in the game plan `SE_SYS_CHANGE_FORMATION`
  (`0x14090F960`). What `0x1414A0610` hands on (`0x108000B` ...) are key presses, not sounds.
- Songs: `common/sound/menu/playlist/Playlist.xml`, list `Menu`, 25 cues of the bank `BGM_P2P`, each with the pause after it. Ours begins with any and keeps the order (INF).

## 3. The lists (C)

| list | file | record |
|---|---|---|
| texts | `<language>/string/all.str` | sections `{place, bytes, name}`; a section: count, **its number**, then `{id, u16 bytes, u16 letters, place}`. The code calls a text by `section << 16 \| id` (`0x141497DD0`) |
| teams of a league | `common/etc/pesdb/CompetitionEntry.bin` | 12 bytes: team u32, u32, competition u8 at +8, place u8 at +9 |
| leagues | `CompetitionRegulation.bin` | 2,352 bytes: competition u8 at +8; at +10 0xFF for the competition, else the number of its phase; names in 19 languages from +20, English at +480 |
| balls | `Ball.bin` | 140 bytes: number, place, name; picture `common/render/thumbnail/ball/ball_NNN.dds`, a random one's `ball_randam.dds` |
| stadiums | `Stadium.bin`, order in `StadiumOrder.bin` `{u16, u16 stadium, u32 place}` | 392 bytes: number at +4, name at +8; picture `thumbnail/stadium/stNNN.dds`, `st_random.dds`, `st_home.dds` |
| kits | the team's record in PES's memory +0x5D8 | ten times 8 bytes: number above 4 bits (low bits 1: empty), bit 0 of the next one the keeper's, two colours |

Leagues, their order and emblems were checked against PES's own picture of the team select. PES's last entry there, "User Data" (teams a user imported), is not in
these files: OPEN, not offered.

## 4. Match settings (C)

Nine rows, texts at `0x14267A658`, number of choices at `0x14267A6A8`, help texts at `0x14267A680`:

| row | choices | in the match's record T (`*(D+0x50) + 0x35960`) |
|---|---|---|
| match level | 6; the seventh, Legend, once it is reached | `+0x18` |
| match time | 5 to 15, 20, 25, 30 minutes (`0x14267A5E0`) | `+0x1C` |
| extra time, PK | off, on | `+0x2C`, `+0x2F` |
| substitutions | 0, 1, 2, 3, 3 and one in extra time, 4, 5, 6 (`0x14267A618`, `0x14267A638`) | `+0x31`, `+0x32` |
| condition home, away | five arrows from the worst to the best, or each man's own at random (5) (`0x141526F70`) | `+0x130 + 4 s` |
| injuries | off, on | `+0x1D` |
| ball | the competition's balls, a random one | `+0x36`, u16 |

**Kick-off side: PES has no such setting** (C). The table of the rows ends after these nine, the picture of the running game shows the nine, and `all.str` has no
text for it. In a match of the normal kind (the byte `+0x1775` of the match info is 0) the home side always kicks off first: `0x14050C490` leaves the side at 0 (`0x14050C540`,
`xor edx, edx`) and hands it to the routine that stops play (`0x14050E770`) with the reason "match begins" (the call at `0x14050CBA2`). Ours does the same, as it runs that code.

The setters of injuries and ball run obfuscated code; the getters beside them (`0x1414C1980`, `0x1414C0AB0`) are plain. The owner makes the ball's number good in its
state 8 (`0x141FBA4FD`: 1,000 and above become the default ball) and keeps it at owner `+0x18EB8`.

## 5. Stadium settings (C)

| row | choices | T | environment (T `+0x70`, made by `0x140C4F0F0`) |
|---|---|---|---|
| stadium | the list, a random one (0xFFFE), the home team's own (0xFFFD; its record `+0x294`) | `+0x34` | `+0` |
| time | day, night, random (`0x142671800`) | `+0x38` | `+4` |
| season/weather, one row | ten pairs at `0x1434ABD90` {season, weather, how much it rains, two texts} | `+0x44`, `+0x3C`, `+0x40` | `+0xC` season (0 summer, 1 winter), `+8` weather (0 fine, 1 rain, 2 snow) |
| grass | long, normal, short, random (`0x142671810`) | `+0x48` | `+0x74` |
| pitch | dry, normal, wet, random (`0x142671820`) | `+0x4C` | `+0x78` |

This closes two points of `docs/ports/pes-port-AnyTeams.md` 5: `+0xC` is the season, and weather 2 is snow.

What is left to chance is settled in `0x140C4F840`: time, season, grass and pitch evenly; the weather is fine in 70 of 100 cases, else rain, in winter snow half the
time. Snow needs winter and a stadium that has it (its record in memory `+0xC2`; rain `+0xC1`), else it rains. The heaviest rain leaves the pitch wet. Stadium 80 is
always played in at night. An unknown stadium becomes 29.

In the install at hand no stadium has snow, so PES does not offer it there.

`night` picks a span of the stadium's light (`docs/re/pes-re-lighting.md` 2.3), by season. Many a stadium's summer night span keeps the sun on and only opens the exposure (43 of the
59 rigs of the install at hand); its winter night span puts the sun out.

The column of five pictures beside the stadium's (`0x140ABA5D0`) is random, sun, cloud with rain, rain, snow: `_over` for the chosen one, `_inactive` for what the stadium
does not have.

## 6. The two men (C)

Beside the match menu and on the strips page stands a man of each side in the chosen strip.

- **Who** (`0x140C542A0`): one of the ten outfield men of the line-up, by chance, weighed by a rating of 0 to 7 (weights at `0x142710248`). His model is height / 180 of its
  size; the height is the byte `+0x14D` behind his number in the record, over 100 cm.
- **How he stands**: a motion of `common/demo/anime/FoxAnim/Interface/`, by number from the names at `0x143528F80` (five a motion: body, eyes, face, hands). Match menu
  (`0x140C54640`): `match_home06` to `11` (numbers 30 to 35), `match_away06` to `11` (24 to 29), by chance; strips (`0x140C54AA0`): `uniselect_home_02`, `uniselect_away_02`.
- **The camera**: rows of 36 bytes from `0x142C6D5C0` (`0x1423E3A90`; read by `0x1423E1A50`): kind, angle in degrees, whether it goes with the man's height, eye, what it looks at.
  Rows 2 to 7 and 8 to 13 for the poses above, 18 and 19 for the strips. The angle lies across a picture of 16:9 whatever the man's own picture is (`0x1423E1D70`), which is
  1.2778 (match menu, `0x14271026C`) or 0.5056 (strips, `0x142710268`) times as wide as high. Eye and target are raised by the man's height less 180 cm (`0x140DDDF35`). PES's
  picture and ours then lie on each other for the same strip and pose.
- **The light**: `Asset/model/light/#Win/MatchMenu.fpkd` beside the match menu, `Default.fpkd` on the strips page (numbers 3 and 0 at `0x142710090`, names `0x141ED3130`); lamps, no
  sun, no sky, no hours; the exposure is fixed at -7.1 EV (`0x1423E1DB6`). The lamps
  point at the man's chest when their local -Y is turned by their own rotation. That held for the stadiums' floodlights too, which ours had turned the wrong way round.

## 7. A team's strength (C)

The team select shows it at the team step (`0x140C96B10`): FW, MF, DF (`0x141513E80`, `0x141513CC0`, `0x1415089E0`) and stars (`0x141519780`, `0x140EA1A10`).

- The men count by position: 1 to 3 defence, 4 to 8 midfield, 9 to 12 attack, 0 the keepers (`0x141513880`). Each has his overall rating (`0x1414E2120`, 13).
- Attack and midfield: the mean of the best man and of the best 3 or 6. Defence: a quarter each of the best keeper, the best two keepers, the best 5 defenders, the best one.
  Then (it, at least 50, at most 100, less 20) x 1.2857.
- Stars: one, and a half for each of eight steps (65, 69, 72, 74, 76, 79, 81, 86) the team's rating reaches, five at most.

## 8. The match menu's buttons and line-ups (C)

**Buttons**: a table from `0x1434AB280`, 0x48 bytes a button, the text number first (filled at `0x1401C35C6`): strips, stadium, kick off, game plan, match
settings, camera (`0xC0091`), system settings (`0x3A200E8`). They are text only: the film's button has a plate and `itemName`, no icon. Five stand whole on
the screen, in `c_button_2` to `6` of the film's nine. Keys past them slide the row by one, `scroll_left` or `scroll_right` (`0x140EA5BAA`, `0x140EA5C8A`); it
does not go round, and nothing stands before the first button or behind the last (`0x140EA5D50`). The camera button opens the pause's Camera Settings.

**Line-ups** (`0x140AA9960`): the eleven sorted by position (the formation's record `+0x40`), "(GK)" behind the keeper, "(C)" behind the captain. PES calls
`qsort` (`0x1425306F8`, ucrtbase's) over the eleven places with the comparer `0x140AA5FD0` (the difference of the positions). That sort keeps no order among
two of one position, so ours takes its steps (`apps/pes_match_qsort.hpp`, also what the match program answers PES's own calls of `qsort` with).

Checked (30-12-26): PES's comparer under the ucrtbase of Wine, Proton 8.0 and Proton Experimental gives our order for all 212 line-ups tried (210 of the
install, 2 of the owner's team files), and for 200,000 random arrays of 1 to 40. The two line-ups in the picture of the running game (/w/ and /p/) stand in
the same order in ours. Microsoft's own ucrtbase was not tried.

## 9. Orders

`pes_match` takes all of it (`apps/pes_match_teams.hpp`, `kSettingNames`), as options and in `match HOME AWAY [NAME VALUE]...`. Seen in a run of 743 against 757 with
`--stadium 16 --ball 4`: the frame's stadium is 16 and its ball 4 from frame 998 on, both stand in the picture at frame 2,600, and the ball is played.

`pes_match STATE IMAGE --menu` prints what the menus need from PES's memory: teams with kits, own stadium and strength, their line-ups, the stadiums' weather, the settings PES was
left with.

## 10. Ours

`godot/match/hud/pes_menu_page.gd` (films, keys and mouse of any of PES's pages), `pes_match_menu.gd` (these pages), `pes_match_choice.gd` (what there is to choose, the order), `pes_menu_models.gd` (the two men), `src/gdext/pes_menu.*`
(films in films), `src/pes/match_lists.*` (the install's lists and texts). Films, pictures, fonts, texts, lists, sounds, cameras and light come from the user's install and
image when it runs.

It opens when the start state holds no match, with `F2` over a running one, and when a match and its replays are over (the owner's state 0x13, step 2, period 10: the frame's
`over`). Where it differs from PES's:

- No user data, no Live Update.
- In PES's picture a small round icon of a man in a suit stands beside each crest; ours has none.
- The start of the match menu on `Kick Off`, and the help text's margin and line height, are PES 2017's: no picture of 2021 shows them.
- PES's pad buttons stand at the foot although keys and mouse work it (Enter, Escape, R); a click on them works too.
- Real cloth and skin are about half as bright as in PES's picture and have a grey sheen PES's lack (OPEN); drawn men match it. Each of the ten is as likely. Fingers rest.
