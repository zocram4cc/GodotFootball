# When every player skill triggers, and whether a computer player uses it

The owner, 29-12-26: "I meant to trace when EVERY player skill triggers and why, not just ours". This covers PES 2021's own 41 skills, bits 0 to 40 of a
man's skill word. Our 23 (bits 41 to 63) are traced in [pes-re-card-triggers](pes-re-card-triggers.md); the first table links them in. Nothing was changed.

**What the marks mean.** Everything here is **read** from the program image `pes_full.bin` unless it says **INF** (inferred), **measured** (counted in running
matches, with the source named) or **OPEN**. No match was run for this document. "Read" shows that PES's code asks the skill there and what the code tests;
it does not show how often that happens in a match. [§5](#5-what-is-open-and-how-to-settle-it) says what runs would add.

**Verdicts for the computer player.** YES: computer players reach the place in ordinary play. RARELY: they can, but a named condition is rare. NO: they do
not, and the condition they lack is named.

## 1. All 64 skills

PES's own 41. "Always" means PES applies it to every man with the skill, human or computer, with no decision of anyone's in between.

| # | skill | when it triggers, in plain words | computer players |
|---|---|---|---|
| 0 | [Scissors Feint](#0-scissors-feint) | scissors feints and their follow-ups, some first-touch motions | RARELY: the feint was never ordered in four matches |
| 1 | [Flip Flap](#1-flip-flap) | flip flap feints; upgrades to some feints and double touches | RARELY: only as an upgrade of a double touch (INF) |
| 2 | [Marseille Turn](#2-marseille-turn) | roulette feint, roulette first touch, a turning first-time kick | YES; the feint itself RARELY |
| 3 | [Sombrero](#3-sombrero) | lifting the ball over an opponent on the first touch; steadier first touch | YES for the first touch; the flick trap NO (INF) |
| 4 | [Cut Behind & Turn](#4-cut-behind--turn) | cuts and turns with an opponent within 4 m; some first touches | YES |
| 5 | [Scotch Move](#5-scotch-move) | a special first-time kick behind him; some feints | RARELY (kick only) |
| 6 | [Heading](#6-heading) | diving at low fast balls; better headers; a target for crosses | YES |
| 7 | [Long Range Drive](#7-long-range-drive) | curled shots, faster and more accurate | YES |
| 8 | [Knuckle Shot](#8-knuckle-shot) | 1 shot in 10 aimed where he faces becomes a knuckle ball; knuckle free kicks | YES |
| 9 | [Acrobatic Finishing](#9-acrobatic-finishing) | overhead and stretched shots, hit cleaner | YES |
| 10 | [Heel Trick](#10-heel-trick) | backheels when the ball arrives behind him; a heel flick trap | YES for kicks; the flick trap NO (INF) |
| 11 | [First-time Shot](#11-first-time-shot) | shots hit as the ball comes | YES |
| 12 | [One-touch Pass](#12-one-touch-pass) | passes played as the ball comes | YES |
| 13 | [Weighted Pass](#13-weighted-pass) | long passes held up with backspin; better lofted long balls | YES |
| 14 | [Pinpoint Crossing](#14-pinpoint-crossing) | crosses, and choosing to cross | YES |
| 15 | [Outside Curler](#15-outside-curler) | passes, crosses, shots and set pieces struck with the outside of the foot | YES |
| 16 | [Rabona](#16-rabona) | a rabona into the attacking third; a rabona feint | RARELY: kick only; the feint NO (INF) |
| 17 | [Low Lofted Pass](#17-low-lofted-pass) | lofted passes of more than 32 m, kept low | YES |
| 18 | [GK Low Punt](#18-gk-low-punt) | keeper's punts, kept low | YES |
| 19 | [Long Throw](#19-long-throw) | throw-ins reach 37 m instead of 30 | YES |
| 20 | [GK Long Throw](#20-gk-long-throw) | keeper throws to 40 m instead of 30 | YES |
| 21 | [Gamesmanship](#21-gamesmanship) | dives in the box; goes down from lighter contact; makes more of a knock | YES; the dive RARELY |
| 22 | [Man Marking](#22-man-marking) | keeps his mark every moment | YES |
| 23 | [Track Back](#23-track-back) | helps to defend and press as if he were an excellent defender | YES |
| 24 | [Acrobatic Clear](#24-acrobatic-clear) | overhead and stretched clearances | YES |
| 25 | [Captaincy](#25-captaincy) | the captain's side tires later; he geers the men up at kick-off | YES |
| 26 | [Super-sub](#26-super-sub) | better abilities after coming on; the coach saves him for the second half | YES |
| 27 | [Fighting Spirit](#27-fighting-spirit) | tires later; dives into low headers; geers men up at kick-off | YES |
| 28 | [No Look Pass](#28-no-look-pass) | passes played without looking; some first touches | YES |
| 29 | [Penalty Specialist](#29-penalty-specialist) | penalties scatter less | YES (INF) |
| 30 | [GK Penalty Saver](#30-gk-penalty-saver) | keeper is 15 points better at penalties | YES |
| 31 | [Chip Shot Control](#31-chip-shot-control) | chips off the ground, more exact | YES |
| 32 | [Step On Skill Control](#32-step-on-skill-control) | sole stops and turns while dribbling, sole traps, better double touches | YES |
| 33 | [Dipping Shot](#33-dipping-shot) | dipping shot motions and free kicks; readier to shoot from far | YES |
| 34 | [Rising Shots](#34-rising-shots) | readier to shoot from far and from tight angles | YES |
| 35 | [GK High Punt](#35-gk-high-punt) | keeper's punts, kicked high | YES |
| 36 | [Interception](#36-interception) | reacts in half the time | YES |
| 37 | [Double Touch](#37-double-touch) | the double touch, when his dribble asks for it | YES |
| 38 | [Cross Over Turn](#38-cross-over-turn) | a turn after a feint; three motions of its own | RARELY (INF) |
| 39 | [Long Range Shooting](#39-long-range-shooting) | shoots from farther out, and is left to do so | YES |
| 40 | [Through Passing](#40-through-passing) | through balls: tried more widely, hit better | YES |

Ours. Verdicts and evidence are [pes-re-card-triggers](pes-re-card-triggers.md)'s; its "answers" and film checks stand there.

| # | skill | when it triggers | computer players |
|---|---|---|---|
| 41 | [All Out](pes-re-card-triggers.md#all-out) | running without a task at the ball | YES |
| 42 | [Sweeper Keeper](pes-re-card-triggers.md#sweeper-keeper) | keeper placing himself, coming out, clearing | YES |
| 43 | [Feint Artist](pes-re-card-triggers.md#feint-artist-three-things) | Neymar's feints and sole double touches | feints NO (INF); sole motions RARELY |
| 44 | [Lurker](pes-re-card-triggers.md#lurker) | a striker of a pair waiting by the box | YES |
| 45 | [Storming Full Back](pes-re-card-triggers.md#storming-full-back) | full back overtaking the man with the ball | YES |
| 46 | [Thunder Free Kick](pes-re-card-triggers.md#thunder-free-kick) | a free kick at goal | RARELY |
| 47 | [Joga Bonito](pes-re-card-triggers.md#joga-bonito) | Ronaldinho's feints, traps, kicks, fall | YES; feints and fall RARELY |
| 48 | [Step Master](pes-re-card-triggers.md#step-master) | Ronaldo's feints, back trap, long kicks | YES for trap and kicks; feints NO (INF) |
| 49 | [Cut-in Touch](pes-re-card-triggers.md#cut-in-touch) | a double-touch cut to the side | RARELY |
| 50 | [Curl Master](pes-re-card-triggers.md#curl-master) | curled long kick, free kick run-up | YES |
| 51 | [Show Fall](pes-re-card-triggers.md#show-fall-special-move-17) | his way of going down | RARELY (never seen) |
| 52 | [Sole Trap](pes-re-card-triggers.md#sole-trap-roulette-touch) | high ball taken under the sole; Marcelo's turn | YES; the turn NO (INF) |
| 53 | [Roulette Touch](pes-re-card-triggers.md#sole-trap-roulette-touch) | roulette on the first touch | YES |
| 54 | [Chapeau Touch](pes-re-card-triggers.md#chapeau-touch) | flick over on a flick trap | NO (INF) |
| 55 | [Sombrero Touch](pes-re-card-triggers.md#sombrero-touch) | counts as Sombrero in one trap choice | NO (INF) |
| 56 | [Turning Lean](pes-re-card-triggers.md#turning-lean) | leaning while he turns | YES |
| 57 | [Raw Strike](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | no first-touch error on another's ball | YES |
| 58 | [Box Crosser](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | throws himself at a shot in the box | asked YES; the dive OPEN |
| 59 | [Eighth Move](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | a mark on his motions that nothing found reads | asked YES |
| 60 | [Switch Turn](pes-re-card-triggers.md#switch-turn) | two turns of his own | RARELY |
| 61 | [Nedved Drive](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | his curled long kick | YES |
| 62 | [Outside Touch](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | his outside short pass | YES |
| 63 | [Robben Drive](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | his instep long kick | RARELY (never seen) |

## 2. How the readers were found, and how a computer player reaches them

### 2.1 Where the skill word is, and who reads it

A man's skills are one 64-bit word. In a match it stands at offset `0x40` of his block, which PES reaches by these functions: the block itself
(`0x140A3B110`, `0x140A3B140`, `0x140A3B0E0`), the record (`0x140A3AF30`, `0x140A3AF40`, `0x140A3AF60`, `0x140A3AF90`, then `+0x30` by `0x141B59E20`, word
at `+0x48`), or his live condition (`0x140A489F0`, then `+0x70` by `0x14124DAD0`, word at `+0xB0` of the condition). Four functions answer "has he skill k":
`0x14063E960` (by man; the computer's thinking), `0x1406EAD40` (the man of a kicking or dribbling object), `0x140A64230` and `0x141465220`.

**The search.** Every direct call of those functions was taken, and in every function that calls one the pointer was followed through registers and stack
slots, into direct callees and out of return values, to each bit test of the word. A second sweep looked in the same functions for reads at the skill
offsets that the first had not marked (none), and the whole code section for bit tests behind `+0xB0` and `+0x120` (nothing about skills). Result: 140-odd
functions, and every bit 0 to 40 has at least one reader. A read through a function pointer or a copied block would escape this; the copies found
(`0x1404552C0`, `0x140523390`, `0x140922BC0`, `0x140C4F0F0`, `0x140C4F840`, `0x141550140`, `0x141F52AD0`, `0x141FE20A0`, `0x140AC4CB0`, `0x1414C07B0`)
were not followed (OPEN, INF: none is match play).

**Read once, when the match is loaded** (`0x141FE3830`), from the database record instead (getter `0x1414C66C0`, field `0x43` + the skill's bit):

- three grades 0 to 2 (`0x141513A50`), which the computer's plan uses: dribbling (+1 each, at most 3, for Scissors Feint, Flip Flap, Marseille Turn, Step On
  Skill Control, Double Touch, Cross Over Turn), short pass (Through Passing +3, One-touch Pass +2, No Look Pass +1), long pass (Weighted Pass +2, Pinpoint
  Crossing +2, Low Lofted Pass +1); grade 1 from 83 (82 at some positions), 2 from 88;
- a leadership number 40 to 99 (`0x1415099A0`) with Captaincy and Fighting Spirit in it.

The row of skills itself is built by `0x141FEA250` from the table `0x14352AC70`.

### 2.2 Kicks: the computer and you go through the same choosers

A pass, cross, shot or clearance becomes a request (`0x140833CD0`): what it is (8 lofted pass, 9 ground pass, 10 shot), its sub-kind, how fast the ball may
leave (`+0x14`), how far (`+0x18`, `+0x70`), the man's own speed in km/h (`+0x30`), the direction against his body in degrees (`+0x78`), the ball's speed
(`+0x84`, INF km/h) and whether it comes fast (`+0x94`). The choosers (`0x1408364D0` and below) then try kick animations (PES's "kinds") and take the first
that fits (`0x140829E80`). **A skill there needs no button and no decision: it adds animations to try.** So it triggers for a computer player whenever one
of his kicks has the geometry, and what a run has to show is only how often.

How the computer plays a shot (`0x142121920`): plain; chip (from level 3); controlled or curled (from level 2); knuckle. It plays short, lofted, through
passes and crosses. "Level" is the match difficulty 0 to 6; the matches measured so far ran at 5.

### 2.3 Feints: the computer orders few of them

A feint is a **command** (`order+0xDC`) turned into a feint kind by `0x1407D9F90` (table `0x1425EC130`) and swapped by skill and by player in
`0x1407D9570`. The computer's orders come from its think units (`0x14212CB30`, `0x14212FE70`, `0x142130EE0`). **Measured** (four matches,
[card triggers](pes-re-card-triggers.md) §1): only `0x0B` (plain feint, 14 to 20 a match), `0x0C` (turns and cuts, 66 to 211) and `0x11` (double touch,
0 to 32) reached the feint state.

The idle feint unit (`0x14212CB30`) asks, only while the team's attack phase is 3 (`0x141052E30`: the ball past the opponents' penalty-area line, INF): Sombrero,
then Marseille Turn, then Gamesmanship, then Cut Behind & Turn; in phase 4 (close to goal) only Gamesmanship. It needs a team capability from level 2.

## 3. Skill by skill

Feint kinds are PES's numbers. "Sector" is the order's direction against the man's facing in 16ths (1 to 16); "speed class" 0 is slow (`0x1407D9210`).

### 0. Scissors Feint

- **Orders that need it.** The computer's dribble unit (`0x142130704`): run-on dribble not preferred (`0x142131810` false), a dribble direction, ball at
  feet (INF), attack phase 3, facing within 45°. With it (or the COM style Trickster) he orders command `0x08`, `0x09` or, a value over 8 (INF: a distance), `0x0A`
  (kinds `0x37`/`0x38`, `0x35`/`0x36`, `0x49`/`0x4A`); without it the plain `0x0B`.
- **Family commands.** `0x1407DC280` (families 6, 7: `0x08` or `0x0A` with it, else `0x0B`).
- **Feint state.** `0x1407DDD10` (`0x1407DE4FF`), `0x1407D5EB0`, `0x1407D6910`, `0x1407D72C0`: follow-up motions. `0x1407D9570`: with 4, 16 and 32 too, a double
  touch becomes kind `0x73`/`0x74` (§ Double Touch).
- **First touch.** `0x14084F990` (`0x1408502DB`): some trap motions only with it.
- **Also** `0x140601110`, a priority table by skill and playing style whose tables are all empty in the shipped image: no effect.
- **Computer: RARELY.** The order exists, with the conditions above; `0x08`, `0x09`, `0x0A` never arrived in the four measured matches.

### 1. Flip Flap

- Command `0x22` becomes the flip flap kinds `0x57`/`0x58` only with it (`0x1407D9F90`, `0x1407DA144`). Commands `0x1C`/`0x1D` give kinds `0x53` to `0x56`,
  which `0x1407D9570` turns into `0x4F` to `0x52` with it (`0x54` of one player into `0x94`).
- `0x1407D81A0` picks `0x22` (or Rabona's `0x1F`) from the skills and a 1-in-some roll; `0x1407DC3B0` (families 3, 4) gives `0x1C` with it.
- Upgrades a double touch: with Double Touch and Step On Skill Control, kind `0x3F`/`0x40` becomes `0x83`/`0x84` (§ Double Touch).
- **Computer: RARELY (INF).** No think unit orders `0x18`, `0x1C`, `0x1D` or `0x22`; families 3 and 4 are written by the set-play unit (`0x142136330`) and
  none arrived in four matches. What is left is the double-touch upgrade.

### 2. Marseille Turn

- **Computer's order** (`0x14212D180`, command `0x14`, kinds `0x2D`/`0x2E`): attack phase 3; ball at most 0.5 high and slow; at most one opponent within
  5 m; an opponent within 3.5 m ahead (within 100°), not busy; then a run of angle and distance tests (45° to 100° to him, his speed 10 or more, room
  within 10 m) and nobody closing in (`0x14212D857`).
- **Feint state.** `0x1407D9570` (`0x1407D9691`): kinds `0x2E`/`0x2D` become `0x3E`/`0x3D` in the side sectors, `0x7E`/`0x7D` behind at speed class 1 or 2.
  Also `0x1407D9D27` (with 1 and 3: Neymar's two feints, § ours), `0x1407D29A0` (follow-up), `0x1407DBE90` (family 2: `0x14` with it).
- **First touch.** `0x14084F990`: some trap motions (`0x1408504D2`), and the roulette trap `0x10CE` with Cut Behind & Turn too. `0x1408481B0`
  (`0x14084851E`): more trap candidates.
- **Kick.** `0x1408306F0`: kind 112 for a first-time kick (`+0x2C`), ball aside at less than 2.5, angle under 75°.
- **Computer: YES.** The first touch and the kick are automatic. The feint is ordered only as above, and command `0x14` never arrived in four matches
  (RARELY).

### 3. Sombrero

- **First touch, always.** `0x1408614C0` (hand-written: [trap_error](../../src/pes/trap_error/README.md)): a touch that means to lift the ball fails to lift
  it, or carries it farther, without the skill. `0x1406E2B40`: for a man with ball control 90 or less, an unsteadiness countdown (`+0x2824`, dribbling is
  worse while it runs, INF) grows 1.5 times as fast without it. `0x14084F990`: some trap motions need it.
- **Flick trap.** `0x14084D7F0`: lift over the opponent when the trap's trick is 2, 3 or 4. The query is only built for tricks 1 and 2 and a computer's order
  of 1 or 2 is turned into 3 ([card triggers](pes-re-card-triggers.md), "The trap state and the flick trap").
- **Computer's preparation** (`0x14212C2C0`): without the ball, ball at most 0.5 high, ball ahead (within 45°), at most one opponent within 5 m: he stops
  facing it (dribble answer, stand in front); with the ball at his feet and an incoming ball, he keeps dribbling that way.
- Also `0x1407B71D0` (a lift while dribbling), `0x1407D29A0`, `0x1407DDD10` and `0x1407D9570` (below).
- **Computer: YES** for the automatic first-touch parts; the flick trap **NO** (INF).

### 4. Cut Behind & Turn

- **Computer's order** (`0x14212CC20`, command `0x0C`, turns and cuts): a nearest opponent within 4 m, the ball at most 0.5 m high (INF), that opponent
  within 100°, then a choice by angle (30°, 45° to 100°), the opponent 2 to 4 m away, him within 90°, own speed over 20 km/h. A man with the COM style
  Mazing Run orders it too.
- **Feint state.** `0x1407DA3C0` (`0x1407DB1D2`, `0x1407DB7D2`): the cut motion when he has no special move there. `0x1407D9570`: in sectors 13 and up,
  kinds `0x61`/`0x62` become `0x63`/`0x64`; part of the four-skill double touch.
- **First touch.** `0x14084F990` (roulette trap), `0x1408481B0` (`0x14084870A`), `0x1408525B0` (with Rabona and Gamesmanship, a wide-area trap turning
  a ball behind him).
- **Computer: YES.** Command `0x0C` arrived 66 to 211 times a match (measured; others may order `0x0C` as well).

### 5. Scotch Move

- **Kick** (`0x140828A00`): kind 113, when the kick's sub-kind is 3, not first-time, the ball not fast, the man at 16 km/h or less, direction within 45°,
  2 to 8 (INF distance band) and 90° or more between two facings.
- **Feint** (`0x1407D9570`): sectors 6 to 10 of kinds `0x61`/`0x62` become `0x5F`/`0x60`.
- **Computer: RARELY.** The kick is automatic but narrow; command `0x18` behind the feint has no computer source.

### 6. Heading

- **Diving headers** (`0x1408272A0`, `0x140827B5B`): with the ball low (height band 2 or less at both looks ahead) the header animations are tried only if
  the ball comes at 65 km/h or more **and** he has Heading.
- **Better header** ([kick_skill](../../src/pes/kick_skill/README.md), `0x14071D770`): +5 points of quality for a header at goal.
- **Cross target** (`0x140644210`): every man counts from 195 cm or a heading ability of 81 (190 to 194 cm), and with Heading from 190 cm. Otherwise, with
  Heading or an ability of 75, he counts if a jump-reach test (against 185) passes; without both he does not.
- **Close shot** (`0x140833CD0`, `0x140834D50`): a shot request within 15 m gets a header flag. `0x14053C510`: team's aerial rating of wingers and attacking
  midfielders.
- **Computer: YES,** all automatic.

### 7. Long Range Drive

- **Computer's curled shot** (`0x14211FBF0`): the controlled shot is open to him in any plan (others need plan 2 or 3); also the curved-shot plan
  (`0x14211AF20`: +30, [carrier_plan](../../src/pes/carrier_plan/README.md)) and the free-kick taker's choice (`0x142136330`).
- **Power** (`0x1406D9540`): a kicking power over 40 adds up to 3 to the ball speed of a shot with more than 0.4 on the gauge.
- **Kick** (`0x140822C10`): kind 101 when the ball may leave faster than 88. **Quality** (`0x14071D770`): +5 on a curled shot (kinds 100 to 104).
- **Free kick** (`0x14080EFC0`): a factor times 0.95 (INF: spread). Team rating `0x14053C250`.
- **Computer: YES.**

### 8. Knuckle Shot

- **Computer** (`0x14211FE20`, [carrier_shot](../../src/pes/carrier_shot/README.md)): a central shot becomes a knuckle shot 10 times in 100 when he has the
  ball and aims within 15° of where he faces; Dipping Shot or Rising Shots cancel that. Also the long-shot plan (`0x14211B460`: 70).
- **Quality** +5 on a knuckle shot. **Free kick** (`0x140816DB0`): the knuckle flight for a knuckle order. `0x140698D10`: long range starts farther out
  (24 to 27). Set-play taker `0x142136330`. `0x1408B9DE0` is a pad's only.
- **Computer: YES.**

### 9. Acrobatic Finishing

- **Kicks** (stretched kinds): 131 within 30° of where he faces (`0x140821A30`, `0x140825610`); 134, with Heel Trick too, when the ball cannot be hit
  faster than 65 (`0x140821A30`) or the kick is shorter than 13 m (`0x140825610`).
- **Accuracy** (`0x1408414A0`, `0x14083CC30`, [kick_error](../../src/pes/kick_error/README.md)): overhead kicks and high volleys go high less (0.7 for
  0.9), elevation error 0.7 for 0.9. `0x140727D90` marks kinds 67, 68, 131 and 134 of a shot.
- `0x140A1BA10` records the act for the statistics; no effect on play.
- **Computer: YES,** automatic.

### 10. Heel Trick

- **Kicks.** Ball arriving fast and within 90° (`0x140830B50`): kinds 135/136. Ball slow, direction behind (`0x140828DA0`, `+0x90` over 135°): the heel
  kinds there. With Acrobatic Finishing or Clear, kind 134 (`0x140821A30`, `0x140825610`, `0x1408217D0`).
- **Quality** (`0x14071D770`): +5 on a heel. **Flick trap** (`0x140851580`): the flick-over trap motions.
- **Computer: YES** for the kicks; the flick trap **NO** (INF, as Sombrero).

### 11. First-time Shot

- **Accuracy** (`0x1408414A0` and `kick_error`): a shot played as the ball comes counts the meeting speed 0.8 to 0.85 as fast.
- **Computer** (`0x14211FE20`, `0x1421203DE`): shoots at once when the ball comes from more than 70° to the side.
- **Low levels only** (`0x14210F110`, [carrier AI](pes-re-carrier-ai.md) §3.2): at levels 0 and 1 the computer shoots a first-time ball below his head only
  with it.
- **Computer: YES.**

### 12. One-touch Pass

- **Accuracy**: as First-time Shot, for passes; `0x14071CDE0` (`0x14071D08F`) adds 2.5 to a tolerance term for a pass met in motion (INF).
- **Computer's passing** (`0x142125C80`, `0x1421265C0`, `0x142127FF0`, `0x142125140`, [carrier AI](pes-re-carrier-ai.md) §5.2): Low Pass counts 20 higher
  in choosing a mate, no turning limit for first-time passes under 10 m, and `0x1421174F0` halves the moving-ball part of a pass's difficulty.
- At levels 0 and 1 the only way to a first-time pass (`0x14210F110`).
- **Computer: YES.**

### 13. Weighted Pass

- **Shape of the pass** (`0x1406D9A90` through `0x1406DA470`, `0x1406DC770`, `0x1406DDBF0`): a pass of more than 18 m while running under 22 km/h gets the
  held-up shape. Flight `0x140866B60` adds to it on fast balls.
- **Computer**: long-ball plan +50 (`0x14211B1D0`); space run scored 10 higher (`0x140606CD0`, `0x140651430`); team rating `0x14053C3D0`; grade of §2.1.
- **Computer: YES.**

### 14. Pinpoint Crossing

- **Quality** +5 on an ordered cross (`0x14071D770`). **Cross motions** (`0x140823010`): without it a random extra Outside Curler clip is tried when he is
  slow. `0x1409803D0` (`0x14098072C`): a cross of 18 to 50 m is rated 95, else 93.
- **Computer** (`0x14211AB10`, `0x14212A2D0`, `0x142123750`): the crossing plan and the early cross are open to him; a short or through answer of another
  unit is overridden by a cross when the cross unit has one (`0x14210F110`).
- **Computer: YES.**

### 15. Outside Curler

- **Shots** (`0x140822C10`): ball speed limit between 70 and 85, the ball slow: kinds 103/104.
- **Passes and crosses** (`0x140823010`): curve shape 1 or 2, 24 to 45 m or 10 to 24 m, direction within 120°: kinds 100 to 104. Chips (`0x1408262B0`):
  kinds 106/108 under 20 m with the right foot.
- **Set pieces** (`0x14081CBE0`): the sideways part of the spin is 0.3 to 0.5 instead of 0.25, growing from 23 to 30 m. `0x14071E6F0`: clip variant.
- **Computer: YES,** automatic.

### 16. Rabona

- **Kick** (`0x14082F6A0`): kinds 116/117 when the ball is slow, the kick within 100° of where he faces, the target ahead of him and no farther than 15 m
  short of the opponents' penalty-area line or beyond it, distance band 2 to 7, 80° to 90° between two directions, and the foot that fits.
- **Feint** command `0x1F` gives the rabona feint `0x59`/`0x5A` (`0x1407D9F90`), picked by `0x1407D81A0`. Also `0x1407DA3C0`, `0x1407D9570`, `0x1408525B0`.
- **Computer: RARELY.** The kick is automatic and narrow. Command `0x1F` comes only from families: **NO** (INF).

### 17. Low Lofted Pass

- **Flight** (`0x140814640`, `0x1408147E9`): open play, target more than 32 m away: a flatter lofted pass. `0x140866B60`: its own flight coefficient
  (3.5 for 4.2).
- **Computer**: long-ball plan +50 (`0x14211B1D0`); cross choice `0x1409803D0`; team rating; grade of §2.1.
- **Computer: YES.**

### 18. GK Low Punt

- **Computer keeper** (`0x142111DB0`): where he punts, the low-punt order (`+0x1399`) for a man with it; `0x14053FEF0`: the counter after a catch counts on it.
- **The kick** (`0x1409CE630`): punt type low (from the order for a computer keeper, from the skill for a pad's).
- **Computer: YES.**

### 19. Long Throw

- **Throw** (`0x14081C640`): the throw's speed scales up to 100 per cent instead of 80. **Computer's range** (`0x1409BB450`): 37 m instead of 30
  (also `0x1409BB360`, `0x1409BB950`). **Set play** (`0x142137460`): he looks for a long target.
- **Computer: YES,** at every throw-in he takes.

### 20. GK Long Throw

- **Computer keeper** (`0x142111DB0`): throws (action `KP_THROWING`) to a man within 40 m instead of 30, else punts; also a throw into the path of a runner.
- **The throw** (`0x140813C10`, `0x1409CF430`, `0x1407743F0`): his own speed for long throws (without it a long throw is held to 50).
- **Computer: YES.**

### 21. Gamesmanship

- **The dive** (`0x14212C670`, answer 9 = action `DIVE`): computer only. He has the ball, in the opponents' penalty area, running at 10 km/h or more, an
  opponent within 4 making a tackle within 2 m of him. Chance 15 to 30 in 100 by how close; **not before the 30th minute** of the first half (then
  times 0.6); in the second half's added time times 3 when not ahead (INF for what is compared). Some match-record tests in between were not named (OPEN).
- **Contact** (`0x140844CB0`, `0x14084507C`): a tackling opponent within 1.5 m: he goes down (`FALL_DOWN`) when a point of the tackle passes within 0.2
  of him instead of 0.1.
- **Knocks and fouls**: injury motion 5 instead of 4 (`0x1407F0580`); more theatrical foul staging (`0x1405ACD90`).
- Trap `0x1408525B0` with Cut Behind & Turn and Rabona.
- **Computer: YES**; the dive **RARELY** (its conditions).

### 22. Man Marking

- **Marking** (`0x140628400`): his mark spot is renewed every frame; others every 1 to 8 frames by Defensive Awareness (96 and up 1, 71 to 80 6, 70 or less
  8). **Delay** (`0x1409677C0`, `0x140968247`): he is not held back by one of the pressing tests.
- **Computer: YES.**

### 23. Track Back

- **Defensive Awareness counted as 99** when he is the man appointed to chase (`0x1404FEDC0`, `0x1405C0B90`, `0x140A54220`).
- **Press** (`0x140633940`): may be the second presser whatever the team's attack level; (`0x1409677C0`) not held back.
- **Marking** (`0x140528380`): covers in situations where others do not. **Duel judge** (`0x1405C0630`): no widening of the reach a weak defender
  (awareness under 65) gets near his goal (INF for the sense).
- **Computer: YES.**

### 24. Acrobatic Clear

- **Kicks** (`0x1408217D0`): target behind (more than 100°): overhead kinds 67/68; within 30° and a ball over 65: kind 131 (134 with Heel Trick).
- **Accuracy** (`kick_error`): a clearance by overhead or high volley does not fly wild upward the way it does without (elevation error 0.7 for 0.9).
  `0x14083CC30`, `0x1408414A0`.
- **Computer: YES,** in any clearance that needs it.

### 25. Captaincy

- **Tiring** (`0x140512CD0`): the point of tiredness at which the men's play falls off is 70 per cent of stamina instead of 60 when the captain has it (a
  team-mate with a certain value in his block can give the same; OPEN which).
- **Kick-off** (`0x140781B30`): 60 times in 100 a man with it or Fighting Spirit geers the side up (others 20).
- **Load** (`0x1415099A0`): part of the leadership number.
- **Computer: YES,** automatic.

### 26. Super-sub

- **Abilities** (`0x14092AF10`, `0x14092B6FA`): the table `0x142632F74` (×1.03 to ×1.064, [match logic](pes-re-matchlogic.md)) applies once he has come on
  (period value 1 to 4 of his entry, INF).
- **Computer coach.** Tactical reshuffle (`0x1405242A0`): a man with it is not brought on before the second half. Replacement choice (`0x140522970`): from
  the second half on he wins an otherwise even comparison.
- **Computer: YES.**

### 27. Fighting Spirit

- **Tiring** (`0x140512CD0`): +15 per cent on his own point. **Low headers** (`0x140829E80` `0x14082AB2F`, `0x14082D2D0`): the stretched header kinds 11,
  13, 20 and 21 at a low ball are only tried with it. **Kick-off** gesture and leadership number as Captaincy.
- **Computer: YES,** automatic.

### 28. No Look Pass

- **Passes.** Ground pass (`0x1408238D0`): kind 115, first time, under 13 m, at 19 km/h or less, turned 135° or more (not for Cristiano Ronaldo's number).
  Kind 109 (`0x140824010`): direction 60° to 120°. Kind 110 (`0x140824550`): direction within 60°. Both with further geometry.
- **First touch** (`0x14084F990`, `0x140726C80`): flags and motions; a sole trap of a slow ball.
- With Sombrero and the COM style Trickster, a standing turn goes fully backwards (`0x1407DDD10`; needs command `0x1A`, never ordered by a computer).
- **Computer: YES** for the passes.

### 29. Penalty Specialist

- **Penalty scatter** (`0x1406B4000`, kick 54): base 0.4 instead of 0.5. It is called by the man's update (`0x1406E3210`) and by pad units.
- **Computer: YES** (INF: that the path through `0x1406E3210` is the computer's kick; not measured).

### 30. GK Penalty Saver

- **At a penalty** (`0x140751FF0`, set-piece kind 6): +15 to the keeper's ability there, at most 99. `0x1407457E0`: a move of its own in the request.
- **Computer: YES,** in every penalty against him.

### 31. Chip Shot Control

- **Chips off the ground** (`0x1408262B0`): kind 38 for a chipped pass or shot (sub-kinds 4, 6, 11). **Quality** +5 on a chip. **Flight** (`0x1408397A0`,
  `0x14083A735`). **Penalty chip** (`0x1406B4000`): scatter grows by 0.2 instead of 0.4.
- **Computer: YES**: it chips from level 3.

### 32. Step On Skill Control

- **Dribbling** (`0x1407BE200`, `0x1407C00F0`, `0x1407C6330`, `0x1407D6DA0`, `0x1407D8A70`): sole motions while dribbling and in feints.
- **Computer's dribble** (`0x142130C15`): another dribble mode (3 for 4) on a turn under 120° (also a dribbling ability of 80 or the COM style Mazing Run).
- **Double touch** (`0x1407D9570`): the upgraded kinds. **First touch** (`0x14084F990`): the sole trap, with a ball fast enough; `0x1408481B0`.
- **Computer: YES,** mostly automatic.

### 33. Dipping Shot

- **Kick** (`0x1408371A0`): kind 105 for a shot under 30 m, at under 22 km/h, a ball speed limit of 90 or more; 3 times in 10.
- **Computer** (`0x142120E60`, `0x14211FE20`, `0x14211B460`): long-shot plan 70; counts his Finishing 15 higher for shots from a hard angle; cancels the
  knuckle shot; may shoot from behind the penalty-area line. **Free kick** (`0x140816DB0`): a dip flag. `0x140721800`, `0x140698D10`, `0x14053C250`.
- **Computer: YES.**

### 34. Rising Shots

- As Dipping Shot in the computer's choice (`0x142120E60`, `0x14211FE20`, `0x14211B460`): long-shot plan, +15 Finishing at a hard angle, cancels the
  knuckle shot, long shots allowed. Also `0x1407205F0` (kick state), `0x14053C250`; with Dipping Shot, `0x1408371A0` tightens its angle to 22.5°.
- **Computer: YES.**

### 35. GK High Punt

- **The punt** (`0x1409CE630`): type high. A computer keeper also orders a high punt on his own (`+0x139A`, `0x142111DB0`) for a man without it.
- **Flight** (`0x140816590`): another value in place of 50 (INF: the angle).
- **Computer: YES.**

### 36. Interception

- **Reaction delay** (`0x1405027A0`, `0x14050303C`): halved, for every man with it, in play (see [duels and fouls](pes-re-duels-fouls.md) §1.1: up to
  0.2 s plus role delays). A team value of 4 or more (`0x140A60340`) gives the same.
- **Computer: YES,** automatic.

### 37. Double Touch

- **Computer's order** (`0x142130EE0` from the dribble unit, `0x142131652`, command `0x11`): he shields or dribbles, a point within 4 m ahead, no answer
  held yet.
- **Feint state** (`0x1407D9570`): kinds `0x3F`/`0x40` become `0x81`/`0x82`; with Step On and Flip Flap `0x83`/`0x84`; with Scissors, Cut Behind, Step On and
  Rabona (some without Rabona) `0x73`/`0x74`, by sector and speed; with Rabona and the other foot `0x77`/`0x78`.
- **Plan** (`0x14211A800`): the break-through plan at 70 in 100.
- **Computer: YES** (command `0x11`: 0 to 32 a match, measured).

### 38. Cross Over Turn

- Command `0x1B` (family 2, `0x1407DBE90`; with Marseille Turn too it takes turns with `0x14`). Follow-ups `0x1407DFAC0`, `0x1407D72C0`.
- **Three motions** (`0x14081F790`): 1150 to 1152 only with it (not at speed classes 5 and 0x18).
- **Computer: RARELY** (INF): no think unit orders family 2 or `0x1B`; the follow-ups and the motions are automatic.

### 39. Long Range Shooting

- **Computer**: the long-shot plan at 70 (`0x14211B460`); the long-shot range reaches 27 instead of 24 (`0x140698D10`, [carrier AI](pes-re-carrier-ai.md)).
- **Not fed the through ball** (`0x14212BB00`): a mate with it gets this special through pass only when he is running at more than 15 km/h within 45° or
  passes another test; a mate without it always may (INF for the purpose: he is left to shoot).
- **Quality** +5 for an instep shot from outside the box. `0x14053C250`, `0x14071D770`.
- **Computer: YES.**

### 40. Through Passing

- **Computer's plan** (`0x14211BB90`): the pass-through plan accepts a runner within 30 and 45 instead of 20 and 35.
- **Runs** (`0x14064B630`, `0x140975400`): through balls scored for him. **Quality** +5 on a through pass. Grade of §2.1.
- **Computer: YES.**

## 4. Readers that change nothing in play

- `0x140601110`: run priorities by skill and playing style; both tables are empty.
- `0x140A1BA10`: match statistics. `0x1408B9DE0`: a pad's shot only. `0x1409125E0`, `0x140912860` and the skill loops in `0x140B…` to `0x140D…`:
  screens (INF). `0x141465220`: "has skill N" for a data-driven condition table; what uses it was not traced (OPEN).

**Corrections to earlier notes, found here.** `0x140A64030` tests a **playing style** against the man's position (`block+0x48`), not a skill.
[Community Q&A](pes-re-community-qa.md) P12 found no consumer for Step On Skill Control, Outside Curler, No Look Pass and Rabona: they are above. The
special pass (`0x14212BB00`) does not require Long Range Shooting of the mate, as [attack decisions](pes-re-attack-decisions.md) §2.4 has it.
[carrier_plan](../../src/pes/carrier_plan/README.md) named "Cut Behind & Turn" among the dribbling grade's skills; the code reads Cross Over Turn (corrected).

## 5. What is open and how to settle it

A match can show what reading cannot: **how often** each place is reached with the skill, and whether the computer's orders come.
[skill_trace.py](../../tools/dev/skill_trace.py) counts under gdb, in whole matches where every man of both sides has all 41 skills:

- every "has he skill k" question, by skill and asking address;
- every computer trick decision (dive, roulette, cut, sombrero, double touch) and how often it said yes;
- every command that reached the feint state;
- every kick kind that was taken;
- every reader function of §3 that was entered at all.

```
TRACE_OUT=skills-7.txt gdb -batch -nx -x tools/dev/skill_trace.py --args build/apps/pes_match STATE "$PES_EXE" "$PES21_ROOT" \
  --home 757 --away 721 --home-file 757-all.team --away-file 721-all.team --seed 7 --one-match
```

Open:

1. The counts above, none taken yet.
2. Gamesmanship's dive: the match-record tests at `0x14212C817` to `0x14212C8A0`.
3. The block copies of §2.1 were not followed.
4. Several geometry inputs of the kick choosers are named by what they hold in `0x140833CD0`; the distance bands of kinds 112 to 117 are not named.
5. Whether a penalty's scatter (`0x1406B4000`) runs for a computer taker.
