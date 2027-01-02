// A recording of the running PES 2021 beside this program's match (PES_REAL names it, a pipe of its bytes as tools/dev/real_match writes them):
// before every step the same memory is compared, byte for byte. A measuring tool, off without the variable.
#pragma once
#include "pes_match_process.hpp"

bool BesideReal();
uint64_t RealClock(int frame);  // what PES's clock told the original in that step, each asking in its turn; 0: the recording has none                // is there a recording
void CompareWithReal(int frame);  // as the step of this number begins; the program ends with the recording
void RunFrameBesideReal(const Call& whole);  // one step, in place of Run
