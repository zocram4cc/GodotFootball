#pragma once

// PES 17 to 19 have no Tight Possession and no Aggression. A team file keeps them as "-", but a match needs a number:
// left out, PES's own match plays the man with next to none.

#include <string>

#include "pes/saves/team.hpp"

// Gives such a man numbers for the match. A man whose abilities are all the same number gets that number; otherwise
// Tight Possession takes his Dribbling and Aggression his Ball Winning, and the returned line says so ("" when not).
std::string FillMissingAbilities(pes::saves::Team& team);
