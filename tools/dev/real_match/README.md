# The match beside the real PES 2021

The original game plays whole matches by itself, hidden and silent, and every step of them is written down. Then our program starts from the memory the
original had at kick-off, plays the same match, and after every step everything the match consists of is held against the recording, byte by byte.

Only for whoever owns PES 2021: the tools read a running game of yours (they never write into it) and keep what they read on your disk. Nothing of it
belongs into the repository.

## How

`PES_REAL_WORK` is a folder with room (3 to 5 GB a match), `PES21_ROOT` your PES folder. In `PES_REAL_WORK` lie these files, a Wine prefix `pfx`, your
settings as `saves` (copied to `KONAMI` before every match, so that each starts alike), `split` (from `split.cpp`) and `pes_match_real`, our `pes_match`.

1. `sudo -E python3 batch.py matches LIST` starts PES anew for every line of LIST (`NAME LEVEL MINUTES EXTRA HOME AWAY`), goes through the menus with a
   keyboard only PES sees, and records from kick-off to the end: one side is played by the computer, the other by a coach's computer.
2. `python3 segs.py NAME` cuts the recording at the states the recorder kept on the way and plays each piece with ours. `seg/NAME/result.txt` says where
   ours first parted, if it did, and `python3 resum.py NAME` sums it up; `parts.py`, `look.py` and `cause.py` say in what, `porigin.sh` who of ours wrote a word.

## What makes a step

The game stops before each call that makes a step (0x141B55FB0), by a hardware breakpoint. It goes on once two things are done that depend on the PC and
not on the match: what was loaded from disk is there, and what was to be drawn is drawn (`Settle` in `record.py`). Without that a film of a goal starts
some steps later here than there, and everything after it is shifted.

Three things of the PC's clock are written down and given to ours instead of its own:

- what PES's clock (0x141B34A30) answered, each time it was asked (`NAME.zst.clock`): timers and replays go by it;
- how many pictures a second PES measured: replays and fades go by that;
- what the fades on the screen stand at: a wipe lasts as long as its little film.

## What is left out of the comparison, and why

- Numbers PES guards against cheats: four copies behind a key from Windows' clock.
- Words of which PES sets only a part: the fourth part of a vector, three bytes beside a yes or no (`beside_a_flag` in `parts.py` names a man's record). What stands there was on its stack before.
- The event of a goal at `+0x688` of its record, which PES never sets.

- `info+0x177C`: a menu of PES's lies open over the match. Its menus are not in our program.

- `+8` of a team's record: how many hold it, a replay among them.

## What is taken from the recording

Our program has no menus and nobody at the pad, PES loads on threads of its own, and it asks the clock on some the recorder does not watch. So these
moments come from the recording; what then happens is ours alone:

- when the menu of a break, or that of a shoot-out's kickers, is closed;
- when a man who comes on is loaded: until then PES holds the match still;
- when the film of a scene between two spells of play is loaded, and a replay's pictures (ours has them at once and waits);
- the number a replay's choices start from: the clock's milliseconds.

And while the recorder holds the match PES's main loop goes on and empties the queue of files to load, which in play gives out three a round; ours empties
it at once beside a recording.

## What still differs

- The ball's clock (`+0x292C`) at a kick-off, rarely: match control sets it to 0 and the ball adds a step, two jobs PES runs side by side. In ours the
  first is always first, as in most of PES's.
- A state kept while another thread of PES's was making room in memory cannot be gone on from: `join.py NAME` compares such a piece from the state before it, and
  `join.py NAME:FROM` one that begins while a man is being loaded.

Ours leaves out what it does otherwise on purpose: Legend's condition for both sides, the level beside a coach, substitutions for a coached side.
