# positionNone.o (constant_positionPK.bin)

**What it governs.** The places of the 22 men when a penalty is set up and no other table fits.

**When it is used, and how it is found:** see [positionCK](positionCK.md).

**Measured.** With all position tables scrambled a match with a shoot-out stayed byte for byte the same but for the places of the men: 8 to 12 pictures at the beginning of each penalty, nine times, and then everything was equal again. So the table is read at every penalty of a
shoot-out, and what follows, the scene and the kick, puts the men where it wants them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `playerData[0..21].enable` | u32, switch | +0x10+0x10i | +0x8+0x10i | live | - | On: the man of this row is placed. Off: he stays where the game had put him. |
| `playerData[0..21].playerNo` | u32, 0 to 21 | ? | +0xc+0x10i | live | - | Which man: 0 to 10 one team, 11 to 21 the other, taken modulo 22. |
| `playerData[0..21].startPosX` | f32, m | +0x18+0x10i | +0x10+0x10i | live | - | Where he is put along the pitch, 0 is the middle. |
| `playerData[0..21].startPosZ` | f32, m | +0x1c+0x10i | +0x14+0x10i | live | - | Where he is put across, 0 is the middle. |
