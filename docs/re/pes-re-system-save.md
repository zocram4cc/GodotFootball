# PES 2021's SYSTEM save (`SYSTEM00000000`)

PES's own settings, beside `EDIT00000000` in the user's save folder. Read only; the game takes nothing from it yet.

## Confirmed

- The container is the EDIT's: `pes::DecryptEditContainer` (`src/pes/editsave.hpp`) opens it as it stands (version 21; blocks: description
  384 bytes, logo 15,412, data 219,568, serial 38). Method: decrypted two of a user's SYSTEM saves.

## Not decoded

Camera, sound levels, controls and everything else in the data block. A new `system.conf` therefore starts from PES's and our defaults,
not from the player's PES settings.

What was tried, once: a search of both saves for the camera's zoom and height as two floats in tenths followed by a camera number
(the run-time layout of `registry::CameraSettings`, `pes-re-camera-settings.md`) finds no place. The two saves differ in 1,611 bytes, and
which settings differ between them is not known.

## What would settle it

Saves made by PES that differ in one known setting each (camera type, then zoom, then height, then one volume, then one button). The bytes
that change between two such saves are the field.
