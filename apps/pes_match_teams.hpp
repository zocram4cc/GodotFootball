// Two other teams of the install for the match PES is about to load (docs/ports/pes-port-AnyTeams.md).
#pragma once

#include <cstdint>
#include <initializer_list>

// Runs a function of PES's: its integer arguments in order; returns rax.
using PesCall = uint64_t (*)(uint64_t va, std::initializer_list<uint64_t> arguments);

// What PES's menus leave for a match: the teams (PES's team numbers), their men, formations and kits, in the match's data. To be called while no
// match is loaded: PES's loading takes everything about a team from there. roll: the menus also give every man a condition for the day at random;
// without it each has the one his record in the install holds. False, and nothing changed, when the install lacks one of the teams.
bool PutTeams(PesCall call, uint32_t home, uint32_t away, bool roll = true);

// The install's teams, "NUMBER<tab>NAME" a line.
void ListTeams();

// The owner of the match has taken the old one down and waits for the command to begin another.
bool NoMatchStands();
// That command, as the menus send it.
void StartMatch(PesCall call);
