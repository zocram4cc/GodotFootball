// What the debug overlay shows of PES's match (pes::MatchDebug, docs/ports/pes-port-MatchHud.md 6).
#pragma once

#include <string>
#include <vector>

#include "pes/match_frame.hpp"

struct MatchRun {  // what only the program knows
  float frame_ms = 0;                 // the last logic frame's computation
  std::vector<std::string> waiting;   // files PES asked for that it does not hold yet
  std::string lacking;                // the last file it asked for that the install lacks
  std::string scene_file;             // the last cut file (.fdc) it asked for
};
void ReadDebug(const MatchRun& run, pes::MatchDebug& out);
