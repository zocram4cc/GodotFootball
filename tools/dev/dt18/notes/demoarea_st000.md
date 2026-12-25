# demoarea_st000.o (constant_stadium.bin)

**What it governs.** The free space around the pitch of one stadium: how far away the boards stand, where the men come on, where the coaches, the stretcher and the photographers may be. **This page stands for all 83 tables of single stadiums of the file.**

**The strongest knob:** `BoardPosition[]`: how much room there is for the run-up at a throw-in or a corner, and how far a man may run off the pitch.

**Traps**

- The game takes the table by the number of the stadium in the match settings, never by name. All tables have the same fields.
- The 4cc patch does not touch this file.
- `BoardPosition[].y` and `Entrance[].isUse` have no reader.

## Who reads it

| what | read by | for |
|---|---|---|
| `BoardPosition[].x`, `.z` | `1407331A0`, `140793D40`, `140943E90` | how far back a thrower or a corner taker can go |
| | `1407E3050`, `1407E4F50`, `1407ED3A0`, `1409EF270`, `140A0BCB0` | a man running off the pitch stops, slows or turns before the boards |
| | `140476010`, `1404771F0`, `1404B77D0`, `142177AE0` | places of men and cameras in scenes |
| `Entrance[]`, `ShiftArea` | `1405AE990`, `140476C50` | the walk-on |
| `MedicalArea[]` | `1409270F0` | where an injured man is taken |
| `TechnicalArea[]`, `ProhibitionArea[]`, `AudiencFixationPoint[]` | `14143BDB0` | where the people around the pitch stand and look |
| `AwaySeat...`, `BehindTheGoal` | `1404B9730`, `1404B6400` | which part of the stands belongs to the visitors, for scenes with the crowd |

The functions were identified by what they compare with what (not proven from the code around the reads, not worked out line by line).

## Fields

@fields
BoardPosition[].y | dead | | No reader found.
Entrance[].isUse | dead | | No reader found.
BoardPosition[].* | live | m | Four boards: the farthest place a man may use. Higher: more room.
* | live | m | See the table.
@end
