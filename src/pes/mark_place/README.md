# Where a marker stands

After [the marking](../marking/README.md) has given each man of a computer team an opponent, `0x140628400` finds, every frame, the place he goes to. Written by
hand here: that run, the choice of the place (`0x140623750`) and the four functions beside it that look, remember, follow and keep. **Still translated**: the
rate (`0x1406216A0`) and the two blends with the formation place (`0x140625E00`, `0x1406276B0`).

The numbers are in `numbers.hpp`.

## The rules

- **With the ball ours** (only the marks a set piece keeps): 7 m off his man, to a side the match's analysis gives; not behind a depth of the formation; then a
  step from where he is toward that spot, longer (8 m) along the way we attack or against it, 3 m across it. At a set piece he keeps his place in the formation.
- **Without it** he looks at his man again every 1, 2, 4, 6 or 8 frames, the better he marks the oftener (one skill looks every frame; two instructions make it
  2 at the least), plus a number the analysis gives.
- **In view** means within his view angle, or within 2.5 m and not behind him (150 degrees); a man out of view is looked at once a second all the same.
- Between two looks the order's place stands. A man who cannot see his man goes on as that man last ran: at a speed by that man's level (1.4 to 7.7 m/s), turned
  to at most square with the way we attack, standing if slow, and never more than 2 m beyond the team's line or the depth he kept.
- When the man marked changes, his order differs from the match's, or it is not the same man as last frame, what was kept is thrown away, and he and everybody
  after him are placed at once.

## The place

- **The man** is taken where he will be in a fifth of a second (where he stands, if he does not go where he faces).
- **Room goal side of him:** 6 m upfield down to 2 m near our goal; less for our last man on the line, more or less by the instructions, by how open the man on
  the ball is, by the level, for a fast man making for our goal and for a slower marker; 1.2 m when he is to be stuck to.
- **A man in a line** does not drop behind it: he stands where the way from the ball to his man crosses the line.
- **At a set piece** he stands 0.65 to 2.4 m goal side; at a corner nobody stands within 10 m of the kick.
- The point is blended with his place in the formation, kept inside the pitch and 6 m off our keeper in his area.

## Odd, and kept

- PES keeps the ten metres from a corner a second time in the open-play branch; a corner never gets there (it is a set piece), so it is left out.
- PES fetches the marking table and reads nothing of it.
- Off the keeper, PES also has a case for one crossing of the circle and for the nearer of two; a place inside the circle always has two and takes the farther,
  so only that is written.

## The depth

`depth.cpp` (`0x140622A80`, `0x140625A70`, `0x140625B60`, `0x1406228E0`): how far back the formation lets him go (the ball wide, the man on it clear, at free
kicks), where our last line stands, and where a marker goes when his man takes a corner. **UNPROVEN: not built, not compared.**

## The rate

`rate.cpp` (`0x1406216A0`, `0x1406213B0`, `0x140621550`): of 100, how far he follows his man out of the formation: less for a crosser turned away, all the way
at set pieces and crosses into our box, more the more the side attacks. **UNPROVEN: not built, not compared.**

## The two blends

`blend_x.cpp` (`0x140625E00`) and `blend_z.cpp` (`0x1406276B0`) move the place from the formation toward the place against his man. **UNPROVEN: not built,
not compared** as committed (along the pitch it matched in five matches before one more merge of main). The proof below is of the other functions.

## Proof

PES's own functions and these run on the same state in `pes_match_check`, which compares what they write.

- Five matches with stock values, 0 differ: teams 711 against 701, seed 5, 9000 frames (also with `--level 0`), 701 against 702, seed 3, 20000 frames (also with
  `--level 5`), and seed 7, 9000 frames with `--level 2`: `0x140628400` 2762, 2095, 12133, 12817 and 2762 calls; `0x140623750` and `0x1406291F0` 10788, 7624,
  35491, 42339 and 9641; `0x140625BF0` 13522, 14944, 46028, 55040 and 18637; `0x140628980` 52, 44, 200, 196 and 57.
- Made-up situations put into the same kind of matches, each function on trial with every other as PES's, 0 differ: 39320 calls of the chooser, 2600 of
  `0x140628400`, 18704 of `0x140625BF0`, 9760 of `0x1406291F0`, 2338 of `0x140628C80` (no match calls it) and only 32 of `0x140628980`. With them every line
  ran (gcov: `choose.cpp` 377 of 377, `place.cpp` 181 of 181, `pes_adapter.cpp` 61 of 61). The harness is not kept in the repository.
