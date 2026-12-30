// The frame Godot draws (pes/match_frame.hpp), read out of PES's memory after each of its logic frames.
#pragma once
#include <cstdint>

#include "pes/match_frame.hpp"

// The frame to the standard output, and back to the caller; null, and nothing sent, while no match stands.
const pes::MatchFrame* SendFrame(int number, float frame_ms);

// Its parts.
uint64_t Ball();  // the memory of the ball's record; 0 when there is none
void ReadMan(int index, pes::MatchMan& out);
void ReadReplayMan(uint64_t man, pes::MatchMan& out);
void ReadHands(uint64_t face_hands, int index, pes::MatchHands& out);
bool Shown(uint64_t human);  // is the model of a draw::util::Human drawn
void ReadScene(pes::MatchFrame& frame);
void ReadHud(pes::MatchHud& out);
void ReadPeople(const pes::MatchFrame& frame, pes::MatchPeople& out);
