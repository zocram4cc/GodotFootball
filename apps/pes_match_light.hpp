#pragma once

#include <cstdint>
#include <string>

// The light of a stadium that brings precomputed light (Enlighten): PES's own solver on PES's own data. Its drawing side does this, which pes_match does not run.
struct PesState;
#include "pes_match_nets.hpp"  // PesFn
PesFn LightService(uint64_t va);                               // the two textures the solver writes to
void SolveLight(PesState& state, const std::string& folder);  // development: the files of a stadium's light, taken out of its pack
