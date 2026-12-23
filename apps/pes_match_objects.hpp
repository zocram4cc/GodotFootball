// The rigid objects of the scene PES is playing: the players' tunnel, staff and helpers that stand still (docs/ports/pes-port-MatchCamera.md).
#pragma once
#include <cstdint>

#include "pes/match_frame.hpp"

// `player`: the FixDemoMain of the scene's running cut, 0 for none.
void ReadObjects(uint64_t player, pes::MatchObjects& out);
