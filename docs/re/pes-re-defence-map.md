# Where PES 2021 decides how it defends

One page: which function asks what, who calls it, and which numbers of dt18 it reads. **OBS**: decompiled and seen in the call graph. "By hand": replaced in this repository
and proven against PES's own (`src/pes/...`). Readers of dt18 values from the atlas (`docs/atlas`).

## Every frame, for a team

```mermaid
graph TD
  T["1404F6C30 team tick"] --> D["140535C60 defence of a team"]
  D --> M["1405346E0 who marks whom"]
  M --> M1["140531810 the man on the ball · by hand: defender_press"]
  M --> M2["1405325E0 whom to mark · defenceMark"]
  M --> M3["140530320, 14052F720, 140532F70 who takes him"]
  D --> F["140536210 who faces the carrier · by hand: defender_press"]
  D --> S["140634470 the second man · by hand: defender_press"]
  D --> C["1406315B0 the two covering men · defenceCover, defence.maxWaitTime"]
  D --> L["1405F9EB0 the last line"]
```

## Every frame, for a man

```mermaid
graph TD
  A["140928FC0 a man thinks"] --> B["1409F4DB0 his command"]
  B --> R["140A06DD0 first reaction that says yes · reaction.thinkWaitTimer"]
  R --> R1["14096F870 tackle"] --> R1a["140970E40 may he · by hand: defender_tackle · tackle.check_SaftyRate_*, trap.touchAfterSec_defenceKeep"]
  R --> R2["140971B60 slide"] --> R2a["140971BA0 may he · by hand: defender_tackle"]
  R2a --> R2b["140972870 / 140973000 does it reach the ball"]
  R --> R3["140A08EA0 block · block.press.*, block.touchAfterSec.*"]
```

## Every frame, for the goalkeeper

```mermaid
graph TD
  G["142104C90 the goalkeeper thinks"] --> G1["142115100 does he come out · by hand: keeper_rush"]
  G1 --> G1a["142115620 a man has the ball · 1421162C0 nobody has it"]
  G --> G2["142112A50 what he does · by hand: keeper_save · gk.anime.collapsingElapsedTime"]
  G2 --> G2a["142113390 a man has it · 1421139A0 nobody has it · 140586A10 catch, punch or push"]
  G2 --> G2b["140582E10 can he catch, punch, scoop · 14058EC10 snap · 140585020 clear · 14058F600 block · 140588CA0 late block"]
```

## What the reports had wrong

| report | said | is |
|---|---|---|
| pes-re-defensive-shape, -defender-decisions | team `+0x255`: steered by a human | the team has the ball; written by `1404FE9C0` alone (setter `140A428D0`) |
| pes-re-press-coord | field `+0x14`: half the width of the box | half the width of the goal area, 9.16 m; the box is `+0x1C`, 20.12 m |
| pes-re-press-coord | one team record | two: the orders of the last frame stand in the match's record (`140A62960`), the new ones are worked out on a copy |
| pes-re-defender-decisions 3 | the slide wants an angle of 11 to 22 | a speed towards the ball of 11 to 22 km/h |
| pes-re-defender-decisions 2, 3 | team-mates and opponents within 100 m | 100 square metres: 10 m |
| pes-re-defender-decisions 2 | the "team-sheet flag" that takes the boldness away | the first byte of the man's record: his cards |
| pes-re-goalkeeper 11 | `0x49` unknown, `0x4A`, `0x4B` punches, `0x46` parry | KP_TACKLE, KP_SCOOP_OUT, KP_SNAP_UNDER, KP_DEFLECT (PES's own table at `1434A4D50`) |
| pes-re-goalkeeper 11.4 | `0x81A1` a state of the ball | the number of a player, 33185 |

Not certain: what ball events 8 and 11 are, team byte `+0xB8A2`, and which of the goalkeeper's places of meeting the ball (`+0x1408`, `+0x1414`, `+0x143C`) is which.
