# PES 2021's SYSTEM save (`SYSTEM00000000`)

PES's own settings, beside `EDIT00000000` in the user's save folder. The game reads it once, when it first makes `system.conf`
(`src/pes/saves/pes_system.cpp`), and never writes it.

## Layout

- The container is the EDIT's: `pes::DecryptEditContainer` (`src/pes/editsave.hpp`) opens it as it stands. Version 21; the data block
  (block 2) is 219,568 bytes.
- The data block is 0x50 bytes of its own, then the first 0x35960 bytes of the record PES keeps of the player's settings, byte for
  byte. The record hangs off the database object: `*(0x1414B6A60() + 0x50)`. The words at +4, +8 and +0xC of the block are 0x50,
  0x35960 and 10100, the same in four saves from 2020 to 2026. The reader refuses any other.
- After PES's own start (`pes_match_emulate`, `tools/pes21_import/make_state.py`) has loaded a save, all 0x35960 bytes of the record
  equal the save's: 0 differ. So a place in the save's data block is the place in the record plus 0x50.
- The record's next part, from +0x35960, holds the teams and settings of the match being set up. It is not saved.

## Settings `system.conf` has

`+` is the place in the record (in the data block: 0x50 further). All are bytes unless said. CONFIRMED: a copy of a save with another
value at that place was loaded by PES's own start, and the value stood there in memory; for the match and stadium rows PES had also put
it into the match record. The last column is the instruction of PES that reads it.

| setting | + | values in PES | read by | verdict |
|---|---|---|---|---|
| camera, type | 0x13094 | the menu's kind, 0 to 13 | 0x141FC31D9 | CONFIRMED |
| camera, zoom | 0x13096, 0x13099, 0x1309C | 0 to 10 | 0x1404D5CF0 | CONFIRMED |
| camera, height | 0x13097, 0x1309A, 0x1309D | 0 to 10 | 0x1404D5D60 | CONFIRMED |
| camera, angle | 0x13098, 0x1309B, 0x1309E | 0 to 10 | 0x1404D5F40 | CONFIRMED |
| level | 0x130A4 | 0 beginner to 6 legend | 0x140AA7F77 | CONFIRMED |
| minutes | 0x130A5 | 1 to 30 | 0x140AA7F73 | CONFIRMED |
| injuries | 0x130A6 | on when 1 | 0x140AA7F7E | CONFIRMED |
| home condition | 0x130A7 | 0 to 4, 5 random | 0x140AA7FAF | CONFIRMED |
| away condition | 0x130A8 | 0 to 4, 5 random | 0x140AA7FB7 | CONFIRMED |
| extra time | 0x130A9 | on when 1 | 0x140AA7F8A | CONFIRMED |
| penalties | 0x130AA | on when 1 | 0x140AA7F92 | CONFIRMED |
| substitutions | 0x130AB | a number | 0x140AA7F9A | CONFIRMED |
| extra substitutions | 0x130AC | a number | 0x140AA7F9F | CONFIRMED |
| stadium | 0x13100, u16 | PES's number; 0xFFFD and 0xFFFE are none | 0x140AA7F27 | CONFIRMED |
| time | 0x13102 | 0 day, 1 night, 2 random | 0x140AA7F2D | CONFIRMED (2 random: INF) |
| weather | 0x13103 | 0 fine, 1 rain, 2 snow, 3 random | 0x140AA7F37 | CONFIRMED (2 snow, 3 random: INF) |
| season | 0x13105 | 0 summer, 1 winter, 2 random | 0x140AA7F4B | CONFIRMED (2 random: INF) |
| grass | 0x13106 | 0 long, 1 normal, 2 short | 0x140AA7F55 | CONFIRMED (the words are our menu's: INF) |
| pitch | 0x13107 | 0 dry, 1 normal, 2 wet | 0x140AA7F5F | CONFIRMED (the words are our menu's: INF) |
| ball | 0x13158, u16 | PES's number; 0xFFFD is none | 0x140AA82A0 | CONFIRMED |
| radar | 0x1300C | 0 on, 1 see-through, 2 off | 0x1420C7CA7 | CONFIRMED |
| player plates | 0x13010 | 0 on, 1 off | 0x1420C6B73 | CONFIRMED |
| player names | 0x13012 | 0 on, 1 off (PES: Cursor Display) | 0x1420DB898 | CONFIRMED |
| score | 0x13014 | 0 on, 1 off (PES: Time/Score) | 0x1420C91E0 | CONFIRMED |
| menu sounds, music, commentary, crowd, announcer, stadium music, pitch sounds | 0x1301A to 0x13020 | 0 to 15 | 0x142184B56 to 0x142184B94 | CONFIRMED |

### The camera

The record has 14 bytes for each way of playing, from +0x13040 (0x1404D5790); which way is on is the word at +0x3FCC8 of the record,
which is not saved. At the menu before an exhibition match it is 6, so the exhibition's camera is the one at +0x13040 + 6 * 14.

Byte 0 is the menu's kind (0 to 13, in the list's order at 0x1425B2B18). Zoom, height and angle are there three times: for Custom, Live
Broadcast, Fan View and the like (bytes 2 to 4), for Dynamic Wide Custom (5 to 7) and for Stadium (Custom) (8 to 10). The other kinds
have fixed values (0x1404D5CF0). `system.conf` has one of each, so the reader takes the chosen camera's own; for Dynamic Wide and
Stadium, their custom camera's; for the other fixed cameras, Custom's.

### The match and the stadium

0x140AA7E20 hands the settings at +0x130A4 to the match's own setters. The stadium comes from ten remembered ones at +0x13100, 8 bytes
each: {u16 number, time, weather, one unknown byte, season, grass, pitch}; the balls from ten u16 at +0x13158. PES takes the first of
each that the match allows. The save does not say which stadiums the match allows, so the reader takes the first place that is not
empty (0xFFFF) and the first ball. In both starts compared (a real save and a changed copy of it), PES took those two.

A value `system.conf` has no word for, such as PES's random time or stadium, is left at what a new file says.

### The radar, plates, names, score and volumes

The page Match Screen Settings keeps its rows at +0x1300C to +0x13018, not in the rows' order (0x140B1EAE0 writes them); its choices are
On, Off (0x142693B20). The volumes are in the order of PES's `OptVol_` categories (0x1434FAAE0), loaded by 0x142184B10 as value / 15.

## Not taken, and why

| `system.conf` | why |
|---|---|
| all playing styles; cutscenes; paths | ours: PES has no such setting |
| picture: full screen, window, scale, anti-aliasing, ambient occlusion, shadows, grass blades, frame limit, vsync | not in the save (INF): PES's Settings program keeps its picture settings in `settings.dat`, where a window of 1280 by 720 was seen |
| controls | keys of our program's own. A controller's buttons are not set in `system.conf` |

## Settings PES saves that `system.conf` lacks

| PES | + | |
|---|---|---|
| radar see-through (read as on), and the side it stands on | 0x1300C, 0x1300D | |
| colours of the radar's dots, home and away | 0x1300E, 0x1300F | |
| Power Gauge | 0x13011 | |
| Stamina Gauge | 0x13013 | |
| Display opponent player name | 0x13016 | |
| Cursor Type (When Spectating Match) | 0x13017 | |
| Set Piece Guides | 0x13018 | |
| the camera Player | 0x13094 = 10 | the file's camera stays |
| the camera of each other way of playing | from 0x13040 | |
| the camera's second byte | 0x13095 | meaning OPEN |
| one more match setting (23 in the saves seen), put at +0x33 of the match record | 0x130AD | meaning OPEN |
| the byte behind a remembered stadium's weather | 0x13104 | meaning OPEN |

The record holds more that is not a setting of this kind (game plans, the list of menu music); none of it is read.
