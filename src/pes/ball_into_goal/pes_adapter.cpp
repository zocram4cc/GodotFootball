// PES's 0x14050D7F0: (unused, a side) -> is the ball, as its path is foreseen, going into the goal that side attacks? The first of the next 250
// frames at which it is past the goal line decides: inside the posts and under the bar.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A6CF70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;

enum { RAX = 0, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPath = 0x40, kMainPitch = 0x2AA8, kDirection = 0x254;
constexpr uint64_t kHalfLength = 0x00, kGoalHalfWidth = 0x08, kGoalHeight = 0x0C;
constexpr int kFramesForeseen = 250;

bool GoesIn(PesState& s, int side) {
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const float direction = float(At<int8_t>(team + kDirection));
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t pitch = At<uint64_t>(main + kMainPitch), path = At<uint64_t>(main + kMainPath);
  for (int frame = 0; frame < kFramesForeseen; ++frame) {
    const auto ball = [&] { return At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, path, frame)); };
    const float half_length = At<float>(pitch + kHalfLength);
    if (!(direction * ball().x > half_length)) continue;
    if (!(At<float>(pitch + kGoalHalfWidth) > std::fabs(ball().z))) return false;
    return At<float>(pitch + kGoalHeight) > ball().y;
  }
  return false;
}

void BallIntoGoal(PesState& s) {
  const int side = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x48;
  const bool yes = GoesIn(s, side);
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(14050D7F0, BallIntoGoal, 1)
