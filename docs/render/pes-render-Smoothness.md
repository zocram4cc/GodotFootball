# How smoothly the game runs (25.12.2026, partial)

Target: on the development PC (RX 6900 XT, 5800X3D, 165 Hz) every picture under 6.06 ms at 1920x1080; on hardware somewhat above PES 2021's
minimum ([Steam](https://store.steampowered.com/app/1259970/): i5-3470 or FX-4350, 8 GB, GTX 670 or HD 7870, at 1280x720; recommended
i7-3770, GTX 760) a stable 60 fps. **Neither is met yet.** All numbers below were taken while other builds ran on the machine (load average
given); none is a quiet-machine number.

## How it was measured

A scratch scene around `match/pes_match.tscn`, run in real time under a headless gamescope, writes one line per picture: time, PES frame,
script time, render CPU and GPU time (`viewport_set_measure_render_time`), the program's own time per logic frame, the debug state. The
program alone was timed by reading its frames at a given pace; equality by hashing every frame it writes (time and commit fields blanked).
Use `gamescope -r 1000` with `--disable-vsync`: without `-r` the headless gamescope holds pictures at 60 a second, as in the first table.

## Before

Stadium 29 by night, dry, 270 s of a match from PES's main menu, load 10 to 18, ms as median / p95 / p99 / worst (frame capped at 60 fps):

| | picture | match program, per logic frame | scripts, with waiting | render CPU | GPU |
|---|---|---|---|---|---|
| all | 16.9 / 88 / 105 / 307 | 16.4 / 30 / 37 / 63 | 1.9 / 81 / 95 / 269 | 1.5 / 3.6 / 5.1 / 42 | 7.3 / 12.8 / 17.0 / 26 |
| play | 17.0 / 91 / 108 / 307 | 16.6 / 31 / 38 / 63 | 2.6 / 83 / 98 / 269 | 1.8 / 3.8 / 5.3 / 42 | 7.3 / 13.0 / 17.8 / 26 |
| replays | 16.7 / 22 / 70 / 103 | 14.1 / 21 / 24 / 32 | 1.0 / 16 / 62 / 96 | 0.9 / 2.2 / 2.8 / 5 | 7.7 / 12.2 / 14.7 / 21 |

Kick Off in the menu to the first picture: 17 s (of which PES loading the teams and stadium, 11 s of its own code). Memory with a match up:
Godot 1.8-2.1 GB, `pes_match` 0.9 GB, video 1.6-1.8 GB.

## Changed

| cause | before | after | proof |
|---|---|---|---|
| PES drew its menu, open behind a match started from it, every frame | 19.5 / 21.7 ms per logic frame (load 30) | 16.7 / 16.5 | 40000 frames byte-equal (walk-in, both halves, four goals, replays) |
| the picture waited for the program, up to three logic frames | scripts p99 95 ms | p99 2 to 3 ms (load 45) | smoke runs |
| line-up and title screens read and cut as they first showed | pictures of 114, 135, 87, 103 ms | none over 46 ms in the walk-in | smoke run |
| men built after the curtain at a match's start | 250 to 300 ms each, several in a row | behind the curtain | smoke runs |
| scene objects stepped at 54 Hz | | interpolated like the men | not watched |
| the picture kept over a change of scene was read back | 34 to 49 ms | copied on the card; time not measured | frame 2200: differences only in scattered single crowd pixels (two renderings, no control) |

Under load the match now runs late (slow motion) instead of the picture stopping: PES's clock advances one logic frame (1/54 s) per frame
taken, at most two a picture. Pictures between two logic frames were already interpolated (men, hands, ball, nets, camera), one frame behind
PES; a picture rate above 54 shows new poses.

## GPU

`--gpu-profile`, night, a run of 55 s (loading included, so the totals are low): opaque pass 2.8 ms, depth pre-pass 1.7, SSAO 0.3, shadows 0.2,
sky 0.2. One frozen crowd view (frame 2200): 4.8 to 5.4 ms; without the crowd (`Audience`, 2352 mesh instances, about 10 million triangles)
2.2 to 3.0: the crowd is half of it. In another frozen view without it: grass 2.3 ms (3.7 million triangles, a long vertex shader run twice),
crowd 1.4, lamps 0.7, shadows 0.4. Switching the depth pre-pass off gains nothing.

## Minimum hardware: an estimate

Not tested, only scaled. CPU: from the main menu the program takes about 12 ms a logic frame on an unloaded 5800X3D (4 ms from a state saved
in a match); an i5-3470 is perhaps 2.5 times slower for this code, over the 18.5 ms a logic frame may take, so the match would run late.
GPU: an HD 7870 has about a fifth of an RX 6900 XT's speed; 7 ms here would be 35 ms there at 1080p, less at 720p: under 60 fps.
Memory fits 8 GB; a 2 GB card is at its limit. **60 fps on such hardware is not reached today.**

## 165 a second: steps

The crowd is the largest cost by far. PES draws small men with fewer triangles ([pes-re-crowd-lod.md](../re/pes-re-crowd-lod.md)); ours
switched once, at 30 m.

- PES's seven levels, each man by its size on screen, its four low bodies and their shader. Stadium 29, frozen pictures, old and new in turn
  in one run, GPU ms a picture at the median (load 9 to 11): corner view at night 7.73 to 4.49, by day 7.68 to 4.46, rain 7.87 to 4.58; near
  stand 4.63 to 4.27; PES's broadcast camera 3.38 to 3.49 (little crowd). A running match: picture 4.3 ms median, 7.6 at p99 in play,
  8.6% of pictures over 6.06 ms. At PES's broadcast camera the far stand now matches PES's own picture of that camera; the bright yellow and
  blue speckle the fuller bodies gave is gone.

- Tried and dropped: the far crowd skinned once a picture for each model and pose in a compute pass, not once for each man. Same picture
  (534 of 2M pixels off by more than 32, against 65 between two pictures of one build), but only 0.2 ms: 7.59 to 7.39 ms a picture at the
  median, both in turn in one run, play camera at night (load 10). The bodies' texture reads cost about what the bones' did.

## The loading page (30 December)

The page with its turning ball stood still for 3 to 4 seconds while the stadium was built. Now a thread builds behind it: the pause pages, the
scoreboard, the players and officials, the stadium, the crowd, the staff and the sky. A second thread works out the sky's table meanwhile. The match
takes no step while they build. A film, and a player who comes on during a match, are built at once, as before.

Stadium 29 at 1920x1080, three runs each, on a shared machine. "Before" is the same match without the threads:

| vsync | | first picture of the match | page stands | pictures over 50 ms | longest |
|---|---|---|---|---|---|
| 60 Hz | before | 11.65 to 11.74 s | 8.5 s | 21 | 3.3 s |
| 60 Hz | now | 11.72 to 11.84 s | 8.9 to 9.1 s | 5 | 0.22 to 0.27 s |
| off | before | 11.30 to 11.39 s | 8.1 to 8.2 s | 16 | 3.2 s |
| off | now | 11.62 to 11.81 s | 8.8 to 9.1 s | 5 or 6 | 0.21 to 0.25 s |

The page's time grew by more than the first picture's delay because the page now comes up about 0.4 s sooner. After it goes, no picture took over
33 ms.

Three traps for a thread that builds Godot objects:

- Some calls are answered by the renderer only once a picture: `Material.duplicate()`, `Node.duplicate()` of a mesh and `Texture2D.get_image()`.
  The builders use `CopyMaterial`, `CopyModel` and `LoadPesImage` instead. `godot_thread_build_test` catches such calls, but not the vsync trap below,
  because it runs without a renderer.
- With vsync, the main thread holds the renderer while it waits for the screen, and the thread then gets about one texture per picture: the first
  picture came at 18.2 s. The loading page is therefore drawn at 30 pictures a second. The player's own settings, applied while it stands, must not
  undo this.
- After an `await`, do not find new child nodes by counting: nodes queued to be freed have gone meanwhile, and the stadium stayed visible round the
  tunnel scene.

Each stadium built also left its template models behind. Six stadiums built and freed in turn used to keep 2,367 nodes and 1,057 MB of Godot's
memory; they now keep no node and 45 MB.

Still over 50 ms, and not solved:

- one picture of 0.21 to 0.27 s while one player is built. Every worker thread is busy inside Godot, whose program has no function names here, so a
  Godot build with symbols is the next step;
- one of about 0.1 s at the match's first frames, where the main thread builds a scene's objects (seen in `perf`);
- three of 50 to 80 ms once the stadium, crowd and staff stand and the other players come in.

A second match in one run has a picture of 1.3 s on its loading page, before as well as now.

## Open, in order

1. The rest of the menu (about 4 ms of the 12 unloaded): the menu screens' update, `0x140E93AB0` and `0x140E93C80` under DrawListener
   `0x140E934F0`. Wrapping both away changes frames from number 872 on (the popups), so the match's screens must be told from the menu's.
2. A substitution costs one picture of 0.15 to 0.5 s (a man is built on the main thread, 40 to 70 ms even with textures cached: kit table,
   `common_package.fpk` and marking are read and composed again each time). A group of threads that built men hung a quit that came while they
   ran (branch `Smoothness-wip`, commit `dcc0a93b3`). One thread, as behind the loading page, did not hang in 20 quits, and could serve here too.
3. GPU: crowd and grass. Main holds the crowd's shader.
4. The keep-picture time after the change; scene objects watched.
5. A quiet-machine table: day, night, night rain, crowd close-up, entrance, a 4cc stadium (`4cc_30_stadiums.cpk` brings st009), a whole
   match each; three matches in a row for leaks (Godot prints leaked RIDs at exit; not yet counted against a single match).

## Without load (25 December, 11:45, load 1 to 3; merged version with the new stadium materials, rain effects and lamp glow)

One match started from the main menu, stadium 29, night, dry, 1920x1080, vsync off, 15,570 pictures in about two minutes (walk-in and play). ms as
median / p99 / worst:

| case | picture | GPU | program per logic frame | main scripts | over 6.06 ms |
|---|---|---|---|---|---|
| all | 7.2 / 9.5 / 17.2 | 7.1 / 9.3 / 11.7 | 7.3 / 11.8 / 31.5 | 0.3 / 0.6 / 8.2 | 66 % |
| play | 7.5 / 10.1 / 17.2 | 7.5 / 9.4 / 11.7 | 7.2 / 12.5 / 29.1 | 0.2 / 0.7 / 8.1 | 53 % |
| close scenes | 7.1 / 8.9 / 15.9 | 7.1 / 8.4 / 10.4 | 7.4 / 11.4 / 31.5 | 0.3 / 0.5 / 8.2 | 72 % |

No picture took longer than 25 ms. The GPU sets the pace: about 139 pictures a second at the median; for 165 it has to lose 1.1 ms at the median and
3.3 ms at p99. Memory: Godot 2.3 GB, program 0.6 GB, video memory 1.7 GB. From Kick Off to the first picture 13 s. Day, rain and a whole match have
not been measured without load.
