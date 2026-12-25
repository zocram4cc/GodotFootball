# positionCK_5_1.o (constant_positionCK.bin)

**What it governs.** The places of the 22 men when a corner or a free kick near the box is set up anew, case 5, variant 1. Also taken when the case asked for has no table.

**When it is used, and how it is found:** see [positionCK](positionCK.md).

## Fields

@fields
playerData*.enable | live | switch | (!) On: the man of this row is placed. Off: he stays where the game had put him.
playerData*.playerNo | live | 0 to 21 | (!) Which man: 0 to 10 one team, 11 to 21 the other, taken modulo 22.
playerData*.startPosX | live | m | (!) Where he is put along the pitch, 0 is the middle.
playerData*.startPosZ | live | m | (!) Where he is put across, 0 is the middle.
@end
