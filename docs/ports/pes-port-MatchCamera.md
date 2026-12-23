# MatchCamera: PES's own camera, replay and changes of scene in Godot (23-12-26)

Tags: C = read in a capture, in a native run or in the instructions; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.

## 1. PES's camera moves inside the frame (C)

No call of the drawing is missing: `match::CameraListener` (`0x1404279B0`, frame node 16) runs the camera in every frame.

- **Views.** `*0x1437F4A08` is a list, `0x1437F4A10` its length. The last entry is on the screen (`0x141EAFDD0`): list end `+8` = last node, node `+0x10` = view.
  In play there is one view, the listener's; a replay and a goal's scene push their own (`0x141EAFBA0`).
- **View:** `+0` and `+8` the plugin that computes it (`InplayCamera`, `KickoffCamera`, `CameraShoot`, `FixDemoCamera`), `+0x10` its
  `cobra::rc::camera::CameraImpl`, `+0x18` the same values before the finish, `+0x24` move or cut.
- **`CameraImpl`:** eye `+0x10`, target `+0x1C`, up `+0x28`, near `+0x34`, far `+0x38`, vertical field of view `+0x40` (rad), aspect `+0x44`, moved `+0x58`.
- **Publish** `0x141EAF630(view)`, only for the view on the screen. **PES's own rule for a cut:** the eye went 4 m or more (squared distance against
  16.0 at `0x14259BE10`), or the owner set the byte `0x1437F4AA5`. `0x141EB01A0` writes the answer.
- **The drawing** copies `CameraImpl` to `fox::gr::Camera` and goes between two logic frames on a straight line: in seq28043 the eye's three
  coordinates and the field of view all stand at 0.346 of the way from the last frame to this one. In seq28044 they are equal bit for bit.

`pes::MatchCamera` carries these. `PesMatch::place_camera` interpolates the way the drawing does, never across a cut. A change of view is a cut too.
`PesBroadcastCamera` is no longer used by `pes_match.gd`.

## 2. The replay's people (C)

In a replay PES does not draw the match's men but its own objects. `game_mode::MatchListener` = `*0x1437F89E0`; `+0x138` = `match::Replay` while there is one.

| what | where |
|---|---|
| its view | Replay `+0x20` |
| ball | `*(+0x170)` = `match::ReplayBall`, position `+0x20` |
| 25 people | `+0x178 + 8k` = `match::ReplayHuman`, the men's order, officials last |
| place, heading, player number | `+0x2C`, `+0x44` (rad), `+0x54` |
| pose | `*(+0x1D0)` = `CharacterBonesRotTrans`; `*(+0x10)`: rotation and position, 16 bytes each, for joints 1 to 19. The body joint has none: it lies on joint 8 |

Checked: the replay at frame 3300 shows frame 1222 of the match: all 25 numbers equal, places within 3.4 cm, joints within 3.4 cm, headings within 0.025 rad
(the replay stands between two recorded frames). While the replay's view is on the screen, `MatchFrame.men` and `.ball` are the replay's.

## 3. Changes of scene (C)

`fade::CrossFade` (`0x142B9EB50`) and `fade::Wipe` (`0x142B9E938`) keep a copy of the picture. State `+8`: 2 the copy alone, 3 it goes; `+0xC` seconds,
`+0x10` elapsed. A cross-fade's copy goes with 1 - elapsed / seconds (`0x141F162D0`). `MatchCamera.kept` is that amount; the scene draws the last picture with it.
A wipe uncovers with a movie; the movie is not played, so its copy goes at once.

## 4. The scenes of the recording `match_11558.bin` (C)

|frames|what PES plays|camera|
|---|---|---|
|1 to 1424|play|in play|
|1425 to 3048|goal at 1425; scene steps 3, 4, 45. The scene's files are not served in this recording: PES waits for them|in play, standing|
|3049 to 3056|wipe|last picture kept|
|3057 to 4348|replay of the goal, three shots, 3057, 3705, 3965; cross-fade 3699 to 3718|`CameraShoot`|
|4345 to 4404|wipe; the men are placed, ball on the spot at 4381|last picture kept|
|4405 to 4532|kick-off|`KickoffCamera` (from 4399)|
|4533 to 10847|play|in play|
|10848 to 10860|wipe|last picture kept|
|10861 to 11518|replay, one shot|`CameraShoot`|
|11515 to 11558|wipe; corner, ball placed at 11543|in play|

The set pieces and the goal at 2267, 4163 and 6976 named in `pes-port-MatchLife.md` belong to another run (`play.sh`, another float library).

## 5. A goal's scene and its files (C)

PES asks for a scene's files when the scene starts and waits without them. Its reader makes a handle for a path (`0x1414A8790`); a worker thread reads
(`0x1414A9280`, handle `+8` = 2) and unpacks it (`0x1414A8F10`, `+8` = 5). `pes_match STATE IMAGE PES_ROOT` runs both stages between two frames and
answers the six CRI calls from the install. `PesMatch` passes the library's root. A file the install lacks is never read, so PES goes on without it.

The goal at 1425 then asks for `goal_celebrate_0130_{mayaL0x,base}.fdc`, `goal_celebrate_0079_{mayaL0x,base}.fdc` and their four `.gani`. What follows moves:

|frames|what PES plays|camera|
|---|---|---|
|1425 to 1650|the goal|in play|
|1651 to 2031|the goal's scene|`FixDemoCamera`, behind the goal|
|2032 to 2033|its end|`FixDemoEmptyCamera`|
|2044 to 3336|replay, shots at 2044, 2692, 2952|`CameraShoot`|
|3337 to 3628|wipe, the men are placed, kick-off (ball on the spot at 3605)|kick-off|

- The layer behind `match_11558.bin` lacks functions only a scene reaches (from `0x14213A180` on). `pes_match` says so and plays without scenes. The seeds were found by stepping
  20 frames of the scene natively; translated with all they call they are 3,449 functions, most of them parts of others.
- The library's operation object came from a heap `pes_match` does not attach; it takes it from its own.
- `native_replay.py --files` took the path for the handle (`0x1414A89E0`, rcx) and so never read a file; it now hooks `0x1414A8790`, whose rcx is the handle.

## 6. Proof

- `CameraImpl` in the native run against `pes_match` over 11,558 frames: every value equal bit for bit, but frames 3056 and 10860. There the replay's view
  is up and holds nothing yet, under a wipe; the last picture stays.
- In play against `pes-re-camera-live.md` section 3: eye x over target x 0.938 (live, settled: 0.9375); near 0.9 and far 4000 as live. The frames whose eye
  is nearest to the four live samples (0.1 to 2.5 m away) have a field of view of 23.46, 23.66, 23.83 and 23.67 degrees (live 23.31, 23.56, 23.68, 23.62) and
  an eye height of 19.00, 18.77, 19.61 and 19.41 m (live 19.13, 18.67, 18.85, 18.94).
- With the files, 5,529 frames through goal, scene, replay and kick-off: the camera is again PES's bit for bit, but frame 2043 (the replay's first, as above).

## 7. OPEN

1. The scene's own people: 24 `FixDemoHuman` (`0x142BB1048`). The match's men are drawn in their place; whether PES hides them there is not read.
2. A wipe's movie, `fade::ColorFade` (not used in this recording), depth of field, the net's shake in a replay, the replay's banner.
3. The match ends 16 frames after a corner's ball is placed (frame 11559 without scenes, 5530 with them): the layer reaches PES's virtualised code
   (`0x14415D4B5`, then `0x159FE15BE`). Not a matter of the camera.
4. The officials' records in a replay are in `MatchFrame.men` 22 to 24; the scene draws them when it draws officials.
