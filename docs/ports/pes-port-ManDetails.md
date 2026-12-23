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
