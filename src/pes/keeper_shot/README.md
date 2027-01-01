# The goalkeeper and a shot

- `answered.hpp` (`0x140509D30`): which asked-for action he acts on without waiting out his reaction. On guard: actions 72, 80 and 71 always;
  any other only if the side that has the ball is asking him.
- `doubt.hpp` (`0x140508600`): the shot is in doubt when somebody may touch it before him. Of each side the six who get to the ball first are
  looked at. A man whose kick lands before the asked tick settles it; else he must stand in the shot's way, between ball and keeper, or run past
  him, and the ball must be low enough for him there.

Called by `keeper_think` and `think`. Proof: see the numbers in the branch's last commit; until then unproven.
