# MatchPeople: how PES dresses the 25 men, read in its match (23-12-26)

Tags: C = read in the capture or in the instructions; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.
Code: `pes::MatchPeople` (`src/pes/match_frame.hpp`), `ReadPeople` (`apps/pes_match.cpp`), `PesCharacterBuilder.build_player` / `build_official`.

## 1. Where it is (C)

| what | where |
|---|---|
| the four kits | `*(*0x1437F5C08 + 8)` = `draw::util::Uniform::Impl` I: kit ids at `I+0x10`: home, home keeper, away, away keeper. Id = team << 14, keeper << 7, index |
| the teams' competition codes | `I+0x20`, `I+0x24`; the officials' kit asks with the code when both are equal, else with 0xFFFF |
| shirt number | man `+0x7C` |
| appearance | `*(*0x143705E10 + 0x60) + 0x50910`: 72-byte records sorted by player id (`pes::AppearanceRecord`): boots, gloves, sleeves, socks, tail, skin |
| print name | `*(*0x143705E10 + 0x48) + 0x30`: 0x17C-byte player records sorted by id, the name at `+0x45`, 61 bytes |

Checked against the 25 live `UniformUnit`s: number, glove, socks, tail and sleeves of all 22 players agree, and so do the names compared; one man
whose stored name has 2 bytes has an empty one live (OPEN).

- **Sleeves.** Body `+0x08` bits 8-9 are a long-sleeved top under the shirt. With it the shirt's own sleeves are short (0x141AD9810). The top
  itself (`common/inner*.fmdl`) is not drawn: its colour comes from a table not decoded yet (OPEN).
- **Gloves.** The glove id is the record's, for keepers and players alike; the glove pack takes the place of the bare hands. A glove whose `arm_mat`
  names a texture of its own keeps it: the officials' live gloves bind the body's, not the arm skin.

## 2. The officials (C)

- Ids: man `+0x20`. Face `face/real/referee%03d`, boots and gloves `k/g(9900 + id)`, long sleeves, short socks, shirt in, no shirt part.
- Kit: 0x141EA2160 names `referee_<category>_<n>.bin`; n is 0x14152B2C0's pick (the colours of `RefereeColor.bin` against both teams' shirts). PES
  keeps no copy of n, so `pes_match` calls the translated 0x14152B2C0 once. Its answer is DEF_2, and `referee_2` is the only officials' texture loaded
  in the capture. It needs `pow` (import slot 0x1425301E0). 3,000 frames after it equal the recording made without it.
- Watch: `common/referee_prop.fmdl`, all three. A mod can make anything of it: here it is a ring on the ground, its vertices on the bone `static`,
  the render skeleton's root at the man's feet (INF: never animated).
- Flag: each assistant has four `CharacterClothPropUnit`s (open and closed, left and right); `+0xB4` = visible, 1 only for the open flag in the left hand.
  Its world matrix is the left hand's skinning matrix times the hand's rest rotation in `body.skl`, its bones rest as in `referee_flag.skl`.
  The left hand's finger pose is `hatanigiri` (`pes-re-animselect.md` 11).

## 3. OPEN

1. The flag's cloth is stiff: PES simulates it (`CharacterClothProp`, vtable 0x142AB71D0).
2. The flag stays in the left hand: the event that moves it (`TYPE_REF_FLAG_L/R`, `+0xB4`) is written by the drawing, which does not run here.
   Whistle, cards, notes and pen wait for the same events.
3. The captain's armband (unit `+0xD4`) and the accessory slots (inner top, high neck, tape).
4. In the capture the hand of the drawn body is up to 7 cm from the animation's joint. Not explained.
