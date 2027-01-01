# The goalkeeper at a penalty, and letting a ball go

| PES | what | files |
|---|---|---|
| `0x142114940` | his part at a penalty or shoot-out, each frame | `penalty.hpp`, `numbers.hpp`, `pes_adapter.cpp` |
| `0x140506BA0` | does he let the ball go (also asked by his saves, `keeper_save`) | `let_go.hpp`, `let_go_numbers.hpp`, `let_go_adapter.cpp` |

**Penalty.** A keeper of the computer does not read the kicker. At one frame of the kicker's motion (14/48 s past its mark) he
draws one of three from the dice: one side, the other, or stay. Two frames after the kick he goes the way drawn. Only if he
drew "stay" does he look at the ball: a save on his feet, else a dive, else he lets it go. A ball more than 1.2 m wide of him
is answered only after 0.2 s, and the dive only after 0.25 s. A person's keeper is not drawn for.

**Letting it go.** True when the ball goes out over the goal line and nothing asks him to touch it: he is in his area and
watches it, nobody of either side gets there within a third of a second after it crosses, it does not hit the post, and it
passes wide or high enough of the goal and of him.

Open: what the scene's kinds and states are (5 read as "the ball is kicked", 6), the reading `0x140477130`, what PES adds
above the bar (`field +0x3C`).

## Proof

Not proven yet: see HANDOVER.md.
