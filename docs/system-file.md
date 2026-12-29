# system.conf: the game's settings

`system.conf` holds the game's settings in plain words. The game makes it on the first start, with every setting in it and its
choices beside it. Change it in any text editor, or in the game's menus: a menu rewrites only the value you changed, and keeps
your lines, their order and your comments.

## Where it is

The game uses the first of these that there is:

1. the file given with `--system FILE`;
2. `system.conf` in the folder given with `--edit FOLDER`;
3. `system.conf` in the game's user folder: on Linux `$HOME/.local/share/godot/app_userdata/GodotFootball`, on Windows
   `%APPDATA%\Godot\app_userdata\GodotFootball`.

A setting given on the command line takes priority over the file. What neither says is left to PES.

## What a file looks like

```
version  v1alpha1
kind     system

camera
  type                  dynamic wide    # stadium | stadium custom | live broadcast | ... | custom
  zoom                  2               # 0 to 10; zoom, height and angle count for the custom cameras
match
  minutes               default         # 1 to 30 | default; of the whole match
paths
  pes17                 "/games/PES 2017"
```

A name starts its line indented, under its section's name; the value follows after two or more spaces, and `#` starts a comment.
`default` leaves a setting to PES. A folder with spaces or `#` in it stands in quotes.

The sections are `match`, `stadium`, `cutscenes`, `camera`, `screen`, `sound`, `picture`, `controls` and `paths`.
`pes14` to `pes17` under `paths` are your older PES games, for [teams that wear their faces and kits](edit.md#play-with-it).

## When something is wrong

The game starts anyway and says in the terminal what it did not take, each with its line number. An unknown section or setting is
skipped, and the message names the nearest one; a value out of range leaves its setting at the default. A file that does not begin with
`version  v1alpha1` and `kind  system` is not used and never written.

## Not in the file

The two teams, their kits and which controller plays for which side belong to one match, so they are chosen each time. The buttons
of a controller are PES's own and cannot be changed yet.

PES 2021's own settings (`SYSTEM00000000`, beside its `EDIT00000000`) are not read yet ([why](re/pes-re-system-save.md)).
