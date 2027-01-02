// UNPROVEN: not built, not compared.
#include "near.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A6CF70(PesState& s);

namespace pes::by_the_ball {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kMatchSpotAt = 0x155C;
constexpr float kAcross = 14;  // m

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

}  // namespace

bool Is(PesState& s, uint64_t asker, bool half_only) {
  const uint64_t match = At<uint64_t>(Main() + kMainMatch), ball = At<uint64_t>(Main() + kMainBall);
  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(asker + 4));
  uint64_t where = match + kMatchSpotAt;
  if (At<uint32_t>(match + kMatchPlay) == 1) {  // in play: the ball in four sixtieths of a second
    const uint32_t soon = uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * 4.0f / 60.0f));
    where = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, soon);
  }
  const Vec3& there = At<Vec3>(where);
  const Vec3& me = At<Vec3>(body + kMotionPosition);
  if (Sign(there.x) != Sign(me.x)) return false;
  if (half_only) return true;
  return Sign(there.z) == Sign(me.z) && kAcross > std::fabs(there.z - me.z);
}

}  // namespace pes::by_the_ball
