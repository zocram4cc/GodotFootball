# positionCK.o (constant_positionCK.bin)

**What it governs.** Where the 22 men stand at the moment the game sets up a corner or a free kick near the box **anew**: when a set piece is loaded or repeated, not when a corner is won in play. This table is the one for the case that none of
the others fits.

**The strongest knobs:** none for a normal match. In play the men walk to places worked out by the team AI (docs/re/pes-re-setpiece-choreography.md).

**Trap.** The tables are asked for by **name**, put together at run time, and that is why a search for their numbers finds nobody.

## The calculation

`14041A710`, when the game sets up a match situation (`MatchRetryWork` in the game's own source names):

```
corner, or a free kick near the penalty area:   name = "positionCK_" + n + "_" + v       n: 4, 5 or 6,  v: 1 to 3, two settings of the attacking team
penalty, each one of a shoot-out too:           name = "positionPK_" + n
a name that is not in the list:                 positionCK_5_1 for the corner and the free kick,  positionNone for the penalty
```

`141E5D430` looks the name up in a list of fifteen, `1404343C0` copies the rows, `14041CFF0` puts the men there.

In words: n is by its values how many attackers go into the box, v a variant of it (not proven from the names; the two settings were not followed further).

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `playerData[0..21].enable` | u32, switch | +0x10+0x10i | +0x8+0x10i | live | - | On: the man of this row is placed. Off: he stays where the game had put him. |
| `playerData[0..21].playerNo` | u32, 0 to 21 | ? | +0xc+0x10i | live | - | Which man: 0 to 10 one team, 11 to 21 the other, taken modulo 22. |
| `playerData[0..21].startPosX` | f32, m | +0x18+0x10i | +0x10+0x10i | live | - | Where he is put along the pitch, 0 is the middle. |
| `playerData[0..21].startPosZ` | f32, m | +0x1c+0x10i | +0x14+0x10i | live | - | Where he is put across, 0 is the middle. |
