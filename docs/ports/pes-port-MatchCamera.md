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
A wipe uncovers with a film: section 11.

**Who ends it (C, instructions; the run is INF).** Fades lie in the manager `*0x1437F5CA8`, three channels. 0x141F15F00(manager, seconds, channel, force) lets the kept picture of a
channel go. Among its 21 callers are functions of the match's director (0x140448E50 and 0x1404491D0, called by its script 0x14044C880; 0x1404489D0), the replay (0x1420B2F95) and the
owner (0x141FD2520). INF: after a walk-out it is the director's, which needs the match to play: owner state 0x10. State 0x0F (0x141FD5613) passes on when `owner+0xD6` is 0 and the match's load stands at step 29
(0x1D). The two other tests there: 0x1420CA690 says whether the models of the 2D screens are loaded (`+0x110` above 1; it is not the titles' sequencer), and `call [rax+0x88]`
belongs to a branch for `owner+0xD4`, which is 0 in the captured match.
A walk-out pushed into seq28042 stays in 0x0F for ever because that state has `owner+0xD6` = 1 (address 0x3219D26), so nobody releases the wipe. In a match PES loads itself 0x0F
lasts one frame.

The kept picture is the 3D one alone: `pes_match.gd` draws the last scene once more without its 2D layers and keeps that.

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
|3337 to 3570|the scene the replay ends with: Replay `+0x350` = `FixDemoReplay`, laid out as `FixDemoMatch`; the same five men, everybody else hidden|`FixDemoCamera`|
|3569 to 3628|wipe, the men are placed, kick-off (ball on the spot at 3605)|kick-off|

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

## 7. Who is drawn, and how (C)

Every man PES draws, of the match, a scene or a replay, is a `draw::util::Human` (`0x142612F98`): match man `+0x7D0`, `FixDemoHuman` and `ReplayHuman` `+0x48`.
All that stand for one player share one model, `Human+0x148` = `CharacterImpl`; its byte `+0x25` says whether PES shows it.

- **A goal's scene takes its men's models over from the match; the match goes on with the others.** Director `*0x1436F3F88` `+0x1E0` = `FixDemoMatch` (0 when no
  scene plays), `+0xE0` = `FixDemoMain`, `+0xC70` to `+0xC78` = its list of `FixDemoHuman`: 5 men in the scene at 1651. The other 19 `FixDemoHuman` stand idle.
- `FixDemoHuman`: position `+0x08`, heading in degrees `+0x14`, player number `+0x374`, plays `+0x41A`.
- Finished poses: `Human+0x150`, manager, `+8` = a ring of 7 sets (sets `+8` to `+0x10`, the next to be written `+0x20`; the newest is the one before it). A set is a
  `CharacterBonesRotTrans` as in section 2.
- Hidden: the officials from 1652 to 2034, the beaten keeper from 1651 to 1884, the scene's men in 2032 to 2034, everybody in 2039 to 2043.

`MatchMan.present` is that byte in play, scene and replay; the scene's men stand in their players' places in `MatchFrame.men`.

## 8. Hands and faces (C)

What moves a man's face and fingers hangs at match man `+0x938`, `FixDemoHuman+0x58`, `ReplayHuman+0x118`: `+0x40` a ring of 7 faces (31 bones, the order of
`face_render_skel.ask`), `+0x48` a ring of 14 hands, the left then the right one of each frame (an assistant's flag grip `hatanigiri` is in the first). A hand has 20 bones
in the order of `hand_anim_skel.ask`, against the wrist; the right hand is stored as a left one.

`MatchHands` carries the fingers. Their bone frames follow from the resting hands in memory, which are the clip `normal2` (`joint_pose.cpp`). With them the referee's
hands are `normal2` within 0.15 degrees, an assistant's left hand `hatanigiri` within 2.8, four of the five scene men's `relax` or `soft_amanigiri` within 5.1. GF
rested all hands in `normal3`.

## 9. Proof of 7 and 8

- `pes_match` at frame 1800 against PES's native run with the same files: the hips of all five scene men, put into the world with their place and heading, equal
  PES's own world joints (`FixDemoHuman+0x7C`) to the millimetre.
- `pes_joint_pose_test`: fingers hang on their parents, the right hand mirrors the left.
- The scene starts at 1651 in both, 226 frames after the goal. Files are read between two frames, so none is lost to reading. INF: PES itself waits as long; no live
  goal was timed.

- All frames of both scenes (615 a man): 15 of PES's own world joints per man against ours: 0.0000 m apart, no exception. No joint is lower than 8.7 cm (ankle or toe).

## 11. The wipe's film (C)

- The settings lie at `*(*0x1437F5CF8 + 0x10)`: the film's path at `+0`, a word at `+0x20` (0: the kept picture goes evenly) and `+0x24` = 6: the kept picture stays until the
  film's picture 6, then goes in the fade's time (0.5 s from a replay `0x1420B2B70`, 1.0 s before a kick-off).
- The film: `movie/fade/WEPESwipe_hd.usm`; the cups have others beside it (`UCLwipe`, `EUwipe`, `ENG1wipe` ...). 1280x720, 60 pictures a second, 2 s, an MPEG-1 stream for the
  picture and one for the transparency (`src/pes/usm.hpp`). It hides everything from its picture 33 to 78.
- The streams carry TMPGEnc's mark `TMPGEXS`: the intra DC has 11 bits, not MPEG-1's 8. Read without that the picture is noise. `src/third_party/pl_mpeg` has the change; against FFmpeg's
  pictures the mean difference is 1.5 of 255 (the two colour conversions round differently).
- `MatchCamera.kept` falling from 1 to 0 at once is a wipe that starts to go; a cross-fade passes what lies between.

## 10. The stadium (C)

PES's scene cameras stand on the stadium's own stands, so the match has to be drawn in PES's stadium. Its number: `sys::PreReadStadium`
(RTTI) at `[0x1437050C8]`, `+0x08` (u32); `pes-re-stadium-cloth-vfx-opens.md` 1.5 took that object for a team slot. Here it is 33, and the
capture holds `audiarea_st033`, `light_st033` and `hit/stadium/st033`. In stadium 29 the shot of the crowd after the second goal (eye -92.4,
16.8, -12.8, looking outwards) stands under the seats: a black picture. `pes_match.gd` builds PES's stadium unless `--stadium N` is given.

## 11. The entrance: PES's scenes before the match

C, from the native run of `seq28042` with the owner put into state 14 before frame 30; our C++ plays it to its end (7,000 frames). The
camera equals the native run's bit for bit on the 2,024 frames compared.

- **To start it:** three words at one frame: owner `+0x28` = 14 (byte, `+0x29` = 0 with it), `+0xF4` = 0. As lines of `start.txt`:
  `at 30 3219c78 e` and `at 30 3219d44 0`. It needs nothing of states 0 to 13 but a match at step 6 or later.
- State 13 decides in PES: byte `+0x6D` of `0x14041B640(owner+0x1AE20)` = 1 goes to 14, else to 15. State 14 is `0x141FD0320`, its step
  the byte `+0x29`: 1 waits for match step 6; 2 builds `FixDemoEntrance` (`0x142C701F8`) at owner `+0x18F38`; 3 starts it and waits until
  it is loaded (scene `+0x1D8` = 4); 4 waits for the screen fade and shows it; 5 and 7 play it (5 while the match's load has not reached
  step 29); 8 ends it. Then 15, 17, 16: play.

| native frame | files (`ent_*`) | what |
|---|---|---|
| 64, 226 | `001_view_st000` | the stadium: corner flag, long view |
| 548, 683, 818 | `007_passage01`, `obj_passage01` | both teams in the tunnel |
| 983, 1091 | `009_st033_cmn` | the walk-out behind the officials; the stadium |
| 1253 | `011_st033` | wide view |
| 1418, 1745, 2072 | `016_club_home`, `016_club_away`, `018_cmn_all` | the rows |
| 2072 to 3966 | `017_cmn_home` | team pictures |
| 3966, 4293, 5053 | `020_order*`, `022` | spreading out, the teams from above |
| 5813 to 6248 | `023` | faces, the kickers at the ball |
| 6359 | | play |

- **The cut waits for all its files** (`0x141F5B6E0`); after 3,600 frames the scene gives up and the match goes on.
- **The drawing loads a cut's lights.** `light_config.xml` becomes a `LightPackage`; a render command starts its load and the drawing steps
  it (`0x1419C9450`), so `LoadLightTask` never ended here. `apps/pes_match_drawing.cpp` answers "loaded", as PES does for a package without
  data (`0x1419C95BF`). The lights themselves are not drawn: the tunnel has the stadium's light.
- Two more render commands write through the block the graphics allocator refuses (`0x1419C8CB0`, `0x1419C9380`): added to `stubs.json`
  `141957C50`; the frame layer has to hold these two translated again, or the entrance stops at its first tunnel cut.
- **Objects** (`apps/pes_match_objects.cpp`): `FixDemoMain` `+0x10` is the cut's `FixDemoCutFile`, its `+0x48` a map slot -> `ObjectData`
  (`+0x38` the `FixDemoObject`: `+0x08` place, `+0x14` rotation); the records with model and skeleton are in the map at `FixDemoMain`
  `+0xB48`. Those without a skeleton are drawn: the tunnel, staff that stands still. Those with one are not: flags, camera crews, press.
- **The set replaces the stadium.** The Env records (map at `FixDemoMain` `+0xAF8`) begin their flags with `stadiumDisp`: 0 in the
  tunnel's file, 1 in all the others.
- **Balls.** An object of kind 2 (record `+0x1A8`) is a ball and names no model: PES draws it with a `draw::Ball` of its own
  (`FixDemoObject +0xC8`), beside the match's ball; INF: in the match's ball model.
  - Place: its update (`0x141F828F0`) starts from the record's place, turns and moves it by the man's joint or the object it hangs on
    (record `+0x1B6`: 1 a man, 2 an object; `+0x1B7`: which one; `0x141F3D820`), then by the cut's offset and by its own clip's last joint.
    The result is `*(+0x88)`, its turn `*(+0xA0)`. `+0x08` holds only the record's own place: for a ball in a hand, centimetres.
  - Shown: `draw::Ball +0x14`. PES sets it at the cut's start and end and by the cut's display times (timing type 0x16). In the six cuts
    with two balls these times show them one after the other.
  - The match's ball has the same switch (`match::Match +0x7B0` `match::BallControl`, `+0x20` the sim ball, `+0x2B8` its `draw::Ball`; set
    each frame by `0x14086D570`, at the sim ball's `+0x64`, which is where the frame has it too). Read in eight matches: while a scene shows
    its own ball PES leaves this switch on and puts the match's ball at z = 100 m, off the pitch. In one time-up scene both were switched on
    on the pitch for one logic frame, the one before the match's ball moves away.
  - The frame holds the match's ball with its switch, and each scene ball PES shows.
- **Other objects without a skeleton** (the tunnel, standing staff, and what hangs on a man or object: a bottle, a TV camera, a cup, a
  notebook) are placed the same way: PES draws their `draw::DemoObject` (`+0xB8`) at `*(+0x88)`, turned by `*(+0xA0)`, while its switch
  (`+0x14`, `0x1423E27F0`) is on.
- Textures of these objects: `/Assets/pes16/demo/...` in a model is `common/demo/...` in the install.
- The match's clock runs on under it, because this capture is in the middle of a half.

## 12. Unlit materials (C)

PES's `fox3DFW_Constant_NDR` and `ConstantSRGB_NDR` pixel shaders (`fox3dfw_constant_ndr.ps`) add the texture to the picture without the
exposure every lit shader gets. Here the post chain exposes the whole picture (2^-14 to 2^-7), so they came out black: a man's wings, halo
and robe (boots pack `k0602`), a stadium's shells. `PesPostEffect` now hands the inverse of its exposure to `pes_constant.gdshaderinc`
(`pes_unlit_scale`), a frame or two late. `_LIN` textures are taken undecoded. PES's fog on them is not drawn; on people they are cut out
at alpha 0.5 where PES blends (its depth state is not read).

## 13. OPEN, with the next step

1. **Faces.** The bones are found, not sent: GF's characters have no face bones (`skf_*` is bound to the head). Next: 31 bones under the head in `pes_character.cpp`, and
   their bind frames, as for the fingers, from a face at rest.
2. **The wipe's end.** `pes_match` ends a wipe 0.25 s after it began to go, PES when its film is over (about 2 s): `0x141F17110` asks `0x14149D370` (plays), `0x14149D130` (over)
   and `0x14149CBF0` (which picture) of a player nothing drives here. What waits for the end (recording, step 0x14044B5F0) starts 1.7 s early. Next: answer the three from a clock.
3. **`fade::ColorFade`** did not run in the recordings: amount as `0x141F162D0`; the colour's field is not read. **The replay's banner** is not looked for.
4. One scene man (74910) has a hand no single clip explains (22 degrees): INF a blend of two.
5. The goal at 1425 was looked at from the ball in the net to the kick-off at 3630; no film of live PES with these men exists to lay beside it. Depth of field and the net's shake are not drawn.
6. **The entrance's moving objects** (flags, camera crews, press; records with a skeleton) and the tunnel's own lights are not drawn. Next: the
   finished pose of a `draw::DemoObject` (`FixDemoObject` `+0xB8`), as for the men.
7. The entrance starts from a capture in the middle of a half: clock and score run on under it. In a match loaded from its start it needs state 13.

## The replay after a late card (C, seen)

A card kept back for an advantage is shown at the next stoppage (step 6), and PES's step 0x20 (`0x14044AF70`) then asks for a replay of that foul (0x105000C). At its end
(`0x1420BC650`) the recorder puts the recordings back (`*0x1436F5118`, function `+0x40`), and one packed meanwhile is unpacked by two threads of PES (`*0x1437F05F0`,
`*0x1437F05F8`, loop `0x141B3A100`): the first begins a job, the second does its work. `pes_match` has no threads, so that replay never ended and the match stood still.
`apps/pes_match_jobs.cpp` does the threads' work when PES asks whether a job still runs (`0x141B3BD20`).
Seen: 741-707, seed 1712141912, the foul of frame 23108 made a red card: late yellow at 28809, its replay from 29139 to 29424, then the change of the hurt man and play.
