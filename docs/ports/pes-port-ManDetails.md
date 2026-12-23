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
