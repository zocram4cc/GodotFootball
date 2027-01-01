// Between PES's match and nearest.hpp (0x140A54910).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "nearest.hpp"

void pes_fn_140A6CF10(PesState& s);
void pes_fn_140A54770(PesState& s);
void pes_fn_140A54910(PesState& s);
void pes_fn_140A6CF70(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's

class Path {
 public:
  Path(PesState& s, uint64_t ball, uint64_t place) : s_(s), ball_(ball), place_(place) {}

  int BreakTick(int k) { return CallFromPesFrame<int32_t>(s_, pes_fn_140A6CF10, ball_, uint32_t(k)); }
  int NearestInPiece(int from, int to) {
    return CallFromPesFrame<int32_t>(s_, pes_fn_140A54770, ball_, place_, uint32_t(from), uint32_t(to));
  }
  int NearestAfter(int from, int to) {
    return CallFromPesFrame<int32_t>(s_, pes_fn_140A54910, ball_, place_, uint32_t(from), uint32_t(to));
  }
  bool IsFartherThan(int tick, int other) {
    const uint64_t first = At_(tick);
    const float x = At<float>(place_) - At<float>(first), z = At<float>(place_ + 8) - At<float>(first + 8);
    const uint64_t second = At_(other);
    const float other_x = At<float>(place_) - At<float>(second), other_z = At<float>(place_ + 8) - At<float>(second + 8);
    return z * z + x * x > other_z * other_z + other_x * other_x;
  }

 private:
  uint64_t At_(int tick) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, uint32_t(tick)); }

  PesState& s_;
  const uint64_t ball_, place_;
};

// (the ball, the place, the first tick, the last) -> the tick
void NearestTickOfTheBall(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Path path(s, s.gpr[RCX], s.gpr[RDX]);
  const int from = int32_t(s.gpr[R8]), to = int32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const int tick = pes::ball_nearest::NearestTick(path, from, to);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(tick);
}

}  // namespace

PES_REPLACE_ANSWERS(140A54910, NearestTickOfTheBall, 4)
