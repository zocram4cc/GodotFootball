# What the program does not hold as it runs

- `not_in_the_exe.cpp`: functions that the copy protection rewrites, or whose values it does, while the game runs. No match has reached one
  ([notes](../../../docs/ports/pes-port-ExeDirect-handover.md)); a match that does ends with a message instead of going on with wrong code.
- `own_kits.*`: the kits the 4chan Cup added to PES. A team's kit may name PES's dummy kit with the team's number; before such a file is opened its name
  becomes that of the kit the team wears, so a team can have nine.
