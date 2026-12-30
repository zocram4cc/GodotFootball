# MatchHud: PES's own HUD over its match in Godot (23-12-26)

Tags: C = read in the capture, in the instructions or in the native run; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.

`PesMatch.hud()` hands over what PES's HUD shows (`pes::MatchHud`, the last member of `MatchFrame`); `PesHud` (`src/gdext/pes_hud`) plays PES's
own movies with it; `godot/match/hud/pes_match_hud.gd` is the wiring. Nothing is counted by us and no position is ours.

## 1. Where the values are (C)

PES's 2D screens run inside the match's frame, so their record is always current.

| what | where |
|---|---|
| screens | `*(*0x1436F9B38 + 0x58)` = `match2D::Screen::Manager` S; Time (the scoreboard) at `S+0x1118`, the two NamePlates at `S+0x11A8`, Radar at `S+0x10A0` |
| their record R | `S + 0x1818` (each screen holds it at `+0x38`) |
| scoreboard shown | `R+0x9C` (0x1420F0D60); `R+0x9D` leaves with the short animation |
| score, clock | `R+0x9E`, `+0x9F`; `R+0xA0` float, in 1/60 s of play since the period began, up to its full time |
| past full time | flag `R+0xA4`, its own clock `R+0x11C`; added time announced: flag `R+0x114`, amount `R+0x118` |
| cards | `R+0xB0`, `+0xB1` |
| radar shown | `R+0x00` (short: `+0x01`) |
| name plate of side k | shown when `R+0x4F0+0x3C k` is 1 and `R+0x858+0x44 k`, `+0x859` are 0 (0x1420E7F10); card `R+0x508+0x3C k`; attack level `R+0x57C+0x10 k`; four tactics `R+0x598+0x128 k+0x48 t` |
| the plates' teams | the plates go by the screen: left 0, right 1. Whose man each shows: NamePlate `+0x50`, from 0x1420BD980, which exchanges the teams in periods 2, 3, 6 and 7 (the ends are changed). The record's sides, the names over the men and the radar's rows stay home, away |
| man in control | NamePlate `+0xB0` his shirt number, `+0xB8` his name (`std::string`) |
| short team names | `*0x1436F9B38 + 0x90`, `+0xB0` (`std::string`); the long ones at `+0xD0`, `+0xF0` |
| period | `*(*0x1436F3DC8 + 0x268) + 0x10` -> block; MatchInfo = block + 8; period `+0x1168`. The slot `G+0x270` is bound only while a frame runs |
| kit colours | team data `*(*0x143705E10 + 0x50) + 0x35960`: chosen kit `+0x120+4k`, ten entries of 8 bytes at `+0x138+0x690k+0x5D8` (0x1414C3A80) |
| radar colours | the user's choice (1 to 9) at `*(*0x143705E10 + 0x50) + 0x1300E + k`, table `0x1437065E0` (0x1420BE290) |

`0x1437F965C` is **not** the half, as `pes-re-hud-ui.md` 4.1 had it: it is the scoreboard's licence (0x1420C1FF0 picks the files `game2d<X>.bin`
by it): 1 UCL, 2 England, 3 France, 4 Italy, 5 Spain, 6 Brazil, 7 and 8 EURO, else PES's own. `0x1437F968A` asks for PES's own whatever the licence. It reads 2 in
the captured match, whose period is 1.

## 2. Proof

- The shown time and score of `ShownClockOf` against the ones PES's Time screen holds (`+0x12C`, `+0x130`, `+0x120`, `+0x124`), all 11,558 frames of `pes_match`:
  equal in every frame in which the scoreboard is shown. They differ only where it is hidden and PES's screen no longer updates (the replays).
- The goal of that run goes in at frame 1423: there the radar and both plates leave. PES's scoreboard record takes the new score at **frame 1693**, 5 s later, once
  (0-0 to 0-1, no other change). The scoreboard leaves for the replay at 3057 and is back at 4617, the radar at 4618.
- The clock advances 10 units a frame in play and 0.5 in a stoppage: PES's clock slows down in a dead ball, it does not stand still.

## 3. The files (C)

`common/menu/general/game2d.bin` (plates, radar) and `common/menu/licence/game2d<X>.bin` (scoreboard, banners) are Konami AFP containers, the format of the
public-domain project bemaniutils: `{u32 1, 8, offset, size, ...}` + `TXP2`, big-endian: LZ-packed texture sheets, regions given by the centres of their first and last pixels in half pixels (the radar quarter reads 137 x 83 and is placed as 138 x 84), a movie (`AP2`, version 11)
per screen, the rectangles (`GE2D`). `src/pes/afp` reads them.

- `game2dLayout.bin` and `game2d<X>Layout.bin` hold the **layout**: a movie of 1920 x 1080 in which a rectangle named after each screen marks its place. This closes
  9.3 of `pes-re-hud-ui.md`. Scoreboard (97, 49), plates (100, 886) and (1220, 886), radar (825, 810.1) (the live one; PES can also put it left or right).
- The clips' scripts only stop: on the first frame, on the one before each label and on the last (every `frameN` of the scripts of the movies used is one of these).
- Pictures are drawn at their region's size. Plain rectangles are not painted (alpha 0): they mark the place of a text, a crest or a gauge.
- The radar's half sizes are those of the rectangle `field_xywh` (132 x 78): x = half * place / half length, y = half * place / half width (0x1420D1530).
- `common/menu/licence/licenceTexture<X>.bin` holds pictures the licence's movies share (the big score's plate, waves, cards, logos); EURO's two share one.
- A pack's texture may carry a wrong length in its header; width, height and format decide.

## 4. The font

`common/menu/font/*_fnt.bin` (`WFNT`): 16 grey steps a pixel; a record of 16 bytes a character: its UTF-8 bytes, cell, width, height, left, top above the base line,
advance, offset. The live text nodes (`NodeRectText`, style at `+0x98`, text at `+0xA8`) give scale 0.688 for the scoreboard and 0.5 for the plates, both in font 21.
Its zero is 17.9 wide at 0.688 and 13 at 0.5, which `matchBold` gives at half its size and `match`, `plname`, `pes`, `numMatch` do not (`LPsm` has the same widths:
that it is `matchBold` is INF by its name). Font 0, which the popups use, is `pes`: "4chan Cup Main" is 189 wide, 0.499 of its advances
(`match` 0.491, `matchBold` 0.277). Font 29, the big score's digits: a zero 49 wide, `numMatch` (`numXl` has the same digits).
A character's key is its UTF-8 bytes with the last one lowest. A text wider than its box is narrowed ("PISSTIANO PENALDO": 231.8 into 204).

## 5. OPEN

1. Popups (7): clips PES moves, hides or labels one by one (0x141F8DDE0, 0x141F8D7A0, 0x141F8DB80) are not followed; the statistics screens use them.
   Card, injury, substitution and message boxes are read from the instructions; none came up in the captured match. The card and the substitution
   were drawn from a recording with their labels and texts written in by hand: that shows the movies draw, not that PES raises them.
2. The power gauge under a plate (`gaugeLower`, `R+0x50C`, its kind `+0x510`) is only there for a side a pad plays, which no captured match has. Not drawn.
3. The text's vertical place in its box (centred here), its shadow are INF; the scoreboard's and plates' texts are white in the capture.
4. The height is kept for a window that is not 16:9: the stage keeps its shape in the middle. How PES does it is not decoded.
5. The licence 0 (PES's own scoreboard) takes `game2dPes.bin`; only England's was seen.

## 5a. The plates and the names over the men (C)

Compared with a picture of PES's own HUD between the same two teams: crest, number, name, stamina, attack level, tactics cross, plate in one piece.

- Stamina of the man in control: percent, a byte at `R+0x509+0x3C k` (0x1420E0C90). `model2D::ModelPlate` paints it over the clip `gaugeUpper`: black, and from the left
  the colour of 0x1420E1610: above 16 % palette 0x3E (0, 255, 0), else 0x3B (255, 0, 0); palette `0x1434C08D0`, r g b a.
- Name over the man in control: `model2D::ModelCursorName` (`S+0x1248`). It has a node for each of the men 0 to 11 at `+0xA0` and one
  for each side's cursor at `+0x100` (0x1420DC530); a name is up on a node whose byte `+0x18` is set, and in play it is often the man's
  node, not the side's (reading only `+0x100` lost one side's name). The middle of the name is at node `+0x2C`, in window pixels:
  `R+0xCF4` of those make one of PES's 1920 x 1080 stage (0x1420DC6A0).
  Shown (0x1420DD3E0) when `R+0x4B0+0x20 k` is set, MatchInfo `+0x177F` and `+0x1777` are 0 and the setting `*(*0x143705E10 + 0x50) + 0x13016` is not 1.
  PES draws it into a texture of 256 x 42 (a longer one 512) and shows that at 162 x 26 of 1920 x 1080; a name wider than the node,
  216 times 0.75 (1.5 from 256 pixels up), is narrowed into it (`pes::afp::NameTagRoom`). The dark edge is taken from the picture (INF).
  It is white even for a name whose colour tag makes the plate's gold (PES's frames of two 4cc teams).
- The plate's name keeps PES's colour tag and its whole 61 bytes.
- The triangle over a man in control: `model2D::ModelCursor` (`S+0x1228`), 22 nodes at `+0x98`, up and placed as the names', the colour
  four bytes at node `+0x44`. The picture is `d2_cursor_a`, shown 27 x 0.75 pixels square; PES's frame has it 13 pixels wide, ours too.
- One 4cc match has names in gold and silver on the plates, over the men and in the goal box. Nothing in this match's data carries a colour. OPEN.

## 6. The debug overlay (ours, not PES's)

F3 or `--debug`: `godot/match/hud/pes_debug_overlay.gd`, from `pes::MatchDebug`, which `apps/pes_match_debug.cpp` fills. Its sources, all C:

- match owner `*0x1437F89E0`: state byte `+0x28` (0x10 play, 0x11 replay), step `+0x29`, `match::Replay` `+0x138`.
- replay: state byte `+0x08`; the angle is the byte **`+0x0C`** (0, 1, 2 over a goal's three angles, at frames 2038, 2687 and 3333); `+0x0F` stays 1.
- a scene, the match's `*(*0x1436F3F88 + 0x1E0)` or a replay's own `*(replay + 0x350)`: loading step `+0x1D8` (2 loading, 4 ready, 6 playing). The replay's names its
  file at `+0x2B0`; the match's does not, so the overlay shows the last `.fdc` PES asked for.
- the commit is the one the sources were at when `pes_match` was built, `+` when they were changed since; the library's follows when it is another.

## 7. The popups

They are mirrored, not rebuilt: `apps/pes_match_popups.cpp` reads which of PES's popup screens are up, the labels PES plays in them and what stands in their
texts and crests (`pes::MatchPopups`); `pes_match_popups.gd` keeps `PesHud`'s movies the same. PES's code decides when, how long and with what words.

Mechanics (C):

- The Manager S keeps a pointer for each screen from `S+0x1118` to `S+0x1220`. A screen (`match2D::Screen::Base`): state `+0x08` (0 made, 1 off, 2 coming, 3 on,
  4 going), movie `+0x10` (`menusystem::NodeRoot`, its name at `+0x18`), record R `+0x38`.
- A root and a `NodeDuplicate` hold named children in maps (`std::map<std::string, Node*>`): texts and crests at `+0x110`, duplicates (repeated clips) at `+0x120`.
  Text node: style at `+0x98` (scale `+4`, font `+0x10`, alignment `+0x14`), the text at `*(node+0xA8) + 0x38`,
  its colour at `+0xAC` (r g b a, from palette `0x1434C08D0` by the style's `+0x0C`, 0x140E488E0). Crest: `std::string` at `+0xE8`, a PNG of
  `common/render/symbol/flag`.
- Labels: `play(label, run)`, 0x140E5A870 of a root and 0x140E8FAF0 of a duplicate.
- Place: the screen's function at vtable `+0x48` gives the row of PES's place table (licence `0x143540F80`: 0 pkScore, 2 matchCard, 4 commentary, 5 compeWinner,
  6 score, 7 stats, 8 demoTitle, 9 scoreDemo, 10 player, 11 memberChangeDemo), `+0x50` says whether it is the licence's table. The goal box is in row 7 (0x1420F29A0).

| screen | movie | raised by | seen at (frames of the run of 23-12-26) |
|---|---|---|---|
| `DemoGoalAssist` `S+0x1130` | `game2d_goal` | goal: scorer, his goals today | 1696-2046, 8375-8762 |
| `Title` `S+0x1138` | `game2d_demoTitle` | the start of a scene or replay | 2047-3584, 9530 |
| `DemoScoreVersus` `S+0x1148` | `game2d_scoreDemo` | after a goal's scenes, and at half-time: score, scorers with minutes, competition | 3687-3840; half-time 18271-18943 of a longer run |
| `Event` `S+0x1160` | `game2d_stats` | the queue `R+0x158` (0x24 bytes each, 0x1420E4330): possession and others | 5604-5752 |
| same | `game2d_card` | yellow, second yellow, red (`status_penalty_*`, 0x1420E4440); injury (`info_injured`, 0x1420E49B0) | not in this match |
| same | `game2d_memberChange` | substitution (0x1420E4D90) | not in this match |
| `Message`, `SetplayTactics`, `Strategy`, `TacticsIconPlate` | `game2d_message` ... | a user's calls | made, not raised |

The cup's pack has a `game2d_demoTitle` of its own: PES's word "Replay" lies 1973 pixels above the picture, unseen, and the cup's logo stands at the upper right in
its place (C, the film; seen). So no word shows in its replays.

`Event` waits while the scoreboard is hidden or a scene stands. The big score at a kick-off is taken away by PES 72 frames after the whistle (19148 and 19220 of the longer run), when the ball already rolls.
Added time is the scoreboard's own panel (1; seen from frame 17854 of the longer run, "+1"), offside a line in the world (`ModelOffside`, not drawn).

## 8. The titles before the match, and why the match's UI stood over the entrance (23-12-26)

**What hides the UI (C, instructions).** The Manager's update 0x1420C5330 computes scoreboard, radar and plates anew each frame. With play state `MI+0x116C` 0 or 2 it
takes the path that hides them; a state pushed into the entrance from the middle of a half keeps 1 ("in play"), so PES's own code shows them. Our reader is right, the
state is wrong. MatchInfo at `0x297D4608` is a copy of a copy (`0x297D6980`); the first one lies at `0x329CFD98` (INF the director's), so the word to set is `0x329D0F04`.
That setting has not been seen to work yet: the only run with it ended at frame 30.

**The titles (C).** 0x1420C4D10 turns the scene's title number (`D+0x44`) into the request `S+0x18DC` (on), `+0x18E0` (kind), `+0x18E4` (side):

| number | kind | screen | in the entrance pushed into seq28042 |
|---|---|---|---|
| 1 | 1 | match card, `DemoMatchCard` `S+0x1110` | frames 306 to 517 |
| 2 | 2 | commentators, `DemoCommentary` `S+0x1108`; only with the setting `+0x1301C` | not asked for |
| 3 | 3 | line-up, `DemoMemberFormation` `S+0x1218` (side 0) | 4347 to 4995 |
| 4 | 5 | line-up, `S+0x1220` (side 1) | 5107 to 5755 |

- The four screens are made once a match (0x1420C1BD0) when the byte `S+0x10C4` is 1, and destroyed with their files after the entrance (0x1420C1C70). A state from the
  middle of a match has neither. Set the byte and PES makes them again; without the files their movies stay empty.
- Files: `common/menu/general/game2dEnter.bin` (path at 0x142BD58F8) and `common/menu/licence/game2d<X>Enter.bin` (England 0x142BD4FA8). 0x140E31330(path) asks for a
  file and says when it is ready; the update has to call it every frame until then.
- `start.txt` has a line for that: `call FIRST LAST FUNCTION RCX`. The start used, beside the lines of the captured state (addresses of seq28042):
  `call 1 29 140e31330 142bd58f8`, `call 1 29 140e31330 142bd4fa8`, `at 30 3219c78 e`, `at 30 3219d44 0`, `at 30 2017ebe4 83000001`, `at 30 329d0f04 0`,
  `at 6359 329d0f04 1` (6359: the entrance's end in that run).

**A match PES loads itself** (`OpeningWhistle`) needs none of these lines: its Manager is new, `MI+0x116C` is 0, and `game2d_matchCard` comes up by itself (seen in the log of
its first pictures: "PES shows game2d_matchCard, which the HUD's files do not place"). The titles go to Godot as the other popups do (section 7).

- `game2d<X>Enter.bin` holds three movies: `game2d_matchCard`, `game2d_commentary`, `game2d_memberFormation`. Their
  places are in `game2d<X>Layout.bin`. EURO 2 uses EURO's.
- Match card: `emblem_home`, `emblem_away`, `emblemCompe`, `teamName_home`, `teamName_away`, `matchInfo`, `stadiumName`, `banner`. Labels `show`, `on`, `hide`.
- Line-up, filled by 0x1420D9A90 and 0x1420D9330: `teamName`, `emblem`, `member_sub_item`, `formation_item`, `formation_value`, `manager_item`, `manager_value`; twelve
  substitutes `c_member_N` (`playerName_name_str`); eleven men `c_formation_N` (number, name, `playerImage`). The label of `p_formation` (`formation_4321` ...) places the men
  (INF: no call in the two functions moves a clip). `status_yellow_N` and `status_none` are each man's cards.
- `playerImage` is a `NodeRectPlayerImage` (0x1427BFFB8), set by 0x140E6C600 to `common/render/symbol/player/<number>.dds`.

**Where the texts hang (C, a state saved at frame 500).** The scoreboard, the match card and the line-up keep everything in one `NodeWindow` ("window", type 0x1427B6490) among the
root's direct children, the vector at root `+0x170` (0x140E8DE20 looks a name up in it). It has the maps of a root at the same places and plays its labels by 0x140E508C0. The
reader steps through it. In the line-up's window lie two `NodePage` (0x1427B8D60, play 0x140E534E0), `p_formation` and `p_member_sub`, and in those a `NodeChoice` (0x1427CB508,
play 0x140E8E920) for each man, with his texts in its own map at `+0x110`. All of them keep their containers in the vector at `+0x170`. A picture's request lies at node `+0x140`, its path at `+0x168` (0x140E5D130, 0x140E5B510): `NodeRectPlayerImage`, `NodeRectEmblemCompe` (a name in
`common/render/symbol/emblemLc`). `NodeRectLoaderTex` (0x1427C2AF8, the `banner`) is another kind: 0xC8 bytes (0xD0 on the heap), its picture goes straight to the renderer's movie
(0x140E90650, `main/texture/textureArea`) and the node keeps no path. Read at `+0x168` like the others it gave whatever lay behind it, and stopped the program
in the third match of a run (a string of a null pointer). The pictures of banners are not in the frame: OPEN, and no run called 0x140E90650 so far.

**The UI's switch (C, a run of 22,637 frames).** 0x1420C5487 reads `MI+0x116C`: 0 or 2 goes to 0x1420C5538, which clears the flags for what is shown. In a match PES loads itself
`MI+0x116C` is 0 from the first frame sent (151) to 6470 and nothing of the match's UI is shown before 6642 (the names over the men), 6726 (scoreboard, plates) and 6727 (radar).
The last kept picture of the walk-out stands from 6464 to 6562.

| frames | screen |
|---|---|
| 414 to 635 | `game2d_matchCard` |
| 4455 to 5026, 5215 to 5786 | `game2d_memberFormation`, one side after the other |
| 6571 to 6724 | `game2d_scoreDemo` |

The commentators' screen was not asked for.

A man of the line-up comes in by his clip's label `_uniform_show`, which PES never plays (seen: `status_none` and `uniformPattern_0` alone), so the clip runs on from its first
frame (INF; its scripts are not parsed). The pack `4cc_12_competition.cpk`, whose `game2dEnglandEnter.bin` replaces PES's, moves the men by (402, 97) in those very frames, onto
the half pitch painted in its plate; it also hides the crest, the formation's name and the players' pictures off the screen.



**The shirts' colours (C, from a run).** 0x1420D9700 calls the movie's own function `setColor(i, r, g, b)` for the kit's two colours (0x1414C3A80, each 0
to 1), 0x1420D9890 `setColorGk` for the keeper's; in the captured match 27/27/27 and 187/186/255, keeper 132/40/49 and 165/134/99. The movie takes the
calls (0x141F8B050 returns 0). A man in the movie is one picture, `playerPlate`, in PES's own file as in the pack's, with no part named for a colour. PES
also plays `uniformPattern_0` on each man, a label this movie does not have. So PES
does not colour these shirts (C): run twice from one state, once with 0.3456 in place of every number handed to the two functions, all of PES's memory is
the same bit for bit, right after the call and 15 frames later, and the movie's own state is part of it. We draw them as the picture they are.

**Pictures by path.** The competition's crest (`NodeRectEmblemCompe`) keeps its name at `+0xE8` once loaded, as a team's crest does; `+0x168` holds it only
while it loads. The captured pack shows none of it: it scales the clip to 0 and has the cup's logo in its plate (PES's own card: 1.17). The `banner` has
no path in PES in this match either.

## 9. The page while a match loads (27-12-26)

`menusystem`'s page (constructor 0x140E4A290, set-up 0x140E4AB10) draws `common/menu/system/loadingBg.bin`: "Game Tips", a tip's headline and its text. The tips are the table
at 0x1434C2590, 253 entries of condition, headline and text; the texts are the install's own, so a pack's tips come by themselves. An entry whose text is "NoString" is left out.
Behind it stands the menus' background (`systemBgTexture.bin` with a picture of `systemBg_tex`), and `cmnLoadingSet` of `firstBind.bin` turns at the foot.

Seen in PES on 27-12-26 with the 4cc pack, a picture every 0.6 s: the window comes over the menu's background, the page goes into black, the stadium comes out of black.
`pes_loading_page.gd` does the same, and `pes_match.gd` dresses the men behind it. INF: the headline's scale, 0.6, and the black's 0.5 s, both by those pictures.
OPEN: the conditions of the tips are not looked at, any written tip may come; the stadium is still built in one piece, so the ball stands still meanwhile.
