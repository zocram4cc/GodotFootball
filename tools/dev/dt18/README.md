# How the dt18 atlas is made

The pages of [docs/atlas](../../../docs/atlas/README.md) are generated. Their text is in `notes/<object>.md`; `page.py` and `work.py` add the places in the
file and the readers.

The atlas's own [README](../../../docs/atlas/README.md) has since been written by hand for readers. `work.py readme()` would overwrite it with what it makes
from the `readme_head.md` of the maker's work folder.

| tool | for |
|---|---|
| `fieldmap.py`, `places.py` | name, type and place of every field, out of PES's own loaders (`map.json`) |
| `readers.py`, `work.py` | who reads each field (`reads.json`) |
| `other_root.py` | a PES folder that differs from yours in chosen fields only |
| `same_match.py` | plays a match with a checksum of every picture and compares two |
| `match_hurt.sh` | in place of the match program: the same match, with four men injured at their next contact (gdb) |
| `measure.py` | plays matches, keeps PES's own counters, compares two folders; no verdict below 12 matches |

`tools/dt18_atlas.py` in the folder above is the one for users.

## Rules that cost us time

- Scramble with a value that **differs** from the installed one: 655 whole numbers held our test value already.
- A counter that is 0 in every match is a broken counter. Check goals against the score first.
- The men's current action read from outside flickers with the load of the PC; do not count with it.
- Stop a series only between matches, or throw the cut match away. `--compare` takes whole matches only.
- After a restart run the reader search before the pages are built, or the tables come out empty.

## State

**Proven.** 14,855 values that nobody reads or uses, all scrambled at once: the same match, 41,564 of 41,564 pictures. With the 139 values whose place in the file was found later, 14,994 in all: the same for 21,586 pictures, then broken off.

**Not proven.** What the values do to a whole match, except where a page says *measured*. `injury.o` in a match with an injury. The meaning of the names of objects that nobody reads.

**Measured** (seed 1812, 12 runs, both sides together): `tackle.check_SaftyRate_*` stock against installed, all within the noise.

**Matches done**, in the maker's scratch folder `meas/<name>/results.jsonl`: base 0 to 11, safty 0 to 11, contact 0 to 4 whole. None yet: gkwait, block, space.

**Next steps**

1. The whole match with all 14,994 values scrambled, compared with one from the real folder (seed 2034, run 0, `minutes=5 extra-time=1 shoot-out=1`).
2. The same pair with `REAL=<pes_match> match_hurt.sh` as the program. It has never run yet. `HURT_LOG` must show a state of 3 for at least one man, or nobody was injured.
3. `measure.py` with 12 runs a folder: contact (`speed_min_to_mid` 16, `speed_mid_to_max` 24), gkwait (`gk.waitTimeAddMin` 20), block (`press.checkDistShoot` 3), space (`spaceRun.chanceScore` and `_good` 60), each against base.
4. Tackle safety again with runs 12 to 23 only, judged by themselves.
5. The results go to a section *Measured* on the page of the object, as on `notes/tackle.md`.
