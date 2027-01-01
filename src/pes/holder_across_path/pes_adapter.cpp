// Does the man with the ball run across his path (0x1405A0F30), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A627E0) X(140A489F0) X(140A58320) X(140A48A10) X(140A76240) X(140439EF0) X(140A8F7C0) X(141E532D0) X(140A6C6D0) X(140A6E6B0)                \
  X(140A74160) X(140A76210) X(140A90D80) X(140655660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::holder_across_path::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0xD8, kBodyPlace = 0x55C;

template <typename R = void, typename... A>
R Ask(PesState& s, void (*f)(PesState&), A... a) {
  return CallFromPesFrame<R>(s, f, a...);
}

float Squared(float dx, float dz) { return dz * dz + dx * dx; }

bool RunsAcross(PesState& s, uint64_t match_ai, uint32_t player) {
  const uint32_t holder = Ask<uint32_t>(s, pes_fn_140A627E0, match_ai, 0);
  if (holder >= uint32_t(kPlayers)) return false;
  const auto input_state = [&] { return Ask<int32_t>(s, pes_fn_140A58320, Ask<uint64_t>(s, pes_fn_140A489F0, Main(), holder)); };
  if (input_state() == kNumbers.state_out) return false;
  if (input_state() == 0) return false;

  const uint64_t his = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), holder);
  const uint64_t his_place = his + kBodyPlace;
  const uint64_t point = Ask<uint64_t>(s, pes_fn_140A76240, his);
  float angle = Ask<float>(s, pes_fn_140439EF0, his_place, point);
  Vec3 aim = At<Vec3>(his_place);
  if (!(0.0f <= angle)) angle += 360.0f;
  else if (angle >= 360.0f) angle -= 360.0f;
  Ask(s, pes_fn_140A8F7C0, AddressOf(aim), AddressOf(angle), kNumbers.aim_m);
  const float heading_speed = kNumbers.heading_speed / Ask<float>(s, pes_fn_141E532D0);
  Vec3 unused{};
  const Vec3& v = At<Vec3>(Ask<uint64_t>(s, pes_fn_140A6C6D0, his, AddressOf(unused), heading_speed));
  const float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  if (kNumbers.least_metres_an_hour / (Ask<float>(s, pes_fn_141E532D0) * 3600.0f) > speed) return false;

  const uint64_t me = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint8_t points = Ask<uint8_t>(s, pes_fn_140A6E6B0, me);
  const uint8_t first = Ask<uint8_t>(s, pes_fn_140A74160, me);
  // The legs of his own path, from the one he is on.
  for (uint8_t k = 1; k < points; ++k) {
    if (first > k) continue;
    const uint64_t end = Ask<uint64_t>(s, pes_fn_140A76210, me, uint32_t(k));
    const uint64_t begin = Ask<uint64_t>(s, pes_fn_140A76210, me, uint32_t(k - 1));
    Vec3 meet{};
    if (!Ask<bool>(s, pes_fn_140A90D80, AddressOf(meet), begin, end, his_place, AddressOf(aim))) continue;
    const Vec3 &mine = At<Vec3>(me + kBodyPlace), &from = At<Vec3>(begin), &to = At<Vec3>(end), &holders = At<Vec3>(his_place);
    if (Squared(from.x - to.x, from.z - to.z) > Squared(mine.x - to.x, mine.z - to.z) &&
        Squared(mine.x - from.x, mine.z - from.z) > Squared(meet.x - from.x, meet.z - from.z))
      continue;
    if (!(Squared(holders.x - meet.x, holders.z - meet.z) <= Squared(mine.x - meet.x, mine.z - meet.z))) continue;
    const uint32_t mine_there = Ask<uint32_t>(s, pes_fn_140655660, match_ai, player, AddressOf(meet), 0, uint8_t(0));
    const uint32_t his_there = Ask<uint32_t>(s, pes_fn_140655660, match_ai, holder, AddressOf(meet), 0, uint8_t(0));
    return mine_there > his_there;
  }
  return false;
}

// (the match's AI, the man) -> true: the holder is there before him
void HolderRunsAcross(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = RunsAcross(s, match_ai, player);
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A0F30, HolderRunsAcross, 1)
