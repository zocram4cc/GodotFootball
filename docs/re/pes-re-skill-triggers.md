# When each player skill triggers, and whether the computer uses it

PES 2021 has 41 player skills, and this project adds 23 of its own. The tables below say what each one does in a match, and whether
the players the computer controls make use of it. The answers come from reading PES's code, so they say what can happen in a match.
How often it really does has been counted only for some of our 23 and a few feints.

Click a skill's name for the exact conditions and the places in PES's code. What is still unknown is listed in
[section 5](#5-what-is-open-and-how-to-settle-it).

The last column says whether the computer uses the skill:

- **Yes**: it comes up in ordinary play.
- **Rarely**: it can come up, but only in an uncommon situation.
- **No** or **never**: the computer does not do what it takes to trigger it.
- **Probably** in front of an answer: the code points that way, but one step of the proof is missing.

## 1. All 64 skills

### PES's own 41

| # | skill | what it does | does the computer use it? |
|---|---|---|---|
| 0 | [Scissors Feint](#0-scissors-feint) | allows scissors feints, the moves that follow them, and some first touches | Rarely; no scissors feint came up in four counted matches |
| 1 | [Flip Flap](#1-flip-flap) | allows flip flap feints; with Double Touch and Step On Skill Control, also a special double touch | Probably rarely, and only that double touch |
| 2 | [Marseille Turn](#2-marseille-turn) | allows the roulette, as a feint and as a first touch, and a special kick on the run | Yes, but rarely the feint |
| 3 | [Sombrero](#3-sombrero) | makes a lifted first touch succeed, steadies the first touch, and allows flicking the ball over an opponent while controlling it | Yes, but probably never the flick |
| 4 | [Cut Behind & Turn](#4-cut-behind--turn) | allows certain cuts, turns and first touches | Yes |
| 5 | [Scotch Move](#5-scotch-move) | allows a special kick at low speed, and some feints | Rarely, and only the kick |
| 6 | [Heading](#6-heading) | allows diving headers at low, fast balls; makes headers at goal better and the player a target for crosses | Yes |
| 7 | [Long Range Drive](#7-long-range-drive) | makes curled shots better and lets the computer choose them more often | Yes |
| 8 | [Knuckle Shot](#8-knuckle-shot) | turns 1 in 10 of the computer's central shots into a knuckle shot; allows knuckle free kicks | Yes |
| 9 | [Acrobatic Finishing](#9-acrobatic-finishing) | allows more stretched shots; overhead kicks and high volleys go over the bar less | Yes |
| 10 | [Heel Trick](#10-heel-trick) | allows backheels, and a flick with the heel while controlling the ball | Yes, but probably never the flick |
| 11 | [First-time Shot](#11-first-time-shot) | makes shots without a first touch more accurate | Yes |
| 12 | [One-touch Pass](#12-one-touch-pass) | makes passes without a first touch more accurate | Yes |
| 13 | [Weighted Pass](#13-weighted-pass) | gives some longer passes a different curve; the computer plays long balls more often | Yes |
| 14 | [Pinpoint Crossing](#14-pinpoint-crossing) | makes crosses better and lets the computer cross earlier | Yes |
| 15 | [Outside Curler](#15-outside-curler) | allows passes, crosses and shots with the outside of the foot; puts more sideways spin on set pieces | Yes |
| 16 | [Rabona](#16-rabona) | allows rabona kicks near the opponents' penalty area, and a rabona feint | Rarely the kick, probably never the feint |
| 17 | [Low Lofted Pass](#17-low-lofted-pass) | keeps lofted passes of more than 32 m lower | Yes |
| 18 | [GK Low Punt](#18-gk-low-punt) | lets the goalkeeper punt low | Yes |
| 19 | [Long Throw](#19-long-throw) | raises the computer's throw-in range from 30 to 37 m, with a faster throw | Yes |
| 20 | [GK Long Throw](#20-gk-long-throw) | raises the range of the computer goalkeeper's throws from 30 to 40 m | Yes |
| 21 | [Gamesmanship](#21-gamesmanship) | makes the player go down from lighter contact; computer players may also dive in the penalty area | Yes, but the dive rarely |
| 22 | [Man Marking](#22-man-marking) | makes the player follow the man he marks without delay | Yes |
| 23 | [Track Back](#23-track-back) | counts his Defensive Awareness as 99 while he is the one chasing the ball; he joins the press more readily | Yes |
| 24 | [Acrobatic Clear](#24-acrobatic-clear) | allows overhead and stretched clearances, with fewer flying wild | Yes |
| 25 | [Captaincy](#25-captaincy) | as captain, makes the whole team tire later; he rouses the team at kick-off more often | Yes |
| 26 | [Super-sub](#26-super-sub) | raises his abilities by 3 to 6 % once he has come on; the computer's coach prefers him from the second half on when two substitutes are otherwise equal | Yes |
| 27 | [Fighting Spirit](#27-fighting-spirit) | makes him tire later, allows stretched headers at low balls; he rouses the team at kick-off more often | Yes |
| 28 | [No Look Pass](#28-no-look-pass) | allows passes without looking, and some first touches | Yes |
| 29 | [Penalty Specialist](#29-penalty-specialist) | makes penalties more accurate | Probably yes |
| 30 | [GK Penalty Saver](#30-gk-penalty-saver) | makes the goalkeeper 15 points better at penalties, up to 99 | Yes |
| 31 | [Chip Shot Control](#31-chip-shot-control) | allows chips off the ground and makes them better | Yes |
| 32 | [Step On Skill Control](#32-step-on-skill-control) | allows moves with the sole while dribbling and controlling the ball | Yes |
| 33 | [Dipping Shot](#33-dipping-shot) | allows shots that dip; the computer shoots from far out more readily | Yes |
| 34 | [Rising Shots](#34-rising-shots) | the computer shoots more readily from far out and from tight angles | Yes |
| 35 | [GK High Punt](#35-gk-high-punt) | lets the goalkeeper punt high | Yes |
| 36 | [Interception](#36-interception) | halves the player's reaction delay | Yes |
| 37 | [Double Touch](#37-double-touch) | improves the double touch, which anyone can do; the computer only uses it with this skill | Yes |
| 38 | [Cross Over Turn](#38-cross-over-turn) | allows a turn as a feint, moves that follow a feint, and three motions of its own | Probably rarely |
| 39 | [Long Range Shooting](#39-long-range-shooting) | the computer shoots from farther out | Yes |
| 40 | [Through Passing](#40-through-passing) | makes through balls better and lets the computer try more of them | Yes |

### Our 23

PES gives these abilities to a few real players only; here any player can have them. A name leads to its evidence, and
[Our 23 extra player skills](../../src/pes/player_skills/README.md) describes them more fully.

| # | skill | what it does | does the computer use it? |
|---|---|---|---|
| 41 | [All Out](pes-re-card-triggers.md#all-out) | lets the player run at full top speed even when he is not going for the ball | Yes |
| 42 | [Sweeper Keeper](pes-re-card-triggers.md#sweeper-keeper) | makes the goalkeeper stand farther off his line and come out more readily | Yes |
| 43 | [Feint Artist](pes-re-card-triggers.md#feint-artist-three-things) | gives him Neymar's versions of four feints, and some double touches with the sole | Rarely, and only the double touches |
| 44 | [Lurker](pes-re-card-triggers.md#lurker) | lets a striker start a run at any moment; one of a pair also waits at the edge of the box | Yes |
| 45 | [Storming Full Back](pes-re-card-triggers.md#storming-full-back) | lets a full back overlap in situations where PES holds others back | Yes |
| 46 | [Thunder Free Kick](pes-re-card-triggers.md#thunder-free-kick) | makes free kicks at goal harder | Rarely, because it takes a free kick at goal |
| 47 | [Joga Bonito](pes-re-card-triggers.md#joga-bonito) | gives him Ronaldinho's feints, first touches, kicks and way of falling | Yes, but rarely the feints and the fall |
| 48 | [Step Master](pes-re-card-triggers.md#step-master) | gives him Cristiano Ronaldo's two feints, his long kicks, and his way of controlling the ball with the back | Yes, but probably never the feints |
| 49 | [Cut-in Touch](pes-re-card-triggers.md#cut-in-touch) | allows a cut to the side with a double touch | Rarely |
| 50 | [Curl Master](pes-re-card-triggers.md#curl-master) | gives him Beckham's curled long kick and free kick run-up | Yes |
| 51 | [Show Fall](pes-re-card-triggers.md#show-fall-special-move-17) | makes him go down the way Neymar does | Rarely; never seen in the matches examined |
| 52 | [Sole Trap](pes-re-card-triggers.md#sole-trap-roulette-touch) | lets him stop a high ball under his sole, and gives him Marcelo's sharp turn | Yes, but probably never the turn |
| 53 | [Roulette Touch](pes-re-card-triggers.md#sole-trap-roulette-touch) | allows a roulette with the first touch | Yes |
| 54 | [Chapeau Touch](pes-re-card-triggers.md#chapeau-touch) | allows flicking the ball over an opponent with the first touch | Probably no |
| 55 | [Sombrero Touch](pes-re-card-triggers.md#sombrero-touch) | allows lifting the ball over an opponent without PES's Sombrero skill | Probably no |
| 56 | [Turning Lean](pes-re-card-triggers.md#turning-lean) | makes him lean into his turns | Yes |
| 57 | [Raw Strike](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | keeps him from miscontrolling a ball that comes from someone else | Yes |
| 58 | [Box Crosser](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | makes him throw himself in front of shots in the penalty area | Not known yet |
| 59 | [Eighth Move](pes-re-card-triggers.md#raw-strike-box-crosser-eighth-move) | has no effect that we could find | No effect to use |
| 60 | [Switch Turn](pes-re-card-triggers.md#switch-turn) | gives him two turns of his own | Rarely |
| 61 | [Nedved Drive](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | gives him Nedved's curled long kick | Yes |
| 62 | [Outside Touch](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | gives him a short pass of his own with the outside of the foot | Yes |
| 63 | [Robben Drive](pes-re-card-triggers.md#nedved-drive-outside-touch-robben-drive) | gives him a long kick of his own with the instep | Rarely; never seen in the matches examined |

## 2. How the readers were found, and how a computer player reaches them

### 2.0 Words used from here on

Everything below was **read** from PES's program image, unless it is marked in one of these ways:

- **INF** (inferred): concluded from the code, but not certain.
- **OPEN**: not settled.
- **Measured**: counted in matches that were run.

The other words:

- **Feint state**: the part of PES that carries out a feint or turn once it has been ordered.
- **Command**: the number of the move that was ordered. It is stored in the order at `+0xDC`.
- **Feint kind**: the number of the move that is then played. PES gets it from the command and may swap it for another one by the man's skills.
- **Family**: a command below 8, which stands for a group of moves. PES picks one of the group by the man's skills and by chance.
- **Think unit**: one of the computer's small deciders, each of which looks at one thing, such as a shot, a feint or a dribble.
- **Attack phase**: the computer's own measure of how far an attack has come. It is 3 from about the opponents' penalty-area line on, or when there is
  room to go on (INF), and 4 close to goal.
- **Plan**: what the computer's man with the ball means to do next, such as a long shot or a cross. The number given for a plan is its chance in 100.
- **Level**: the match difficulty, 0 to 6. The matches measured so far ran at level 5.
- **COM style**: a computer playing style of PES, such as Trickster or Mazing Run.
- **Sector**: the direction of the order against where the man faces, in sixteenths of a circle, 1 to 16.
- **Speed class**: how fast the man moves, where 0 is slow (`0x1407D9210`).
- **Kick kind**: the number of one kick animation. A **sub-kind** says what sort of pass or shot was asked for.
- **On the run**: the man moved faster than about 12 km/h when he chose the kick (`0x140837FC0`, request `+0x2C`; some states use 11, 16 or 20 km/h).

### 2.1 Where the skills are stored, and who reads them

A man's skills are one 64-bit word, one bit a skill. PES reaches it in three ways:

- through his block (`0x140A3B110`, `0x140A3B140`, `0x140A3B0E0`), at offset `0x40`;
- through his record (`0x140A3AF30`, `0x140A3AF40`, `0x140A3AF60`, `0x140A3AF90`, then `+0x30` by `0x141B59E20`), at `+0x48`;
- through his live condition (`0x140A489F0`, then `+0x70` by `0x14124DAD0`), at `+0xB0` of the condition.

Four functions answer the question "does he have skill k?": `0x14063E960` (used by the computer's thinking), `0x1406EAD40` (used for the man who is
kicking or dribbling), `0x140A64230` and `0x141465220`.

**The search.** Every direct call of these functions was taken. In each calling function the pointer was followed through registers and stack slots,
into the functions it calls and out of return values, up to each test of a bit. A second sweep found no further read in the same functions, and a
sweep of the whole code section for bit tests behind `+0xB0` and `+0x120` found nothing about skills. The result is about 140 functions, and every one
of PES's 41 skills has at least one reader. A read through a function pointer or from a copy of the block would have been missed. Copies are made at
`0x1404552C0`, `0x140523390`, `0x140922BC0`, `0x140C4F0F0`, `0x140C4F840`, `0x141550140`, `0x141F52AD0`, `0x141FE20A0`, `0x140AC4CB0` and `0x1414C07B0`,
and these were not followed (OPEN; INF: none of them is match play).

**Read once, when the match is loaded** (`0x141FE3830`), from the player's database record (`0x1414C66C0`, field `0x43` plus the skill's bit):

- Three grades from 0 to 2 (`0x141513A50`), which the computer uses to choose its plan. Each grade is 1 from a score of 83 (82 at some positions) and
  2 from 88:
  - dribbling: one point each, at most three, for Scissors Feint, Flip Flap, Marseille Turn, Step On Skill Control, Double Touch and Cross Over Turn;
  - short passing: Through Passing 3, One-touch Pass 2, No Look Pass 1;
  - long passing: Weighted Pass 2, Pinpoint Crossing 2, Low Lofted Pass 1.
- A leadership number from 40 to 99 (`0x1415099A0`), which counts Captaincy and Fighting Spirit.

PES builds the word itself with `0x141FEA250`, from the table `0x14352AC70`.

### 2.2 Kicks: the computer and a human player go through the same code

A pass, cross, shot or clearance first becomes a request (`0x140833CD0`) that holds:

- what it is (8 lofted pass, 9 ground pass, 10 shot) and its sub-kind;
- how fast the ball may leave (`+0x14`) and how far it should go (`+0x18`, `+0x70`);
- whether the man is on the run (`+0x2C`) and his speed in km/h (`+0x30`);
- the direction against his body in degrees (`+0x78`);
- the ball's speed (`+0x84`, INF km/h) and whether the ball comes fast (`+0x94`).

PES then tries kick animations (`0x1408364D0` and the functions under it) and takes the first one that fits (`0x140829E80`). **A skill here needs no
button and no decision: it only adds animations to try.** It therefore works for a computer player whenever one of his kicks has the right geometry.

The computer chooses among these shots (`0x142121920`): a plain shot, a chip (from level 3), a controlled or curled shot (from level 2) and a knuckle
shot. It also plays short passes, lofted passes, through balls and crosses.

### 2.3 Feints: the computer orders few of them

`0x1407D9F90` turns a command into a feint kind (table `0x1425EC130`), and `0x1407D9570` swaps kinds by skill and, for a few real players, by player.
The computer's orders come from its think units (`0x14212CB30`, `0x14212FE70`, `0x142130EE0`). **Measured** in four matches
([card triggers](pes-re-card-triggers.md), §1), only three commands reached the feint state: `0x0B` (a plain feint, 14 to 20 times a match), `0x0C`
(turns and cuts, 66 to 211 times) and `0x11` (double touch, 0 to 32 times).

The think unit that starts a feint (`0x14212CB30`) runs for teams that are allowed feints, which is the case from level 2. In attack phase 3 it
considers Sombrero, then Marseille Turn, then Gamesmanship, then Cut Behind & Turn. In phase 4 it considers Gamesmanship only.

## 3. Skill by skill

### 0. Scissors Feint

With it a man can do scissors feints and the moves that follow them.

- **The computer's order** (`0x142130704`, in the dribble think unit). All of this must hold: he does not prefer to run on with the ball
  (`0x142131810`), he has a direction to dribble in, the ball is at his feet (INF), the attack is in phase 3 and he faces within 45°. With the skill, or
  the COM style Trickster, he then orders command `0x08`, `0x09`, or `0x0A` when a value is above 8 (INF: a distance). These give the feint kinds
  `0x37`/`0x38`, `0x35`/`0x36` and `0x49`/`0x4A`. Without it he orders the plain `0x0B`.
- **Families 6 and 7** (`0x1407DC280`) give `0x08` or `0x0A` with it, otherwise `0x0B`.
- **Follow-up moves** in the feint state: `0x1407DDD10` (`0x1407DE4FF`), `0x1407D5EB0`, `0x1407D6910`, `0x1407D72C0`.
- **Double touch** (`0x1407D9570`): see [Double Touch](#37-double-touch).
- **First touch** (`0x14084F990`, `0x1408502DB`): some ways of trapping the ball exist only with it.
- **Computer players: rarely.** They can order the feints under the conditions above, but `0x08`, `0x09` and `0x0A` never arrived in the four measured
  matches.

### 1. Flip Flap

With it a man can do the flip flap, and some of his other feints become stronger versions.

- Command `0x22` gives the flip flap kinds `0x57`/`0x58` only with it (`0x1407D9F90`, `0x1407DA144`).
- Commands `0x1C` and `0x1D` give the kinds `0x53` to `0x56`, which `0x1407D9570` turns into `0x4F` to `0x52` with it (for one real player `0x54`
  becomes `0x94`).
- `0x1407D81A0` picks `0x22` (or `0x1F`, the rabona) by the man's skills and by chance. Families 3 and 4 (`0x1407DC3B0`) give `0x1C` with it.
- A double touch is upgraded: see [Double Touch](#37-double-touch).
- **Computer players: rarely (INF).** No think unit orders `0x18`, `0x1C`, `0x1D` or `0x22`. Families 3 and 4 are ordered by the set-piece think unit
  (`0x142136330`), and none arrived in the four matches. What is left is the upgraded double touch.

### 2. Marseille Turn

With it a man can do the roulette, both as a feint and on his first touch.

- **The computer's order** (`0x14212D180`, command `0x14`, kinds `0x2D`/`0x2E`). All of this must hold: attack phase 3, the ball at most 0.5 m high and
  slow, at most one opponent within 5 m, one within 3.5 m ahead of him (within 100°) who is not busy, then a series of angle and distance tests (45° to
  100° towards the opponent, the opponent's speed 10 or more, room within 10 m), and nobody closing in (`0x14212D857`).
- **Feint state** (`0x1407D9570`, `0x1407D9691`): kinds `0x2E`/`0x2D` become `0x3E`/`0x3D` to the sides, and `0x7E`/`0x7D` behind him at speed class 1
  or 2. It is also read at `0x1407D9D27` (with Flip Flap and Sombrero, for Neymar's two feints), at `0x1407D29A0` (the follow-up) and at `0x1407DBE90`
  (family 2 gives `0x14` with it).
- **First touch** (`0x14084F990`, `0x1408504D2`): more ways of trapping, and the roulette trap (animation `0x10CE`) if he also has Cut Behind & Turn.
  `0x1408481B0` (`0x14084851E`) adds further ways.
- **Kick** (`0x1408306F0`, kick kind 112): for a shot of at most 10 m or a pass of at most 13 m, on the run, when he is not already in a kick
  animation, with a value below 2.5 (`+0xFC`) and an angle below 75°. The code does not show whether this kick contains a turn.
- **Computer players: yes.** The first touch and the kick happen by themselves. The feint needs the order above, and command `0x14` never arrived in the
  four matches, so the feint itself is rare.

### 3. Sombrero

With it a man can lift the ball over an opponent with his first touch, and controls a lifted ball better.

- **First touch** (`0x1408614C0`, rebuilt in [trap_error](../../src/pes/trap_error/README.md)): without the skill a touch that is meant to lift the ball
  fails to lift it, or carries it farther. `0x14084F990` also offers some ways of trapping only with it.
- **Unsteadiness** (`0x1406E2B40`): for a man with a ball control of 90 or less, a countdown (`+0x2824`) grows 1.5 times as fast without the skill. INF:
  while it runs, he dribbles worse.
- **Flick trap** (`0x14084D7F0`): a flick over the opponent exists for the trap's "trick" numbers 2, 3 and 4. PES only asks for tricks 1 and 2, and
  turns a computer's order of 1 or 2 into 3 ([card triggers](pes-re-card-triggers.md), "The trap state and the flick trap").
- **The computer's preparation** (`0x14212C2C0`): when he does not have the ball yet, the ball is at most 0.5 m high and ahead of him (within 45°) and at
  most one opponent is within 5 m, he stops and faces it. When he has the ball just after it was played to him (INF), he goes on dribbling the way he is going.
- It is also read at `0x1407B71D0` (a lift while dribbling), `0x1407D29A0`, `0x1407DDD10` and `0x1407D9570`.
- **Computer players: yes** for the first touch; **no** for the flick trap (INF).

### 4. Cut Behind & Turn

With it a man cuts and turns past an opponent who is close to him.

- **The computer's order** (`0x14212CC20`, command `0x0C`). The nearest opponent is within 4 m and within 100°, and the ball is at most 0.5 m high
  (INF). Then PES chooses by angle (30°, 45° to 100°), with the opponent 2 to 4 m away, within 90°, and the man faster than 20 km/h. A man with the
  COM style Mazing Run orders it too.
- **Feint state** (`0x1407DA3C0`, `0x1407DB1D2`, `0x1407DB7D2`): the cut animation, when he has no special one there. In `0x1407D9570`, kinds
  `0x61`/`0x62` become `0x63`/`0x64` in sectors 13 and up. It is also one of the four skills of a [double touch](#37-double-touch) variant.
- **First touch**: the roulette trap (`0x14084F990`), more ways of trapping (`0x1408481B0`, `0x14084870A`), and, with Rabona and Gamesmanship, a trap
  near the edge of the pitch that turns a ball behind him (`0x1408525B0`).
- **Computer players: yes.** Command `0x0C` arrived 66 to 211 times a match (measured), although other men may order it as well.

### 5. Scotch Move

With it a man has one special kick for a through ball, and two more feints.

- **Kick** (`0x140828A00`, kick kind 113). The sub-kind is 3 (INF: a through ball), he is **not** on the run, the ball does not come fast, his speed is
  16 km/h or less, the direction is within 45°, a distance value is 2 to 8 (INF) and two facing directions are 90° or more apart.
- **Feint** (`0x1407D9570`): in sectors 6 to 10, kinds `0x61`/`0x62` become `0x5F`/`0x60`.
- **Computer players: rarely.** The kick happens by itself but its conditions are narrow. The feint needs command `0x18`, which the computer never
  orders.

### 6. Heading

With it a man dives to head a low fast ball, heads more accurately at goal and is looked for by crosses more often.

- **Diving headers** (`0x1408272A0`, `0x140827B5B`): when the ball is low (height band 2 or less; the bands run from 0, on the ground, to 9, above the head), PES tries the header animations only if the ball
  comes at 65 km/h or more and the man has Heading.
- **Accuracy** (`0x14071D770`, [kick_skill](../../src/pes/kick_skill/README.md)): 5 points more for a header at goal.
- **Target of a cross** (`0x140644210`):
  - at 195 cm or taller, every man counts;
  - at 190 to 194 cm, he counts with the skill, or with a heading ability of 81 or more;
  - otherwise he needs the skill or an ability of 75, and then a test of how high he reaches (against 185).
- **Close shot** (`0x140833CD0`, `0x140834D50`): a shot asked for within 15 m is marked as a possible header. `0x14053C510` counts the skill in the
  team's rating of its wingers and attacking midfielders in the air.
- **Computer players: yes.** All of it happens by itself.

### 7. Long Range Drive

With it a man can curl shots, and his hard shots leave faster.

- **The computer's controlled shot** (`0x14211FBF0`) is open to him whatever its plan is; without the skill it needs one of two plans. It also adds 30 to
  the plan for a curved shot (`0x14211AF20`, [carrier_plan](../../src/pes/carrier_plan/README.md)) and is read when choosing a free-kick taker
  (`0x142136330`).
- **Power** (`0x1406D9540`): for a shot with more than 0.4 on the power gauge, kicking power above 40 adds up to 3 to the ball's speed.
- **Kick** (`0x140822C10`): kick kind 101, when the ball may leave faster than 88.
- **Accuracy** (`0x14071D770`): 5 points more on a curled shot (kinds 100 to 104).
- **Free kick** (`0x14080EFC0`): one factor is multiplied by 0.95 (INF: the spread). The team rating `0x14053C250` counts it.
- **Computer players: yes.**

### 8. Knuckle Shot

With it some of a man's shots become knuckle balls.

- **The computer** (`0x14211FE20`, [carrier_shot](../../src/pes/carrier_shot/README.md)): when he has the ball and aims within 15° of where he faces, a
  central shot becomes a knuckle shot 10 times in 100. Dipping Shot or Rising Shots cancel that. It also gives the long-shot plan a chance of 70 in 100 (`0x14211B460`).
- **Accuracy**: 5 points more on a knuckle shot.
- **Free kick** (`0x140816DB0`): the ball flies as a knuckle ball when that was ordered.
- **Range** (`0x140698D10`): the computer's long-shot range reaches 27 m instead of 24. The skill is also read when choosing a set-piece taker
  (`0x142136330`).
- **Computer players: yes.**

### 9. Acrobatic Finishing

With it a man scores from awkward positions, with overhead kicks and stretched shots that fly truer.

- **Stretched kicks**: kick kind 131 when the direction is within 30° of where he faces (`0x140821A30`, `0x140825610`). Kind 134 also needs Heel Trick,
  and a ball that cannot be hit faster than 65 (`0x140821A30`) or a kick shorter than 13 m (`0x140825610`).
- **Accuracy** (`0x1408414A0`, `0x14083CC30`, [kick_error](../../src/pes/kick_error/README.md)): overhead kicks and high volleys fly too high less often
  (0.7 instead of 0.9), and the error in height is 0.7 instead of 0.9. `0x140727D90` marks kinds 67, 68, 131 and 134 when they are shots.
- **Computer players: yes.** It happens by itself.

### 10. Heel Trick

With it a man plays backheels and can flick the ball with his heel as he takes it.

- **Ball coming fast and within 90°** (`0x140830B50`): kick kinds 135 and 136.
- **Ball not fast, target behind him** (`0x140828DA0`, more than 135° at `+0x90`): the heel kicks there.
- **With Acrobatic Finishing or Acrobatic Clear**: kind 134 (`0x140821A30`, `0x140825610`, `0x1408217D0`).
- **Accuracy** (`0x14071D770`): 5 points more on a heel.
- **Flick trap** (`0x140851580`): the animations that flick the ball over.
- **Computer players: yes** for the kicks; **no** for the flick trap (INF, as for Sombrero).

### 11. First-time Shot

With it a man shoots more accurately as the ball comes to him.

- **Accuracy** (`0x1408414A0`, `kick_error`): for a shot played as the ball comes, the speed at which foot and ball meet counts only 0.8 to 0.85 as much.
- **The computer** (`0x14211FE20`, `0x1421203DE`): with it he shoots at once when the ball comes from more than 70° to the side.
- **At levels 0 and 1** (`0x14210F110`, [carrier AI](pes-re-carrier-ai.md) §3.2), only a man with it shoots a ball below his head first time.
- **Computer players: yes.**

### 12. One-touch Pass

With it a man passes more accurately as the ball comes to him, and looks for that pass more.

- **Accuracy**: as for First-time Shot, but for passes. `0x14071CDE0` (`0x14071D08F`) also adds 2.5 to one tolerance for a pass met in motion (INF).
- **The computer's passing** (`0x142125C80`, `0x1421265C0`, `0x142127FF0`, `0x142125140`, [carrier AI](pes-re-carrier-ai.md) §5.2): his Low Pass counts 20
  higher when he looks for a team-mate, there is no limit on how far he may turn for a first-time pass under 10 m, and `0x1421174F0` halves what a
  moving ball adds to the difficulty of a pass.
- **At levels 0 and 1** (`0x14210F110`), only a man with it passes first time.
- **Computer players: yes.**

### 13. Weighted Pass

With it some of a man's longer passes fly on a different curve.

- **Shape of the pass** (`0x1406D9A90` chooses it). The code does not show what each shape looks like. The skill is read on three ways to a shape:
  - `0x1406DDBF0` gives shape 3 to a pass of sub-kind 4 to 6 that is longer than 18 m, played while running slower than 22 km/h;
  - `0x1406DC770` (`0x1406DCA4C`) reads it for passes of 22 to 45 m, at 20° to 70°, with further conditions;
  - `0x1406DA470` (`0x1406DA4EB`) reads it for sub-kinds 3 and 4.
- **Flight** (`0x140866B60`): more is added when the ball is fast.
- **The computer**: 50 more for the long-ball plan (`0x14211B1D0`), 10 more for a run into space (`0x140606CD0`, `0x140651430`), and it counts in the
  team rating (`0x14053C3D0`) and in the long-passing grade of §2.1.
- **Computer players: yes.**

### 14. Pinpoint Crossing

With it a man crosses more accurately and chooses to cross more readily.

- **Accuracy** (`0x14071D770`): 5 points more on a cross that was ordered as one.
- **Animations** (`0x140823010`): a slow man without the skill may at random try an extra Outside Curler animation; a man with it does not.
- **Rating of a cross** (`0x1409803D0`, `0x14098072C`): from 18 to 50 m it is rated 95 instead of 93.
- **The computer** (`0x14211AB10`, `0x14212A2D0`, `0x142123750`): the plan to cross and the early cross are open to him. When the cross think unit has
  an answer, it replaces a short pass or through ball chosen by another one (`0x14210F110`).
- **Computer players: yes.**

### 15. Outside Curler

With it a man strikes the ball with the outside of his foot.

- **Shots** (`0x140822C10`): kick kinds 103 and 104, when the ball may leave at 70 to 85 and the ball he strikes is slow.
- **Passes and crosses** (`0x140823010`): kinds 100 to 104, for one shape of curve at 10 to 24 m and another at 24 to 45 m, within 120°. Chips (`0x1408262B0`): kinds 106 and
  108, under 20 m, when the foot fits.
- **Set pieces** (`0x14081CBE0`): the sideways part of the spin is 0.3 to 0.5 instead of 0.25, growing from 23 to 30 m. `0x14071E6F0` chooses another
  version of the animation.
- **Computer players: yes.** It happens by itself.

### 16. Rabona

With it a man can kick with one leg behind the other, and feint the same way.

- **Kick** (`0x14082F6A0`, kick kinds 116 and 117). The ball does not come fast, the direction is within 100° of where he faces, the target is ahead of
  him and no farther than 15 m short of the opponents' penalty-area line (or beyond it), a distance value is 2 to 7, two directions are 80° to 90° apart
  and the foot fits.
- **Feint**: command `0x1F` gives the rabona feint, kinds `0x59`/`0x5A` (`0x1407D9F90`), and `0x1407D81A0` picks that command. It is also read at
  `0x1407DA3C0`, `0x1407D9570` and `0x1408525B0`.
- **Computer players: rarely.** The kick happens by itself but its conditions are narrow. Command `0x1F` comes only from families, so the feint is
  **no** (INF).

### 17. Low Lofted Pass

With it a man's long lofted passes fly lower.

- **Flight** (`0x140814640`, `0x1408147E9`): in open play, to a target more than 32 m away, the pass is flatter. `0x140866B60` also uses its own flight
  number for him (3.5 instead of 4.2).
- **The computer**: 50 more for the long-ball plan (`0x14211B1D0`), and it counts in the choice of a cross (`0x1409803D0`), in the team rating and in
  the long-passing grade.
- **Computer players: yes.**

### 18. GK Low Punt

With it a goalkeeper punts the ball low.

- **The computer's goalkeeper** (`0x142111DB0`) orders a low punt (`+0x1399`) when he has the skill. `0x14053FEF0` counts on it for a counter-attack
  after a catch.
- **The punt** (`0x1409CE630`) is low. For a computer goalkeeper this follows from his order, for a human player from the skill.
- **Computer players: yes.**

### 19. Long Throw

With it a man throws in farther.

- **The throw** (`0x14081C640`): its speed scales up to 100 per cent instead of 80.
- **The computer's range** (`0x1409BB450`): 37 m instead of 30 (also read at `0x1409BB360` and `0x1409BB950`). When a set piece is planned
  (`0x142137460`), it looks for a long target.
- **Computer players: yes,** at every throw-in the man takes.

### 20. GK Long Throw

With it a goalkeeper throws the ball farther and harder.

- **The computer's goalkeeper** (`0x142111DB0`) throws to a team-mate within 40 m instead of 30 and otherwise punts. He can also throw into the path of
  a runner.
- **The throw** (`0x140813C10`, `0x1409CF430`, `0x1407743F0`): the speed of a long throw is his own; without the skill it is held to 50.
- **Computer players: yes.**

### 21. Gamesmanship

With it a man may dive, goes down more easily when tackled and makes more of a knock.

- **The dive** (`0x14212C670`, the action `DIVE`). Only the computer does this. He has the ball in the opponents' penalty area, runs at 10 km/h or more,
  and an opponent within 4 m is tackling within 2 m of him. The chance is 15 to 30 in 100, higher the closer the opponent. It does not happen before the
  30th minute of the first half, and from then on in that half the chance is multiplied by 0.6. In the added time of the second half it is multiplied
  by 3 when his side is not ahead (INF for what is compared). Some other conditions in between were not identified (OPEN).
- **Contact** (`0x140844CB0`, `0x14084507C`): with a tackling opponent within 1.5 m he falls when part of the tackle passes within 0.2 of him; without
  the skill it must pass within 0.1.
- **Knocks and fouls**: a different injury animation (`0x1407F0580`) and a more theatrical staging of the foul (`0x1405ACD90`).
- With Cut Behind & Turn and Rabona, a special trap (`0x1408525B0`).
- **Computer players: yes**; the dive **rarely**, because of its conditions.

### 22. Man Marking

With it a man keeps watching the opponent he marks.

- **Marking** (`0x140628400`): the place he aims for is renewed every frame. For others it is renewed every 1 to 8 frames, by Defensive Awareness
  (every frame from 96, every 6 frames from 71 to 80, every 8 at 70 or less).
- **Delay** (`0x1409677C0`, `0x140968247`): one of the checks that hold a defender back does not apply to him.
- **Computer players: yes.**

### 23. Track Back

With it a man works back to defend as if he were a very good defender.

- **Defensive Awareness counts as 99** when he is the man chosen to chase (`0x1404FEDC0`, `0x1405C0B90`, `0x140A54220`).
- **Pressing** (`0x140633940`): he may be the second man to press however cautious his team is. `0x1409677C0` does not hold him back either.
- **Marking** (`0x140528380`): he covers in situations where others do not.
- **Duels** (`0x1405C0630`): a defender with an awareness under 65 gets a wider reach near his own goal; a man with the skill does not (INF for what the
  change means on the pitch).
- **Computer players: yes.**

### 24. Acrobatic Clear

With it a man clears the ball with overhead kicks and stretched legs.

- **Kicks** (`0x1408217D0`): with the target behind him (more than 100°), the overhead kick kinds 67 and 68. Within 30° and with a ball above 65, kind
  131, or 134 with Heel Trick.
- **Accuracy** (`0x14083CC30`, `0x1408414A0`, `kick_error`): a clearance by overhead kick or high volley does not fly wildly upwards as it does without
  the skill (error in height 0.7 instead of 0.9).
- **Computer players: yes,** in any clearance that calls for it.

### 25. Captaincy

With it a captain keeps his team going longer before it tires.

- **Tiring** (`0x140512CD0`): PES compares the share of his stamina that a man has **used up** with a limit, and his play falls off once he passes it.
  The limit is 60 per cent, and 70 when the captain has Captaincy, so the men tire later. A team-mate with a certain value in his block can have the
  same effect (OPEN which).
- **Kick-off** (`0x140781B30`): a man with Captaincy or Fighting Spirit rouses his team 60 times in 100; others 20 times in 100.
- **Leadership** (`0x1415099A0`): it counts in the leadership number.
- **Computer players: yes.** It happens by itself.

### 26. Super-sub

With it a man is better after coming on as a substitute.

- **Abilities** (`0x14092AF10`, `0x14092B6FA`): once he has come on (INF: his entry is in period 1 to 4), his abilities are multiplied by 1.03 to 1.064
  from the table `0x142632F74` ([match logic](pes-re-matchlogic.md)).
- **The computer's coach** does not bring him on before the second half when it rearranges the team (`0x1405242A0`). From the second half on he wins an
  otherwise even choice of substitute (`0x140522970`).
- **Computer players: yes.**

### 27. Fighting Spirit

With it a man tires later and throws himself at low headers.

- **Tiring** (`0x140512CD0`): 15 points are added to his own limit of used stamina (see [Captaincy](#25-captaincy)), so he tires later.
- **Low headers** (`0x140829E80` at `0x14082AB2F`, `0x14082D2D0`): the stretched header kinds 11, 13, 20 and 21 at a low ball are tried only with it.
- **Kick-off and leadership**: as for Captaincy.
- **Computer players: yes.** It happens by itself.

### 28. No Look Pass

With it a man passes without looking.

- **Ground pass** (`0x1408238D0`, kick kind 115): on the run, under 13 m, at 19 km/h or less and turned 135° or more. It is not used for Cristiano
  Ronaldo.
- **Other passes**: kind 109 (`0x140824010`) for a direction of 60° to 120°, kind 110 (`0x140824550`) within 60°. Both have further geometric
  conditions.
- **First touch** (`0x14084F990`, `0x140726C80`): a few further animations, among them a sole trap of a slow ball.
- With Sombrero and the COM style Trickster, a standing turn goes fully backwards (`0x1407DDD10`). This needs command `0x1A`, which the computer never
  orders.
- **Computer players: yes** for the passes.

### 29. Penalty Specialist

With it a man's penalties stray less.

- **Scatter** (`0x1406B4000`, kick 54): the starting value is 0.4 instead of 0.5. The function is called from the man's own update (`0x1406E3210`) and
  from the code that reads a human player's controls.
- **Computer players: yes** (INF: that the first of these two calls is the computer's kick; it was not measured).

### 30. GK Penalty Saver

With it a goalkeeper is better at saving penalties.

- **At a penalty** (`0x140751FF0`, set piece number 6) one ability of the goalkeeper gets 15 more, up to 99. `0x1407457E0` also gives him a movement of
  his own.
- **Computer players: yes,** at every penalty against him.

### 31. Chip Shot Control

With it a man can chip the ball off the ground.

- **Kick** (`0x1408262B0`): kick kind 38, for a chipped pass or shot (sub-kinds 4, 6 and 11).
- **Accuracy**: 5 points more on a chip. It is also read for the ball's flight (`0x1408397A0`, `0x14083A735`).
- **Chipped penalty** (`0x1406B4000`): the scatter grows by 0.2 instead of 0.4.
- **Computer players: yes.** The computer chips from level 3.

### 32. Step On Skill Control

With it a man uses the sole of his boot to stop, turn and trap the ball.

- **Dribbling** (`0x1407BE200`, `0x1407C00F0`, `0x1407C6330`, `0x1407D6DA0`, `0x1407D8A70`): sole animations while dribbling and in feints.
- **The computer's dribble** (`0x142130C15`): on a turn of less than 120° it uses another way of dribbling. A dribbling ability of 80 or the COM style
  Mazing Run does the same.
- **Double touch** (`0x1407D9570`): the upgraded versions, see [Double Touch](#37-double-touch).
- **First touch**: the sole trap of a fast enough ball (`0x14084F990`), also read at `0x1408481B0`.
- **Computer players: yes,** mostly by itself.

### 33. Dipping Shot

With it a man hits shots that dip, and tries his luck from distance more often.

- **Kick** (`0x1408371A0`, kick kind 105): 3 times in 10, for a shot under 30 m, at under 22 km/h, when the ball may leave at 90 or more.
- **The computer** (`0x142120E60`, `0x14211FE20`, `0x14211B460`): the chance of the long-shot plan is 70 in 100, his Finishing counts 15 higher for a shot from a hard
  angle, the knuckle shot is cancelled, and he may shoot from behind the penalty-area line.
- **Free kick** (`0x140816DB0`): the ball dips. The skill is also read at `0x140721800`, `0x140698D10` and `0x14053C250`.
- **Computer players: yes.**

### 34. Rising Shots

With it a man is readier to shoot from distance and from tight angles.

- **The computer** treats it as it treats Dipping Shot (`0x142120E60`, `0x14211FE20`, `0x14211B460`): long-shot plan, Finishing 15 higher at a hard
  angle, no knuckle shot, long shots allowed.
- It is also read while he kicks (`0x1407205F0`) and at `0x14053C250`. With Dipping Shot it narrows the angle of kick kind 105 to 22.5°
  (`0x1408371A0`).
- **Computer players: yes.**

### 35. GK High Punt

With it a goalkeeper punts the ball high.

- **The punt** (`0x1409CE630`) is high. A computer goalkeeper without the skill can still order a high punt on his own (`+0x139A`, `0x142111DB0`).
- **Flight** (`0x140816590`): one value is used in place of 50 (INF: the angle).
- **Computer players: yes.**

### 36. Interception

With it a man reacts in half the time.

- **Reaction delay** (`0x1405027A0`, `0x14050303C`): it is halved in play for every man with the skill (the delay is up to 0.2 s plus a part that depends
  on his role, [duels and fouls](pes-re-duels-fouls.md) §1.1). A team value of 4 or more (`0x140A60340`) halves it as well.
- **Computer players: yes.** It happens by itself.

### 37. Double Touch

With it a man's double touch turns into a better one.

- **The plain double touch needs no skill.** Command `0x11` gives the kinds `0x3F`/`0x40` without asking for any (`0x1407D9F90`). The computer's dribble
  think unit, however, orders `0x11` only for a man with the skill (`0x142130EE0`, `0x142131652`), when he shields or dribbles and a point within 4 m
  ahead of him qualifies.
- **The upgrades** (`0x1407D9570`), by sector and speed:
  - kinds `0x81`/`0x82` with Double Touch;
  - kinds `0x83`/`0x84` with Double Touch, Step On Skill Control and Flip Flap. In two sectors to the side, within a distance of 4, Step On Skill Control
    is enough on its own;
  - kinds `0x73`/`0x74` with Scissors Feint, Cut Behind & Turn, Step On Skill Control and, in some sectors, Rabona. These need no Double Touch;
  - kinds `0x77`/`0x78` with Rabona and the other foot.
- **Plan** (`0x14211A800`): the chance of the computer's plan to break through is 70 in 100.
- **Computer players: yes** (command `0x11` arrived 0 to 32 times a match, measured).

### 38. Cross Over Turn

With it a man has one more turn and three animations of his own.

- **Turn**: command `0x1B` (family 2, `0x1407DBE90`; a man who also has Marseille Turn alternates it with `0x14`). Follow-ups: `0x1407DFAC0`,
  `0x1407D72C0`.
- **Animations** (`0x14081F790`): numbers 1150 to 1152 are used only with it (but not at speed classes 5 and `0x18`).
- **Computer players: rarely** (INF). No think unit orders family 2 or `0x1B`; the follow-ups and animations happen by themselves.

### 39. Long Range Shooting

With it a man shoots from farther out.

- **The computer's plan** for a long shot has a chance of 70 in 100 (`0x14211B460`), and its long-shot range reaches 27 m instead of 24 (`0x140698D10`,
  [carrier AI](pes-re-carrier-ai.md)).
- **One special through ball** (`0x14212BB00`): a team-mate without the skill can always receive it. One with the skill receives it only when he is
  running faster than 15 km/h within 45° or passes one other test (INF for the purpose: he is left free to shoot).
- **Accuracy** (`0x14071D770`): 5 points more for an instep shot from outside the box. The skill is also read at `0x14053C250`.
- **Computer players: yes.**

### 40. Through Passing

With it a man plays through balls more readily and more accurately.

- **The computer's plan** (`0x14211BB90`): the plan for a through ball accepts a runner within limits of 30 and 45 instead of 20 and 35.
- **Runs** (`0x14064B630`, `0x140975400`): through balls are scored for him.
- **Accuracy**: 5 points more on a through ball. It counts in the short-passing grade of §2.1.
- **Computer players: yes.**

## 4. Readers that change nothing in play

- `0x140601110`: priorities for runs by skill and playing style. Both of its tables are empty.
- `0x140A1BA10`: match statistics.
- `0x1408B9DE0`: a human player's shot only.
- `0x1409125E0`, `0x140912860` and the loops over the skills between `0x140B0000` and `0x140DFFFF`: menu screens (INF).
- `0x141465220`: answers "does he have skill N?" for a table of conditions read from data. What uses that table was not traced (OPEN).

## 5. What is open and how to settle it

Only a running match can show **how often** each place is reached with the skill, and whether the computer's orders arrive.
[skill_trace.py](../../tools/dev/skill_trace.py) counts this under the debugger gdb, in whole matches where every man of both sides has all 41 skills:

- every question "does he have skill k?", by skill and by the place that asks;
- every decision of the computer about a trick (dive, roulette, cut, sombrero, double touch) and how often the answer was yes;
- every command that reached the feint state;
- every kick kind that was taken;
- every reader named in section 3 that was entered at all.

```
TRACE_OUT=skills-7.txt gdb -batch -nx -x tools/dev/skill_trace.py --args build/apps/pes_match STATE "$PES_EXE" "$PES21_ROOT" \
  --home 757 --away 721 --home-file 757-all.team --away-file 721-all.team --seed 7 --one-match
```

`STATE` is a saved match state, and the two team files are the teams of the numbers 757 and 721 with all 41 skills given to every man.

Open:

1. The counts above. None has been taken yet.
2. Gamesmanship's dive: the conditions at `0x14212C817` to `0x14212C8A0`.
3. The copies of a man's block named in §2.1 were not followed.
4. Some of the geometry that decides a kick is named only by where `0x140833CD0` stores it, and the distance values of kick kinds 112 to 117 have no
   names yet.
5. Whether the scatter of a penalty (`0x1406B4000`) is used for a computer taker.
