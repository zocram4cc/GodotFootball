// Whether a place is free for a man: no mate on a short run stands by it on his own line (0x14066F200).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::place_free {

using shape::Vec3;

struct RunPart {
  int32_t from, to;  // frames
};

class Match {
 public:
  virtual bool OnPitch(uint32_t man) = 0;
  virtual bool MayGo(int k) = 0;          // 0x1405A4790, of what part 1 of the k-th man's run record names
  virtual RunPart Part(int k) = 0;        // part 0 of that record
  virtual uint32_t TicksPerSecond() = 0;  // 0x141E532E0
  virtual Vec3 Position(uint32_t man) = 0;
 protected:
  ~Match() = default;
};

// `named` is the man 0x1405969B0 gives the side, `kept` the one its orders name (255 none). Neither is counted.
bool IsFree(Match& match, uint32_t man, int side, int64_t named, int64_t kept, const Vec3& mine, const Vec3& place);

}  // namespace pes::place_free
