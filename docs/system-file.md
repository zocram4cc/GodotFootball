# system.conf: the game's settings

`system.conf` holds the game's settings in plain words. The game makes it on the first start, with every setting in it and its
choices beside it. Change it in any text editor, or in the game's menus: a menu rewrites only the value you changed, and keeps
your lines, their order and your comments.

## Your PES 2021 settings

If you have played PES 2021 on this PC, the new file starts with your settings from it:

- the settings you last had for an exhibition match: level, length, extra time, penalties, injuries, substitutions, condition,
  stadium, weather, grass, pitch and ball;
- the camera you use in exhibition matches;
- radar, player plates, player names and score;
- the seven volumes.

The game reads the `SYSTEM00000000` of the account that played last, in `Documents/KONAMI/eFootball PES 2021 SEASON UPDATE`, and
never writes to it. If your save is elsewhere, set the `PES_SAVES` environment variable to the folder that holds it before the
first start. The top of the file names the save it used. If the game cannot read your save, it says so in the terminal and the
file starts with the usual settings.

A setting keeps the new file's usual value where PES leaves it to chance (a random stadium, say) or where `system.conf` has no
such choice (PES's Player camera). PES's picture settings and your keys are not taken.

A `system.conf` that is already there is never changed by this. To take your PES settings again, rename or delete `system.conf`;
your own changes to it go with it.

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
  freehand formations   default         # on | off | default; on: any player in any position anywhere, such as ten centre-forwards or no goalkeeper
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

Which of PES's settings the game takes, and which it has no setting for: [PES's SYSTEM save](re/pes-re-system-save.md).
