// The objects of the scene PES is playing: the players' tunnel, staff that stands still, and what moves by a skeleton (docs/ports/pes-port-MatchCamera.md).
#pragma once
#include <cstdint>

#include "pes/match_frame.hpp"

// `player`: the FixDemoMain of the scene's running cut, 0 for none. The balls of the scene's own are told apart from the match's.
void ReadObjects(uint64_t player, pes::MatchFrame& frame);

// Whether PES draws the match's ball: it sets the switch every frame (0x14086D570). `match`: match::Match*, 0 for none.
bool MatchBallShown(uint64_t match);

// Of a ring of poses (`manager` owns it), the set finished last, `back` sets before the next one to be written. 0: there is none.
uint64_t FinishedSet(uint64_t manager, uint64_t back);
constexpr uint64_t kSetJoints = 0x10;  // in a set: a rotation and a position, 16 bytes each, for every joint
