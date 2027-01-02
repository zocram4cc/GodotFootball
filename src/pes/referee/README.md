# The referee

PES's own rules for what the referee decides, written by hand in place of translated functions. So far: whether to play advantage.

| file | holds |
|---|---|
| `chance.hpp`, `chance.cpp` | what a chance is. No address of PES's in them |
| `advantage.hpp`, `advantage.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and the late card they may drop |

**Advantage** (`0x14050FF50`, asked every tick while a foul is pending). The whistle is held for 0.8 seconds. In the last third of that time the
referee waves play on if

1. the foul allows it: no offside, no dive, no foul on a goalkeeper who holds the ball, no penalty, no red card and no second yellow. A foul
   worth a yellow card asks for a clear chance; the card is kept for the next stoppage. After a lighter one anything will do, but if the victim is
   down there must be a chance (below);
2. the fouled side has a man who can go for the ball, and was the last to play it;
3. he gets there no later than the other side's man. Once the ball has travelled three metres since it was last played, both are measured to
   where it is expected, and its way so far counts against the side that fouled.

**A chance** (`0x14050F7E0`). None at all if the ball is more than 25 m behind the other side's offside line, unless an attack the team planned is
running (INF). Else PES counts who is in front of the ball: attackers up to 17 m to the side, defenders up to 15 m, goalkeepers not.

- **Open:** the ball is close to the penalty area (10 m) or to the last defenders (8 m), not farther out than the area is wide, and no defender stands
  between the man on the ball and the goal. That is a chance, clear or not.
- **Otherwise the numbers decide:** fewer than 7 defenders, and fewer than 4 more than attackers. For a clear chance fewer than 6, and fewer than 2 more. That
  is relaxed by one each if no defender within 10 m blocks his lane to the goal, and by one more defender in excess up front.
- **And the last touch** must not have been the other side's pass, shot or dribble.

While the advantage lasts the same is asked every tick, with one defender more allowed; only defenders within 5 m can block the lane.

**Who goes for the ball** (`0x14050F580`), for each side: the man PES sends, else the nearest who is free to go and not on the ground. While the referee
still decides, a man who stands offside does not count.

The whole tick of the judge (`0x14050B490`) is here: an advantage lasts 4 seconds, twice as fast while the fouled side has the ball, a second less for
each pass; it is called back when the other side has the ball or wins the race to it; after a direct foul or a tight offside the whistle also waits while something may still come of the attack (the last event still settling, then the ball heading for goal, a shot, or the man on the ball about to shoot); a goal beats the foul.

Proof: `pes_match_check` runs PES's function and ours one after the other ([developing](../../../docs/developing.md)): 0 of 3,024 calls differ in play,
with an advantage waved on. A development harness (not in the repository) put random situations into a running match's memory: 0 of 67,500 differ,
nor does the chance or the man for the ball in 67,500 direct comparisons each (29,456 chances). Every line here ran. Four stretches of play, 9,000 frames with two goals and a whistled foul, are the same with PES's judge and with ours, byte
for byte.

What a whistle or the ball out of play writes down: [restart](../restart/README.md).
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 3.
