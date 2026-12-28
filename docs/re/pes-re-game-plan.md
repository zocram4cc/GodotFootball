# PES 2021's game plan: films, texts and values (25-12-26)

C: read in the code, the films or the texts of the install. P: seen in pictures of the real screen. INF: concluded. OPEN: not known.
Ours is in section 5. Text numbers are those of `all.str`; where several texts read alike, which one PES's code takes is INF.
What the whole menu holds: [pes-re-match-report.md](pes-re-match-report.md), 5.

## 1. How the films stand in each other (C, except where marked)

All in `common/menu/general/gamePlan.bin`. Rectangles are the film's own places, in its own units.

| film | stands in | place |
|---|---|---|
| `gmPlanBase` (1920 x 1080) | the stage | clips count from its middle |
| `gmPlanMain` (852 x 1080), once a side | `gmPlanBase`: `homeLocatorMain`, `awayLocatorMain`; `singleLocatorMain` for one side alone (INF) | (-858, -540), (6, -540), (-426, -540) |
| `gmPlanPitchFigure` (480 x 573) | `gmPlanMain`: `locatorUpperPlateGameFieldLeft`; `...Center` on pages without a list (P) | (24, 216); (186, 216) |
| `gmPlanSubMember` (300 x 543) or `gmPlanSubConcept` (300 x 585) | `locatorUpperPlateMemberList` | (528, 224) |
| `gmPlanMainTacticsName` (480 x 573) | over the pitch (INF) | its text 34 above the pitch's top |
| `gmPlanMainChoiceIconMenu` (852 x 168) | `locatorBottomPlate` | (0, 812) |

`gmPlanMain`'s plate has four sizes, by label: `plate_mainFull`, `plate_mainSmall`, `plate_playerDetail`, `plate_help`.
The side one works on has the title, the symbols and the page dots; the other shows only its pitch and bench (P). Beside the first symbol the list gives way to
the seven instructions, beside the other four the bench stands there (P).

## 2. What fills each field

Bases: **sheet** = the side's `registry::TeamAIInfo` `+0x8E08`; **squad** = its `registry::OrderInfo`; both as `apps/pes_match_coach.cpp` reads them. `plan` 0 to 2.

| field | film: clip | value | ours |
|---|---|---|---|
| crest, team's name | `gmPlanMain`: `emblem`, `teamHeadlineText` | the team | there |
| title | `titleHeadlineTextB` (INF: the row above the plate) | the page's name: 0x100025 ">Game Plan" | text only |
| which formation | `gmPlanMainTacticsName`: `tacticsNameText` | 0x110015 "At Kick-off", 0x110016 "When in possession", 0x110017 "When out of possession" | text only |
| the three dots | same film: `pageIcon_0`, `_1`, `_2`, `_none`; `changableFormation_on`, `_off` | the phase shown; off when the formation does not change (INF) | both |
| formation | `gmPlanPitchFormation`: `formation` | counted (`0x14152B200`, written by `0x14150F220`): positions 1 to 3, 4 and 5, 6 to 8, 9 to 12; a middle row without a man is left out | counted here |
| a man's place | `gmPlanPitchFigure`: `player_0` to `_10` | depth 4 to 47 and width 5 to 99 (`0x1434A1560`) fill `..._area` of `gmPlanMain`; the keeper stands on `..._areaGK`. Equal to PES's pictures to the pixel | presets |
| portrait | `gmPlanPartsNamePitch`: `playerImage` | `common/render/symbol/player/<id>.dds` (`0x1427BF390`); the badge of rank is part of that picture | id |
| name, on the pitch and on the bench | `pitchPlayerName`; `gmPlanPartsNameSub`: `subPlayerName` | the shown name: `*(*0x143705E10 + 0x50) + 0x35960 + 0x1308`, a side 40 x 0x188, `+0x38`; a colour stands in the text itself (0x11, `c`, eight digits). Up to 45 wider than its place it is narrowed, else it rolls once: after 1.65 s, 60 a second, five spaces before it comes again (`0x140915D10`, `0x140E48BF0`, `0x140E49BB0`) | "shown_name" |
| position | `gmPlanPartsPositionPitch`, `gmPlanPartsPositionSub`: `cmnIconPositionGmPlan`, from `parts/cmnIconPositionGmPlan*.bin`, labels `position_GK` to `position_CF` | sheet `+0x28 + 4(3(11 plan + place) + phase)`, 0 to 12; of the bench his own position | "position", the eleven only |
| rating | pitch: `overall` of `cmnIconPositionGmPlanPitch`; bench: `overall` | his rating at that position; while a man is held, everybody's at the held man's | "rating" |
| captain | `gmPlanPartsCaptain`, moved onto the man | the plan's record `+0x251`, his place in the squad | there |
| condition, stamina | `gmPlanPartsConditionPitch`: `iconCondition` (`condition_0` to `_4`), `gauge_bar` | stamina: squad man `+0x8D`, percent; the arrow is rolled for each match (`pes-re-condition-arrows.md`), so none is shown before it | there |
| cards, injury | `gmPlanPartsPenaltyPitch`: `loaderSwf` (`penaltyCard_y1`, `_r1`, `_none`) | the match's record of cards (`pes-re-match-report.md`, 3) | `report()` "events" |
| changes left | `gmPlanSubMember`: `text_0` "Subs.", `text_1` "3/3" | 0x15000F and team `+0x8D`; the number after the stroke is the match's setting (INF) | "changes_left" |
| lines between the bench's rows | `separator_0` to `_12`, `separator_off` | how many there are (INF) | |

A bench has 12 places in the film (`player_0` to `_11`); this install's teams fill them all (P).

**The seven instructions** (`gmPlanSubConcept`), value above, name below. Values are the bytes at sheet `+0x13 + 7 plan` ("styles" in `coach()`):

| byte | clip | name | 0, 1 |
|---|---|---|---|
| 0 | `attackingType` | 0x3D0073 | Counter Attack 0x3D0074, Possession Game 0x3D0056 |
| 1 | `buildUp` | 0x250065 | Long-pass 0x18009E, Short-pass 0x18009D |
| 2 | `attackingArea` | 0x3D0075 | Wide 0x3D0076, Centre 0xB00FF |
| 3 | `positioning` | 0x250006 | Maintain Formation 0x3D0077, Flexible 0x3D0078 |
| 4 | `defensiveType` | 0x3D007B | Frontline Pressure 0x3D007C, All-out Defence 0x3D004E |
| 5 | `containmentArea` | 0x3D007D | Centre, Wide |
| 6 | `pressuring` | 0x23000CB | Aggressive 0x3D007E, Conservative 0x3D003A |

Which word is 0 is checked for one picture with its memory (0 1 1 0 0 0 0), and PES numbers its moving pitches the same way: `concept01` to `14` in `gamePlanAnime.bin` are byte 0
with 0 and 1, byte 1 with 0 and 1, and so on.

**The symbols** (`gmPlanMainChoiceIconMenu`, label `setNumChoices_5`; a button `iconBtn_N` has the labels `cursorOver`, `cursorOut`; its picture is a label of the clip `icon`):

| button | name under the row | picture |
|---|---|---|
| 0 | 0x100036 "Preset Tactics %d: %s"; whole: 0x230019B, 0x230019C, 0x230019D | `gmPlanIcon_0_0` to `_0_3`, the number of the plan; arrows up and down (`tacticsPlan_on`) turn the plan |
| 1 | 0x100032 "Team Sheet/Edit Position" | `gmPlanIcon_1`; the next three likewise (P) |
| 2 | 0x100031 "Player Settings" | |
| 3 | 0x320019 "Support Settings" | |
| 4 | 0x3C002F "Data Management" | |

**Foot** (P): Help 0x6C0030, Confirm, Return, Switch Player Icons 0x3E001F, Variant Formation 0x3E0020.

## 3. The code (C)

| what | where |
|---|---|
| takes the film `gmPlanPitchFigure` | near `0x1408F5B93` |
| takes `gmPlanSubConcept`, and fills its values | near `0x1408F87B7`, `0x1408F8941` |
| positions on pitch and bench | near `0x140913566` |
| rating; captain; cards; condition | near `0x1409136C7`; `0x1409137D9`; `0x140913906`; `0x140913AB6` |
| names on the bench | `0x140914C90`, and `0x140915D10` |
| both men under the bench, stamina bar, ability figure | near `0x1409104FD`; `0x140910908`; `0x140910C74` |

"Near": the address where the name is used; those functions have not been decompiled. The menu works on a record of its own, `*0x1436F38A0`, which the owner
fills when it opens (0x1050012) and gives back (0x1050013, then 0x1050015): `docs/ports/pes-port-CoachMode.md`, 3. A page of ours can use the coach's orders for that.

## 4. The pages behind it (C, except where marked)

- **Lists** are `gmPlanMainChoiceSelectorSlider`, four rows in sight, labels `normal`, `selector`, `slider`, `tactics` (with a picture).
- **Instructions:** the moving pitch stands in `...GameFieldLeftAnime`, over `concept00gameField`; its words are `gmPlanSubAnimeHelp`. What a choice means: 0xD20070 + 2 byte + choice for the
  attack, 0xD20079 on for the defence. The dots have the teams' first colours (P). Bars: `sliders01` to `03` support range, `07` to `09` line, `10` to `12` compactness; up to 3 the first,
  up to 7 the second, else the third (`0x140919355`). Table of these films: `0x1434A2288`, three pointers a row.
- **Advanced instructions:** `0x14262D110`, 0x20 bytes each, by PES's number: film, name, two texts, two more words, 1 where the man is one of ours. Number 14 (Tight Marking) is about an opponent.
- **Formations:** names `0x142619960`, positions `0x1429803F0`, places `0x143508980` (`0x141523430`).
- **Areas:** while a man is held the pitch is dark but for the areas of his position: twelve rectangles at `0x1434A1700` (depth from, to, width from, to), a bit each in `0x142619FB8`
  by position (`0x1408ED310`).
- **Info strip** `gmPlanPlayerInfo`: `0x140910490`; the hexagon `0x140910C30`, values `0x141513120`.
- **Support settings:** `0x142624034` on: simple settings, line-up, switching presets, level, changes, offside trap, change of presets.

## 5. Ours

`godot/match/hud/pes_game_plan.gd` keeps a pile of pages, `pes_plan_side.gd` draws one team's half, `pes_plan_symbols.gd` the opening view, `pes_plan_rows.gd` the lists, `pes_plan_men.gd` the
team sheet and choosing a man, `pes_plan_marks.gd` the marks with both sides, `pes_plan_details.gd` a man's four pages, `pes_plan_saves.gd` saved plans,
`pes_plan_tactics.gd` and `pes_plan_settings.gd` what the lists hold; before a match `pes_plan_offer.gd` stands for the match, with the plans `pes_match --plan` gives; `pes_plan_orders.gd` changes our copy of the plan at once and gives PES the
coach's order, which it takes when the match goes on.

What differs from PES's screens, seen side by side:

- PES's help, the tip "Hold Down" and "Go to Simple Settings" are not here.
- PES's icons change in three steps (LT, RT); here `C` changes between two, position with rating and condition with stamina.
- Saved plans lie in Godot's user folder, not in PES's save; they hold the three presets, not the men.
- A mark's lines before a man is chosen, the ground of the four small numbers of page 3 and the order in which the hand begins are INF.
- One help text breaks its line a word later than PES.
- INF: sizes of the bold letters, colours of the hexagon and the stamina bar, the words for how often the computer changes men, the order of the last three defensive instructions.
- V turns through the three formations of a fluid one (PES: right stick), both halves are worked on at any time: the mouse in the one it points at, the first pad at home and the second away; Page Up or Down (a single pad: Back) moves the keys to the other half, which PES does not let one person do.
