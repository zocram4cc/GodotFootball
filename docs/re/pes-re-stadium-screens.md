# The stadium's big screens

What PES shows on a stadium's screens, and when, as read in its program and its files (29-12-26).

## The short answer

- A screen shows one of three things: nothing (black), the live picture of the match, or a picture PES puts together from the two crests and the score.
  There is no clock, no team name and no advertising on it: the stadium's template has no place for them.
- In play, the large screens show crests and score on one picture, and the long thin ones the same in their own layout.
- A goal changes the number on the screens at once, before the scoreboard on the player's screen does. PES shows at most 99.
- PES numbers its camera views, and the number decides what the screens show: at the walk-in the large ones show the live picture, and at some other views
  the screens show the crests alone (table below).

## The files (OBS)

Each stadium with screens ships three things:

- `Asset/model/bg/stNNN/tv/#Win/tv_stNNN.fpkd` and `.fpk`: the screens as flat quads with the materials `tv_large_c` and `tv_small_c`, and a
  `StadiumTexture` entity that binds a material of a model to a texture alias, `textureAlias` = `TV_BOX00`, `TV_BOX01` (large) or `TV_LINE00`,
  `TV_LINE01` (long), for the parameters `Base_Tex_SRGB_1` and `_2`;
- `common/bg/model/bg/tv/stNNN/tv_condition.xml`: the name of the template;
- `Asset/model/bg/stNNN/tv/tv_template_stNNN_basic.json`: the pictures as quads of textures (backgrounds, a 4 x 4 atlas of digits with an empty last
  cell, a score bar) and two places for the crests (`"texture": -1`), under six names.

In this install 21 stadiums have screens: 19 bind `TV_BOX00`, stadiums 15, 47, 62 and 65 bind `TV_LINE00` (15 and 47 no large one), and `TV_BOX01` is
bound by stadium 80 alone. The other stadiums' screen packs are empty 48-byte ones here, or missing, so there is nothing to draw on.

`docs/re/pes-re-live-session.md` 1 is about the monitor on a player's face model, not these screens.

## From the match to a screen (OBS, static)

| step | what | VA |
|---|---|---|
| the match changes its view and orders a mode for each screen | `SetScreenMode(screen, mode)` | 0x141E9DC70 → 0x141EAD690 |
| the score is posted | `SetScreenScore(home, away)` | 0x140453AB0 → 0x141EAD610 |
| they cross to the drawing side | messages 0x577 and 0x578 | 0x1423D3C60, 0x1423D3C00 |
| the drawing side hands them to the stadium's node, which **drops screens 1 and 3** | cases 0x77, 0x78 | 0x1419C4260 → 0x1419B0B60, 0x1419B0CD0 |
| the screen object keeps mode and score (modes below 8, score at most 99) | `StadiumTvImpl`, vtable 0x142A985C0 | 0x1419ECB70, 0x1419ECBA0 |
| each frame it draws what changed | | 0x1419ED430 → 0x1419ED660 |

The four screens are the four names whose StrCode48 stand at 0x143517540: `TV_BOX00`, `TV_BOX01`, `TV_LINE00`, `TV_LINE01` (CONFIRMED by hashing).
Because the node drops 1 and 3, stadium 80's second large screen is never given a picture.

## The modes (CONFIRMED, 0x1419ED660 with the names from 0x14020FF90 and 0x1402100C0)

| mode | the screen shows |
|---|---|
| 0 | black (0x1437CB0E0) |
| 1 | a 480 x 270 render target made at 0x1419EBE00: the live picture. Which camera renders into it is not read (INF: the match's own view) |
| 2 | `match_large`: the two crests |
| 3 | `match_score_large`: crests and score |
| 4 | `score_large`: the score |
| 5 | `match_small`: crests |
| 6 | `match_score_small`: crests and score |
| 7 | `score_small`: the score |

A template is drawn into a 256 x 128 picture on black, only when both crests are loaded (0x14197A890). Digits (0x1419ECC20): the home side's `00`
quad is the ones and `01` the tens (empty below ten); the away side's `00` is the first digit and `01` the second (empty below ten).

## Which mode when (CONFIRMED, 0x141E9DC70's end; `view` is its second argument)

| view | large screen (0) | long screen (2) |
|---|---|---|
| 0x0D, 0x0E, 0x10 | crests | crests |
| 0x0F | live | crests |
| 0x11, 0x12 | the caller's choice | the caller's choice |
| every other | crests and score | crests and score |

## Seen in a match (OBS, the port running PES's match code, stadium 29, seed 5)

| logic frame | orders for screens 0 and 2 | what was happening |
|---|---|---|
| 1276 | live, crests | the walk-in begins |
| 7316 | crests and score on both | play begins |
| 8729 | the same, score 1-0 | a goal; the scoreboard on the player's screen changes at 10418 |
| 10418 to 11919 | crests, then live | after the celebration, before play goes on |
| 64108 | crests and score, 4-3 | the seventh goal |
| 64380 onwards | the same | the celebration's camera looks at the screen |

Two exceptions, both **OPEN**: when the field `+0x10` of the object at the view owner's `+0xA68` is 15, the large screens go dark in "every other" view;
when `+0xF0` of the object of 0x14149A470 is 0x33 or 0x34, all screens do.

## Brightness

`draw_parameter_{df,dr,nf,nr}.xml` of a stadium has `<tv_model_intensity box="..." line="...">`: box for the large screens, line for the long ones, -1
for the model's own. A light rig that overrides the model intensities (`overrideModelIntensity`) replaces them with `modelIntensityTvBox` and
`modelIntensityTvLine` (0x1419B2CC0, 0x1419B17B0 sets `SelfColorIntensity`; that box goes to `tv_large_c` and line to `tv_small_c` is INF, high).
The port takes the rig's two values; the draw_parameter's are **not** read.

## In the port

The match program records the two orders (`apps/pes_match_overrides.cpp`) and sends them with each frame (`pes::MatchScreens`);
`godot/match/pes_screens.gd` draws the templates from the install and hangs them on the materials the stadium's fox2 binds. Mode 1 shows the picture
before this one, small (`godot/post/pes_post_effect.gd`), which is made only while a screen is live.

Seen in pictures (stadium 29 after a goal and in the last celebration, stadium 62's large and long screens): home crest left, away crest right, the
score between them, upright and not mirrored. A PES photo of a long screen at half-time shows the same layout; how bright PES's is has not been
compared.

A match's frames are main's (70,000 compared, byte for byte, apart from what each frame now carries for the screens). With a screen filling the view, a picture takes the graphics
card about 0.07 ms less than on main, which made the live picture every time (medians of three runs of 600 pictures each: 4.34 ms main, 4.27 ms
now); the script that watches PES's orders takes 0.006 ms.

Not ported: the hide flags of 0x1419B17B0 (they blank crests and background when a stadium model has a material named by 0xF5C545C6BA62 or
0x7F93A272718C; no screen of this install has one), and the half-texel inset of crests of kind 1 and 2 (0x1419ECC20).
