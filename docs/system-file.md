# system.conf: the game's settings

`system.conf` holds the settings of the game and of the match program in plain words. The game makes it on the first start, with every
setting in it and its choices beside it. Change it in any text editor, or in the game's menus: a menu rewrites only the value you
changed, and keeps your lines, their order and your comments.

## Where it is

The first of these that applies:

1. the file given with `--system FILE`;
2. `system.conf` in the folder given with `--edit FOLDER`;
3. `system.conf` in the game's user folder.

A setting given on the command line counts over the file. What neither says is left to PES.

## What a file looks like

```
version  v1alpha1
kind     system

camera
  type                  dynamic wide    # stadium | broadcast | ... | custom
  zoom                  2               # 0 to 10; these three count for the custom cameras
match
  minutes               default         # 1 to 30 | default; of the whole match
paths
  pes17                 "/games/PES 2017"
```

A name starts its line indented, under its section's name; the value follows after two or more spaces, and `#` starts a comment.
`default` leaves a setting to PES. A folder with spaces or `#` in it stands in quotes.

The sections are `match`, `stadium`, `cutscenes`, `camera`, `screen`, `sound`, `picture`, `controls` and `paths`. A file made by the
game lists every setting of each.

## When something is wrong

The game starts anyway and says what it did not take, one line each with the line's number: an unknown section or setting is skipped
(with the nearest name), and a value out of range leaves that setting at its default. A file that does not begin with
`version  v1alpha1` and `kind  system` is not used and never written.

## Older installs

A team file that says `models pes 2017` (or 2014 to 2016) is drawn with that version's faces, kits and boots. Put the install's folder
under `paths`, as `pes17` (`pes16`, `pes15`, `pes14`). `--home-looks` and `--away-looks` still override it.

## Not in the file

The two teams, their kits, the seed, and which controller stands on which side belong to one match and are asked each time. A pad's
buttons are PES's own.

PES 2021's own settings (`SYSTEM00000000`, beside its `EDIT00000000`) are not read yet ([why](re/pes-re-system-save.md)).
