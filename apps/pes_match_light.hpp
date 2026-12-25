#pragma once

#include <cstdint>
#include <string>

#include "pes/vfs.hpp"
#include "pes_match_nets.hpp"  // PesFn

// The light of a stadium that brings precomputed light (Enlighten): PES's own solver on PES's own data, for the sun and the sky of one match
// (docs/re/pes-re-stadium-light.md). PES's drawing side does this, which pes_match does not run.
struct PesState;
struct StadiumLightWish {
  int stadium = 0, season = 0;
  bool night = false, bad_weather = false;
};
// What the file begins with. Then width x height R11G11B10F light and RGBA8 direction, 64 x 64 x 448 RGBA8 grid, and three 96^3 RGBA half textures.
struct StadiumLightFile {
  uint32_t mark;
  uint32_t width, height;
  float cell_m;  // of the grid; 0: no probes
};
constexpr uint32_t kStadiumLightMark = 0x314C5350;  // "PSL1"

PesFn LightService(uint64_t va);  // the two textures the solver writes to
bool SolveStadiumLight(PesState& state, const pes::PesVfs& vfs, const StadiumLightWish& wish, const std::string& out_path, std::string* error);
