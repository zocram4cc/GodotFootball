# The goalkeeper gets rid of the ball

One thought of the goalkeeper with the ball (PES's function `0x142132B40`).

1. The opponent nearest the ball. He is **pressed** when that man is within 12 m of it (15 m with the ball farther than 20 m from his goal).
2. With the ball at his feet for a second, when a caller of the match allows it and he is the only man of his side on the pitch (a drill,
   INF): away up the field.
3. Pressed: he clears, the way PES finds (`0x142108630`, translated).
4. Else, with the ball and an opponent within 20 m who comes more than 10 degrees off his line: he shields it (INF).

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
1,322 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).
