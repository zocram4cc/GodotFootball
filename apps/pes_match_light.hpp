#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "pes/types.hpp"
#include "pes/vfs.hpp"

// The light of a stadium that brings precomputed light (Enlighten): PES's own solver on PES's own data. Its drawing side does this, which pes_match does not run.
struct PesState;
#include "pes_match_nets.hpp"  // PesFn
PesFn LightService(uint64_t va);                               // the two textures the solver writes to
struct StadiumDay {
  pes::Vec3 to_sun, sun;          // where the sun stands, and its colour in lux
  std::array<pes::Vec3, 9> sky;   // the sky's coefficients (pes::AtshSkySh), scaled as for the picture
};
StadiumDay DayOf(const pes::PesVfs& vfs, int stadium);  // a fine day, as pes_lighting.cpp sets it
void SolveLight(PesState& state, const std::string& folder, const StadiumDay& day);  // development: the files of a stadium's light, taken out of its pack
