#pragma once

// A team file's team, put into the install's records in PES's memory before PES takes a match's teams from them
// (pes_match_teams.hpp). The record of the team's number then holds the file's squad, shirts, players and tactics; a
// team or a man the install does not have is added to it.

#include <string>

#include "pes/saves/team.hpp"
#include "pes_match_teams.hpp"

// False, with the reason in `error`, when the install's tables have no room left for it.
bool PutTeamFile(PesCall call, const pes::saves::Team& team, std::string* error);
