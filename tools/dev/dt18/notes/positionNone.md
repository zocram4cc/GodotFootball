# positionNone.o (constant_positionPK.bin)

**What it governs.** The places of the 22 men when a penalty is set up and no other table fits.

**When it is used, and how it is found:** see [positionCK](positionCK.md).

**Measured.** With all position tables scrambled a match with a shoot-out stayed byte for byte the same but for the places of the men: 8 to 12 pictures at the beginning of each penalty, nine times, and then everything was equal again. So the table is read at every penalty of a
shoot-out, and what follows, the scene and the kick, puts the men where it wants them.

## Fields

@fields
playerData*.enable | live | switch | (!) On: the man of this row is placed. Off: he stays where the game had put him.
playerData*.playerNo | live | 0 to 21 | (!) Which man: 0 to 10 one team, 11 to 21 the other, taken modulo 22.
playerData*.startPosX | live | m | (!) Where he is put along the pitch, 0 is the middle.
playerData*.startPosZ | live | m | (!) Where he is put across, 0 is the middle.
@end
