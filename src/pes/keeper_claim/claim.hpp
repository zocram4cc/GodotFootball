// 0x140587100: whether a keeper gets the ball at a frame, by a motion or by running; asked inside 0x14058E700.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::keeper_claim {

struct Asked {
  uint64_t called;   // PES's byte: set when the keeper is to go
  uint64_t result;   // PES's record of the motions' answer
  uint64_t query;    // PES's record of the question, filled here
  uint64_t frames;   // int: in and out, frames till he goes
  uint64_t runs;     // PES's byte
  uint64_t at;       // int: the ball's frame
  int32_t lead;      // frames the motion needs before the ball
  uint64_t asker;    // PES's record of the keeper's question
  uint64_t from;     // Vec3: where he starts
  uint64_t facing;   // float: how he faces
  uint64_t high;     // int: 2 when the ball is too high
  uint64_t asker_slot;  // the asker argument's place: PES keeps the frame limit in it
};

bool Gets(PesState& s, const Asked& ask);

}  // namespace pes::keeper_claim
