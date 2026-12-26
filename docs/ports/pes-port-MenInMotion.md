# Men that freeze or flicker, and the white line round cut-out models (26-12-26)

Both were reported by the owner and both stay **open** until he says they look right.

## 1. Freezing or flickering players: no fault found in this version

### In the frame stream

`tools/dev/match_frames/pose_faults.cpp` reads whole matches. Four matches to the final whistle (249,473 frames, 155,785 of them play, 3.9 million man-frames
of play; computer against computer, three substitutions ordered in each):

| in play | cases |
|---|---|
| pose still while the man moves | 0 |
| pose still while he stands (3 frames or more) | 0 |
| pose held one frame in a motion | 0 |
| legs still while he runs | 0 |
| hips more than 0.5 m from his place | 0 |
| a man gone and back where the picture shows it | 0 |
| pose there and back | 50 (median 1 to 3 degrees, largest 62) |
| pose jump in one joint | 51 (45 of them the referee and assistants) |

In replays and scenes: a man stands still 40 times, under half a second each; 97 + 14 times there and back; 6 + 8 jumps. All 25 jump in place together about
40 times, which is the replay going back in time.

Men do vanish for 3 frames at changes of picture, several at once, always while the kept last picture covers them or the camera cuts, so nothing shows it.

A made-up stream with one fault a man is counted rightly: still while moving, held, there and back, jump, gone and back, legs still. The hips case was not made up
(it is `men_in_place.cpp`'s rule).

### In the viewer

A temporary probe read back, a picture later, the bone transforms the renderer had been given, for every mesh of every man, and held them against the frame.
Match 701 against 702 up to frame 12,246 with 60 pictures a second (first half, goals' replays): 6 of 300,000 man-pictures were off, by up to 0.24 m and 0.04
degrees, all at the start of a scene or of a replay (probably the straight line between two far poses, which is not the joints' arc). A shorter run at 165 pictures a second: none.
The viewer has no levels of detail. The one mesh that does not follow the pose is the officials' watch, meant to (below).

### Which pose is drawn

For the match's men the program sends the animation controller's pose. Held against the ring of finished poses PES's renderer takes from (match 728 against 715,
4,300 frames): in the frames with the men shown they agree within 5 degrees, but for the three officials in one frame (2517). The referee's 47-degree jump at
frame 4191 is in PES's own ring as well. That one jump is PES's; the others were not traced.

### What is not shown

- **No "before".** Taking PES's who-touches-whom call out of `__wrap_anime` changes the match but no longer brings the old freezing back: three more whole matches
  (211,108 frames) also had 0 in every "still" row and no hips off. So no formerly faulty moment could be filmed, and the detector has not caught the old fault
  itself. The state the matches start from already holds PES's physics, so that code path may not run at all; not checked.
- Not covered: the viewer in real time (only fixed picture rates), extra time and shoot-outs, other stadiums, the viewer in other matches than 701-702.
- Seen in passing: a substitution builds the new man inside one picture, 0.15 to 0.5 s (`_dress_men`, `pes_match.gd`). The whole picture stands then, ball too.

**Next:** the owner's verdict on a new film. If he still sees it, ask which film and at what time, turn that into a match and a frame, and look at that man there
with `pose_faults -v`.

## 2. White line round cut-out models: nothing changed yet

Known:

- The ring under the referee is `common/referee_prop.fmdl` (mesh `judge_watch`, one quad of 1.5 x 1.5 m, `fox3DDF_Blin`, texture `cup_logo`), worn by all three
  officials and lying flat at their feet, not posed.
- It is drawn as `pes-port-HandsAndHair.md` 5 says: lit, its alpha tested against an 8 x 8 tile of the screen, then FXAA. The tile's values and the factor
  (`cb0[0].w`, taken as 1) are assumed, not read.
- That section's "the white rim is PES's too" rests on a picture in which the referee's ring is 40 x 16 pixels. It does not settle it; do not rely on it.
- PES's stored mip levels are loaded as they are; missing tail levels repeat the last one (`pes_texture.cpp`).

**Next:**

1. Look at `cup_logo`'s alpha and colour, level by level: what colour lies under alpha 0, and whether the "empty" part has alpha a little above 0. With the factor 1,
   alpha 2/255 already passes on one pixel of 64 and would give stray white dots.
2. Read `cb0[0].w` and the tile out of a capture of the running PES, or take a new PES picture close to the referee.
3. Enlarged crops, PES beside before and after.

Hair was not looked at.

## Commands

```
g++ -std=c++20 -O2 -Isrc tools/dev/match_frames/pose_faults.cpp -o pose_faults
PES_COACH_PLAY=orders.txt build/apps/pes_match MENU_STATE IMAGE PES_ROOT --home 701 --away 702 --seed 11 --one-match </dev/null | ./pose_faults -v > cases.txt
```

`orders.txt`: `1 skip`, `9000 1 change #9 #12`, `20000 2 change #8 #13`, `30000 1 change #7 #14`. The four matches: 701-702 seed 11, 710-725 seed 12,
728-715 seed 13, 740-751 seed 14. A match takes 17 to 20 minutes with four side by side.

Traps: the detector must be built from the same `match_frame.hpp` as `pes_match`. It writes its counts at the end of the stream; to stop a run early kill
`pes_match`, not the pipe.
