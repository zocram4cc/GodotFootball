#pragma once

#include <cstdint>

#include "pes/match_frame.hpp"

// The goal nets' cloth. PES's drawing side steps it, which pes_match does not run: this does that side's part for the two nets.
struct PesState;
using PesFn = void (*)(PesState&);
PesFn NetMath(uint64_t va);                       // C library functions the cloth calls, which the layer writes in place
void AddNet(uint64_t node);                       // a SceneGoalnetNodeImpl* of the state, from start.txt: the goal at -x first
void StepNets(PesState& state, float seconds);    // after PES's frame
void ReadNets(pes::MatchNets& nets);
