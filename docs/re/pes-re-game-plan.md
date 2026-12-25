# PES 2021's game plan: the opening view (25-12-26, WIP)

C: read in the code, the films or the texts of the install. P: seen in pictures of the real screen. INF: concluded. OPEN: not known.
**Nothing here is built or run.** Text numbers are those of `all.str`; where several texts read alike, which one PES's code takes is INF.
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
| the three dots | same film: `pageIcon_0`, `_1`, `_2`, `_none`; `changableFormation_on`, `_off` | the phase shown; off when the formation does not change (INF) | OPEN: the switch |
| formation | `gmPlanPitchFormation`: `formation` | text such as "4-2-1-3"; PES's names of 14 formations stand in the code | OPEN: what counts them out |
| a man's place | `gmPlanPitchFigure`: `player_0` to `_10` | a place of the plan, by phase | OPEN: scale from PES's units to the film |
| portrait | `gmPlanPartsNamePitch`: `playerImage` | the player's picture | OPEN: path |
| name, on the pitch and on the bench | `pitchPlayerName`; `gmPlanPartsNameSub`: `subPlayerName` (cut by `mask_start`, `mask_end`; a long one scrolls, P) | the shown name: `*(*0x143705E10 + 0x50) + 0x35960 + 0x1308`, a side 40 x 0x188, `+0x38` | `coach()` "name" |
| position | `gmPlanPartsPositionPitch`, `gmPlanPartsPositionSub`: `cmnIconPositionGmPlan`, from `parts/cmnIconPositionGmPlan*.bin`, labels `position_GK` to `position_CF` | sheet `+0x28 + 4(3(11 plan + place) + phase)`, 0 to 12; of the bench his own position | "position", the eleven only |
| rating | pitch: `gmPlanPartsIconAbilityNumber`: `abilityNumber`, ground `abilityNumberBg_0` to `_3`; bench: `overall` | his rating at that position | OPEN |
| rank badge | `gmPlanPartsLevelPitch`: `playerLevel`, picture `gmPlanLv_0` | not the captain; the pictures show it on one team only (P) | OPEN |
| captain | `gmPlanPartsCaptain`, moved onto the man | the plan's record `+0x251`, his place in the squad | the line-up list has it before a match; the running match OPEN |
| condition, stamina | `gmPlanPartsConditionPitch`: `iconCondition` (`condition_0` to `_4`), `gauge_bar` | arrow: OPEN, see `pes-re-condition-arrows.md`; stamina: squad man `+0x8D`, percent | "stamina" |
| cards, injury | `gmPlanPartsPenaltyPitch`: `loaderSwf` (`penaltyCard_y1`, `_r1`, `_none`) | the match's record of cards (`pes-re-match-report.md`, 3) | `report()` "events" |
| changes left | `gmPlanSubMember`: `text_0` "Subs.", `text_1` "3/3" | 0x15000F and team `+0x8D`; the number after the stroke is the match's setting (INF) | "changes_left" |
| lines between the bench's rows | `separator_0` to `_12`, `separator_off` | how many there are (INF) | |

A bench has 12 places in the film (`player_0` to `_11`); this install's teams fill them all (P).

**The seven instructions** (`gmPlanSubConcept`), value above, name below. Values are the bytes at sheet `+0x13 + 7 plan` ("styles" in `coach()`):

| byte | clip | name | 0, 1 |
|---|---|---|---|
| 0 | `attackingType` | 0x3D0073 | Counter Attack 0x3D0074, Possession Game 0x3D0056 |
| 1 | `buildUp` | 0x250065 | Long-pass 0x18009E, Short-pass 0x18009D |
| 2 | `attackingArea` | 0x3D0075 | Centre 0xB00FF, Wide 0x3D0076 |
| 3 | `positioning` | 0x250006 | Maintain Formation 0x3D0077, Flexible 0x3D0078 |
| 4 | `defensiveType` | 0x3D007B | Frontline Pressure 0x3D007C, All-out Defence 0x3D004E |
| 5 | `containmentArea` | 0x3D007D | Centre, Wide |
| 6 | `pressuring` | 0x23000CB | Aggressive 0x3D007E, Conservative 0x3D003A |

The order of the bytes is that of the coach's orders (`kStyleWords`); **which of the two words is 0 is INF** and has to be checked against a picture and its memory.

**The symbols** (`gmPlanMainChoiceIconMenu`, label `setNumChoices_5`; a button `iconBtn_N` has the labels `cursorOver`, `cursorOut`; its picture is a label of the clip `icon`):

| button | name under the row | picture |
|---|---|---|
| 0 | 0x100036 "Preset Tactics %d: %s"; whole: 0x230019B, 0x230019C, 0x230019D | `gmPlanIcon_0_0` to `_0_3`, the number of the plan; arrows up and down (`tacticsPlan_on`) turn the plan |
| 1 | 0x100032 "Team Sheet/Edit Position" | OPEN: which of `gmPlanIcon_1` to `_8`, for buttons 1 to 4 |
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

## 4. Next steps

1. Decompile the functions around `0x1409136C7` (rating), `0x140913AB6` (condition), `0x1409137D9` (captain) and the one that places `player_N`; take the address of
   each value from them, and check it in the memory dump of the same screen (`gp_open`, taken with the pictures).
2. Settle the two INF rows above with the same dump: which word is 0, and the bench's positions.
3. Add those fields to `pes::CoachMan`; then the page `godot/match/hud/pes_game_plan.gd` on `pes_menu_page.gd`, first this view, looked at beside PES's picture.
