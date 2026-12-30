#pragma once

// A team file's team, put into the install's records in PES's memory before PES takes a match's teams from them
// (pes_match_teams.hpp). The record of the team's number then holds the file's squad, shirts, players and tactics; a
// team or a man the install does not have is added to it.

#include <string>

#include "pes/saves/team.hpp"
#include "pes_match_teams.hpp"

// The way back: the team of that number as the records hold it, for the match file (docs/match-file.md). What a team file does not hold, and what
// is ours alone (Star, our skills), is not in the records and not here. A team the install lacks comes back without a man.
pes::saves::Team ReadTeamRecords(PesCall call, uint32_t number);

// False, with the reason in `error`, when the install's tables have no room left for it.
bool PutTeamFile(PesCall call, const pes::saves::Team& team, std::string* error);
