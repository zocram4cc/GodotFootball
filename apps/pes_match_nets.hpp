#pragma once

#include <cstdint>
#include <vector>

#include "pes/match_frame.hpp"

// The goal nets' cloth. PES's drawing side steps it, which pes_match does not run: this does that side's part for the two nets.
struct PesState;
using PesFn = void (*)(PesState&);
PesFn NetMath(uint64_t va);                       // C library functions the cloth calls, which the layer writes in place
void StepNets(PesState& state, float seconds);    // after PES's frame
void ReadNets(pes::MatchNets& nets);
// A net (GoalnetHandle) PES's own start has made: every match of the run uses it. A state from a running game has them in its drawing side's scene.
void KeepNet(uint64_t handle);
const std::vector<uint64_t>& KeptNets();
