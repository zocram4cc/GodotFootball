# Making the command of an action

Once a man's action is chosen ([think](../think/README.md)), the match makes his command: where to, how fast, which kick (PES's function
`0x1405140E0`). Every action has its own **maker** (127 actions, a table of the match's):

1. An action new to him (not the one his body is in) first prepares its maker.
2. The maker writes the command.
3. The command notes the maker's kind and the frame. For a catch (KP_CATCH) the place is kept a second time.

An action without a maker leaves the command as it was.

`command.hpp` is the rule, `pes_adapter.cpp` where PES asks. The makers of BASE_POSITION, DRIBBLE and KP_BASE_POSITION are readable beside it.

## Proof

UNPROVEN: not built, not compared
