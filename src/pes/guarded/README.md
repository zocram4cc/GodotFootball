# Functions behind PES's checks

PES runs the bodies of these functions only behind a check outside its image. They are not run and not translated: what each does is worked out from its
callers, its readable neighbours and the records of a captured match, and written by hand ([kick-off notes](../../../docs/ports/pes-port-KickOff.md)).

Among them are the numbers PES's men play by (`constants.cpp`), the conditions a match is played in (`match_env.cpp`), and parts of the match's objects,
physics, sound and stadium. Each file says how its reading was shown.
