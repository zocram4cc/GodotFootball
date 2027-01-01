# The way a clearance goes

- `rank.hpp` (`0x1421334D0`): 32 ways round the goalkeeper, ranked from the one nearest his team's heading; `carrier_keeper_carry` takes from the top.
- `way.hpp` (`0x142108630`): where a kicker (keeper or not) clears to, in degrees, -1 for no way:
  - a high ball with no aim given: towards the corner of the other half, no man looked for;
  - else the first team mate, not a goalkeeper, at least 25 m ahead of the aim point, not too far to turn to, with an open course;
  - else one of the two corners of a line 5 m short of the other goal line (a goalkeeper kicks at 45, others at 35);
  - else the open way of a half circle (20 looks, 9 degrees apart) that turns least from where he aimed.

Called by `carrier_clear` and `carrier_keeper_clear`. UNPROVEN: not built, not compared.

UNPROVEN: not built, not compared.
