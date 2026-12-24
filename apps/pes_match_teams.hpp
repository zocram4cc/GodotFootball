// Two other teams of the install for the match PES is about to load (docs/ports/pes-port-AnyTeams.md).
#pragma once

#include <cstdint>
#include <initializer_list>
#include <optional>

// Runs a function of PES's: its integer arguments in order; returns rax.
using PesCall = uint64_t (*)(uint64_t va, std::initializer_list<uint64_t> arguments);

// What PES's settings menus choose for a match (docs/ports/pes-port-AnyTeams.md 5). What is not given stays as the state has it.
struct MatchSettings {
  std::optional<uint32_t> minutes, extra_time, shoot_out;  // minutes: of the whole match, 1 to 30; the others 0 or 1
  std::optional<uint32_t> stadium, night, weather;         // the stadium's number; 0 or 1; 0 fine, 1 rain, 2 snow
  std::optional<uint32_t> home_kit, away_kit;              // a team's kits from 0; the first when it has no such one
};

// What PES's menus leave for a match: the teams (PES's team numbers), their men, formations and kits, and the settings, in the match's data. To be called
// while no match is loaded: PES's loading takes everything about a team from there. roll: the menus also give every man a condition for the day at random;
// without it each has the one his record in the install holds. False, and nothing changed, when the install lacks one of the teams.
bool PutTeams(PesCall call, uint32_t home, uint32_t away, const MatchSettings& settings, bool roll = true);

// The install's teams, "NUMBER<tab>NAME" a line.
void ListTeams();

// The owner of the match has taken the old one down and waits for the command to begin another.
bool NoMatchStands();
// That command, as the menus send it.
void StartMatch(PesCall call);
