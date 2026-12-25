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
- Sounds: `0x1414A0610` plays the menu's cues by number (`0x108000B` to `0x1080010` in the list's code). Their names in the sound banks: OPEN.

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

## 6. Orders

`pes_match` takes all of it (`apps/pes_match_teams.hpp`, `kSettingNames`), as options and in `match HOME AWAY [NAME VALUE]...`. Seen in a run of 743 against 757 with
`--stadium 16 --ball 4`: the frame's stadium is 16 and its ball 4 from frame 998 on, both stand in the picture at frame 2,600, and the ball is played.

`pes_match STATE IMAGE --menu` prints what the menus need from PES's memory: teams with kits and own stadium, the stadiums' weather, the settings PES was left with.
