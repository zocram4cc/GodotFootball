# ManDetails: the ball's turn, the hands and the faces in PES's match (23-12-26)

Tags: C = read in a capture or in the instructions; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.

## 1. The ball's rotation (C)

`draw::Ball` (vtable `0x142B8B9B0`) is placed by `0x141EBE030(draw::Ball, position, rotation, alpha)`, the rotation a quaternion x, y, z, w. Its callers:

| when | call | position | rotation |
|---|---|---|---|
| play | `0x14086D653` | sim ball `+0x64` | sim ball `+0xE0` |
| replay | `0x14217CF1C` | `match::ReplayBall+0x20` | `+0x2C`: `0x14217C9B0` turns it between two recorded ones |
| a scene with a ball of its own | `0x141F82E3A` | `*(+0x88)` | `*(+0xA0)` |

`MatchFrame.ball_rotation` takes it from `match::registry::BallInfo` sample 0, `+0xC8`, beside the position at `+0xBC`, and in a replay from `ReplayBall+0x2C`.
In the capture sample 0 holds the sim ball's position, and its rotation within 0.0002.

Proof:
- The matrix PES drew the ball with (`cobra::rd::SceneBallNode+0x40`) is the sim ball's position and rotation in seq28044: 0.0000 degrees and 0.00000 m apart. In seq28043 the
  drawing stands between two logic frames, as the camera does there (`pes-port-MatchCamera.md` 1). `PesMatch` goes between two frames the same way.
- Over 110 frames on the ground the ball turns about up x velocity (cosine 0.998, median) and by velocity / radius (0.991, median).
- The other 42,984 bytes of each of 1,000 frames from seq28042 on are what they were (not compared: the overlay's time in ms and build name).

OPEN: a scene's own ball (the third call) is not in the frame, neither its place nor its rotation.

## 2. The hands (C)

`MatchHands` (`pes-port-MatchCamera.md` 8) is read from the object PES itself puts the fingers in: match man `+0x938` and `AnimePlayer+0x3AE0` are the same one. Its left
hand's choice is at `+0xB0` and the right one's at `+0xE0`: up to 4 of the 162 hand clips with weights (`pes-re-animselect.md` 11.4).

**In play PES does not move the fingers.** All 25 men are asked for their hand clip in every frame (`0x1406F82F0`), but `0x141EB9A30` only notes the clip and its time, for the
replay. The hands are worked out (`0x141EBBB20`) and handed to the drawing (`0x1409253C5` to `0x14092542F`) only

- for every man while the period is 9 (match info `+0x1168`; INF: the penalty shoot-out), or
- for one chosen man while match info `+0x137C` is set.

Seen: 0 of 2,250 requests worked out in 30 frames of PES's own code from seq28042, and all three live captures hold every player's hands at rest (`normal2`), the assistants' left
ones around the flag. A replay (`0x14217F2F0`) and a scene (`0x141F7E183`) always hand them over. In 3,700 frames every drawn man (85,457) has his hands in the frame.

The drawing gives a set of hands back when it has read it, and PES's call for the next one (`0x14195D080`) goes without when it is still out. `pes_match` answers for the drawing,
as it did for the bodies (`0x14195D010`). With the period word forced to 9 in a debugger PES got 5,474 of 10,349 sets before and all of them now. The recorded 3,700 frames are the
same bytes with and without it.

OPEN: a real shoot-out was not run. With the word forced, PES's choice reached its controls but the poses it handed over stayed at rest. Next: a state saved in a shoot-out.

## 3. The faces (C)

**No man of this match has a face made from edit data.** All 25 heads in the capture carry PES's real-face flag (`HeadProperty+0x68` = 1, `pes-re-face.md` 2.1), 74908 and 74910
too: they wear the packs of other players, 114624 and 7511. The number is in the 72-byte appearance record at `+0x08` (`MatchPeople.look`), 0 for a man who wears his own.

`0x141EC4560` puts that id in place of the man's own for

- the face pack: `face/real/<id & 0x800BFFFF>/#Win/face.fpk`, if the file is there (`0x141EC4762`, `0x141EC53D0`), with the pack's `arm_bsm`;
- the boots list, when the record names no boots (`0x141EC48F1`).

`pes::WornId` is that rule. Bit 18 of the id, or no pack, means a face from edit data (section 4).

A face pack made by PES brings the collar's shade on the neck (`collar_ao`, a decal) with a dummy texture. PES binds `collar_%03d_alp` of the worn collar (`0x141960A70`); GF
drew the dummy, a white neck.

`face_diff.bin` in the pack says where the eyes and the mouth, which all heads share, sit on this one (`0x141A76E70`, `pes-re-face.md` 2.4). `pes::FaceDiff` reads it:

- each eyeball moves with its bone (records 6 and 7, in the head bone's frame) and is scaled about it (`+0x08`). The common eyeballs are centred on those bones to 0.1 mm across
  and up;
- the mouth moves by `+0x3C`. PES holds the same numbers for these men in the capture: 7511's 0.0018, 0.0015, -0.0164 m at `HeadUnit+0x100`, in the head's frame;
- a pack's own `oral.fmdl` takes the common mouth's place (`0x141A7B020`), at the same spot and with the same offset. GF drew both;
- packs without a face send eyes and mouth 20 m down. 8 of the 14 packs looked at do; GF drew them loose on billboards and helmets.

The lids' shade on the eyeball (`pes3DFW_EyeOcclusion`) is blended by its alpha, no longer cut out.

OPEN: the eyes' rest rotation (`+0x14`, `+0x20`, up to 7 degrees) and the eyelids' angles (`+0x2C`); the second needs the face's bones on the rig (`pes-port-MatchCamera.md` 13.1).
OPEN: a thin bright rim along the lids, seen from under a metre. It is neither the eye shade nor the eyelashes: both were drawn another way and it stayed the same.

## 4. A face from edit data: not built, the plan

A man without a pack still gets a team mate's. The files and the recipe are in `pes-re-face.md` 3; the record's fields in its section 4. Steps, each to be looked at by itself:

1. `common/facial.fmdl`, `neck.fmdl`, `eye.fmdl` and `mouth.fmdl` on the head, no shape: base texture `montage/face_skin/FaceSKIN<colour><type>Montage.ftex`.
2. The shape: `Skin_<colour>_<type>.bin` and the seven `FaceParts*.bin`, chosen by the record's types (request fields `+0x20` to `+0x44`, `0x14198ED30`), laid over the
   1,600 vertices through `parts.bin`. The blend is INF: check it against a head PES built.
3. The lattice `skull.bin` with the 27 sliders (table `0x143516EE8`, `0x1419D9B50`): OPEN how a slider becomes a movement.
4. Hair `face/edithair/model/<name>`: OPEN how the record becomes the name. Next: who writes `HeadProperty+0x30`.
5. Eyebrows, beard, wrinkles: blended on the GPU (`FacialTextureBlender`), not decoded.

What is missing first is a reference: no capture holds a head with the real-face flag 0. One of a match with such a man answers 2, 3 and 4 at once.
