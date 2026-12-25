# Real PES 2021: weather captures and menu screens (25 December 2026)

Reference material taken from a running PES 2021: for the picture at night and in bad weather, and for the menus round a match. The pictures and
memory dumps hold PES's data and stay on the user's disk; this page says what there is, how it was made and what it showed.

The install is a modded one: team names, logos, backgrounds, some labels ("Strip", "General Rigging") and stadium names are the mod's, not Konami's.

## Weather and night

One folder for each capture: PES's memory at the start of a frame (`tools/pes21_import/take_state.py`), and a picture taken within the same second.
`w1` is the walk-in, about a second after the match's owner reaches state 0xE step 7; `play` is the play camera before the kick-off.

| capture | stadium | time | season / weather |
|---|---|---|---|
| `54nf` | 54 | night | summer, fine |
| `54nr` | 54 | night | summer, rain |
| `54dr` | 54 | day | summer, rain |
| `29nf` | 29 | night | summer, fine |
| `29nr` | 29 | night | summer, rain |
| `29dr` | 29 | day | summer, rain |
| `ns` | "Random", which chose the stadium named like 54 | night | winter, snow |

All exist as `w1` and `play`. The picture and the memory are not the same frame: the picture is asked for 0.9 s after the dump starts.

**Settings of this PES, which a comparison has to respect** (read from its video and brightness pages): Bloom off, motion blur off, contrast 56
(brightness 50), depth of field on, post processing on, lens simulation high, effects high, ambient occlusion high.

What the pictures show (looked at, not measured):

- 54, night, summer, fine, walk-in: the sky in the roof's opening is bright blue; the lamps are lit.
- 29, night, summer, rain, walk-in: the sky is nearly black.
- 54, night, rain, walk-in: broad shafts of light below the lamps.
- Snow: no snow lies on the pitch in the play camera.
- The stadium page offers no snow for 54; "Random" does, and then played in a stadium of the same name.

`pes_match` carries on from `54nf_w1` and `54nf_play`: same stadium, and the camera stands still over the first four frames. The other captures
have not been tried, except `29nf_play`, which ran for 2,559 frames.

**Not done:** our picture beside PES's for these captures, and any correction that follows from it. Next step: film `res://match/pes_match.tscn`
with `tools/capture_viewer.sh` and `--pes-state <capture>`, a few frames for each, and lay each beside the picture of the same name. Start with
`54nf_w1` (sky) and `54nr_w1` (light shafts). The sky and the sun are in `src/pes/sun_sky.cpp` once the split of `lighting.cpp` is merged.

## Menu screens

1920x1080 pictures with a `list.txt` beside them: file, screen, keys.

Keys of this install: arrows; Return or `n` = A, confirm; Escape or `m` = B, back; `b` = X; `v` = Y; `\` = Start (pause, skip a replay, leave the
highlights); `'` = LB (pages run backwards); `[` and `]` = LT and RT.

Memory dumps of single pages, made like the captures above: `half_stats`, `full_stats`, `gp_open` (game plan, opening view), `gp_tactics` (preset
tactics opened).

### Before a match

- Match page: Strip, Stadium, Kick Off, Game Plan, match settings, Camera Settings, System Settings.
- Match settings: level, match time (5 to 30 minutes, wraps round), extra time, penalties, substitutions, condition home and away, injuries, ball;
  the list may go on below the ball.
- Stadium: stadium, time, season and weather, length of grass, pitch conditions (greyed out in rain and snow, where it reads "Wet").
- Camera settings: one camera for each kind of match.
- System settings: match screen, audio, game speed, brightness, video, controller vibration, official competition.

### Game plan

Captured in depth from the pause: all five symbols, every entry of the preset tactics, every row of the attacking and defensive instructions, two
of the four lists of the advanced instructions, and of the player settings only the choice of the captain (the takers' pages were not opened).
At half time: the opening view, the team sheet and the preset tactics. From Rematch: all five symbols, a swap of two men, the player details. From
the match page: the opening view only.

Not captured at all: camera and system settings opened from the pause (only from the match page), the replay, the quick substitution.

Two halves, one for each team; the player's own side has a row of five symbols:

1. **Preset tactics** (up and down changes between 1 Main, 2 Defensive, 3 Custom). Opened: Change Formation (at kick-off, in possession, out of
   possession; each a list of formations), Attacking Instructions (style, build up, attacking area, positioning, support range), Defensive
   Instructions (style, containment area, pressuring, defensive line, compactness), Advanced Instructions (attack 1 and 2, defence 1 and 2, each a
   list that starts with Off), Mark Settings, Fluid Formation (on/off), Copy Preset Tactics.
2. **Team sheet / edit position.** A man is picked up with confirm; the others then show the strength they would have in his place. Confirm on a
   substitute makes the change: a green arrow, and "Subs." counts down. X on a man: the positions he can take, each with his strength there. Y:
   player details, four pages (information, two of abilities, skills and playing styles). LT/RT changes what the small icons show.
3. **Player settings:** captain, long and short free kick, second free kick taker, left and right corner, penalty, players to join the attack.
4. **Support settings:** go to simple settings, switch preset tactics, auto change of attack/defence level, auto substitution, auto offside trap,
   auto change of preset tactics. Before a match also Auto Lineup Select, which the pause does not have.
5. **Data management:** save, load, default.

### Pause, half time, full time

- Pause: Select Sides, Help, Game Plan, Replay (greyed out at 0:00), Camera Settings, System Settings. Above it three pages: team statistics, ball
  winning areas, attacking areas.
- Half time: first the score with the team statistics, then a menu: Highlights, Individual Match Records, 2nd Half, Game Plan, Top Menu.
- Individual match records: a page for each team, one man at a time; the ratings are "-" at half time.
- Full time: score and team statistics, then a menu: Highlights, Individual Match Records, Rematch, Select Team, Top Menu. Its pages: player ratings
  (a star marks one man, the one with the highest rating here), ball winning areas, attacking areas, match events. The highlights were captured at half time only.
- Rematch: Start Match, Game Plan, Return to Top Menu.
