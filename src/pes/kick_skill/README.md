# How well he strikes the ball

One question PES asks before and during every kick and header: with the way he is about to play it, how good is this man? The answer, 0 to about 1,
then decides how far his passes can stray (`kick_error`), how hard he may hit (`kick_speed`) and where his passes are aimed.

1. **The ability** is Finishing for a shot, Low Pass for a pass along the ground, Lofted Pass for every other one and Heading for a header.
2. **A player skill made for this very kick** adds 5 points: Pinpoint Crossing, Knuckle Shot, Long-Range Curler, Chip Shot Control, Long Range
   Shooting (with the instep, from outside the box), Through Passing, Heel Trick; for a header at goal, Heading.
3. **Taking his time** adds up to 10: none if the ball is gone within 0.15 s of the start of his swing, all of it after 0.3 s. Of these, 8 only if he
   stood towards the target when he began.
4. **The weaker foot** costs 3 to 15 points, by Weak Foot Usage; with the instep, so for a drive, up to 25. Weak Foot Accuracy is not asked here.
5. **The curve** from points to skill: 60 points are worth 0.1, 95 points 0.95. In between every point counts the same, above hardly any.

A header knows only the first two and the curve.

`numbers.hpp` holds the values, `skill.cpp` the rules, `pes_adapter.cpp` reads PES's memory. What PES's memory has of a kicker is in
`../kick_memory.hpp`; the names of the ways to kick come from PES's own names for its clips.

## Proof

It replaces `0x14071D770`. Compared with PES's by `pes_match_check` on the calls of two stretches of a match and on 4,500 random kickers (kind of
kick, style, abilities, skills, foot, place, time): equal to the last bit, every line run.
