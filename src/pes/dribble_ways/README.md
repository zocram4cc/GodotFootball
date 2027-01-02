# Which way does the man on the ball carry it?

Called by `carrier_dribble`. PES's `0x14212EC20`, `0x14212DC80`, `0x142130EE0`, `0x142131810` and `0x14212F1C0` are written here; the danger of one
point (`0x14212E490`) is [course_threat](../course_threat/README.md).

## The direction of least danger (`open_direction.hpp`)

1. **Lean.** Once for each thought he picks the direction he would rather go: his course. One exception: a man is about to run across him.
   That needs all of: he faces within 60 degrees of his course, the other man runs faster than 15 km/h, that man's next half second
   crosses the next 5 m of the course, and the two runs meet at 30 to 150 degrees. Then the lean turns two thirds of the way from the
   course to one of two points, chosen by the side the man crosses to (what the two points are: OPEN).
2. **72 directions**, 5 degrees apart, **15 points** along each, from his place out to 10 m.
3. A point costs PES's danger there, plus `0.6 w`, minus `0.06 w` for every metre it lies toward the lean (`w` is the weight the caller
   gives). A point within 0.5 m of a line, or beyond it, costs at least 100.
4. Near points count most: a cost counts `(1 - d/10)^p`, `p` from 3 (`w` up to 0.5) to 6 (`w` of 1 or more). `d` is the distance
   of the point before it, so the first counts in full.
5. The direction with the smallest sum wins.

## Proof

UNPROVEN: not built, not compared.

## The opponents where they will be (`opponents.hpp`, `0x14212DC80`)

Near opponents are led by their velocity (all the frames asked for from 10 m on, fewer when near). Of those within 90 degrees of the
attacking direction, the one whose circle (0.4 of his distance, at least 2 m) the next 10 m enter first is kept, with a point to pass
him on either side. How far away a man is still noticed depends on the level and, at levels 1 and 2, on an ability.

## Going past a man (`go_past.hpp`, `0x142130EE0`)

With no man across him, or one farther than 4 m from the ball, or when he is not within 2.5 m of the ball and nearer than that man, he
carries on along his course. Else he turns toward one of the two points beside the man (60 to 90 degrees), or 80 degrees behind him when
the man cuts across 2 to 5 m ahead. With a skill (which: OPEN) and no pause running he does a trick there; else he carries that way.

## Letting the ball run (`run_on.hpp`, `0x142131810`)

In the opponents' half (not their last 20 m), ball going forward at 40 to 60 km/h with 15 m of room: when an opponent running at him
would be first there, and a team-mate level with him or less than 5 m ahead and within 8 m sideways can take it, he leaves it.

## Which way (`way.hpp`, `0x14212F1C0`)

6 when course and angle are within 30 degrees of the attack, he is in the opponents' half and a far check says yes. Else 5 only if
the angle is near enough, he is not too fast to turn, there is room, and no opponent is in a sector before him; else 4.
