// Is the man of 0x140A50E00 within reach (0x14096F9A0), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A50E00) X(140A48A10) X(140481B00) X(141E532D0) X(140458740) X(1404583B0) X(140A6C6D0) X(14043C430) X(140A92C80) X(140439F50) X(140A8F7C0)    \
  X(140439FE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::within_reach::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrameBytes = 0xC8, kAnalysisOfMatchAi = 0x18, kBodyHeading = 0x554, kBodyPlace = 0x55C;
constexpr uint64_t kAnalysisBetween = 0x23F7C, kAnalysisDirections = 0x247D4;  // floats: a pair of men, a man

template <typename R = void, typename... A>
R Ask(PesState& s, void (*f)(PesState&), A... a) {
  return CallFromPesFrame<R>(s, f, a...);
}

float HeadingSpeed(PesState& s) { return kNumbers.heading_speed / Ask<float>(s, pes_fn_141E532D0); }

// He runs the way he faces.
bool Steady(PesState& s, uint64_t body) {
  const float ticks_speed = HeadingSpeed(s);
  const float run = Ask<float>(s, pes_fn_140458740, body, ticks_speed);
  return kNumbers.steady_deg > Ask<float>(s, pes_fn_140481B00, body + kBodyHeading, run);
}

bool Reaches(PesState& s, uint64_t match_ai, int32_t player, bool stretched) {
  const int32_t other = Ask<int32_t>(s, pes_fn_140A50E00, match_ai, uint32_t(player));
  if (uint32_t(other) >= uint32_t(kPlayers)) return false;
  const uint64_t me = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(player));
  const uint64_t him = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(other));
  const uint64_t analysis = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
  const float between = At<float>(analysis + kAnalysisBetween + 4 * (int64_t(other) * 22 + player));
  // Both comparisons keep PES's way with an unordered number.
  if (!(Ask<float>(s, pes_fn_140481B00, him + kBodyHeading, between) > kNumbers.facing_past_deg)) return false;
  if (!Steady(s, him)) return false;

  float direction = At<float>(analysis + kAnalysisDirections + 4 * int64_t(other)) + 180.0f;
  const auto wrap = [](float angle) {
    if (!(0.0f <= angle)) return angle + 360.0f;
    return angle >= 360.0f ? angle + -360.0f : angle;
  };
  float off = wrap(wrap(direction)) - At<float>(him + kBodyHeading);
  if (std::fabs(off) > 180.0f) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
  if (!(kNumbers.steady_deg > std::fabs(off))) return false;
  if (!(kNumbers.same_way_max_deg > Ask<float>(s, pes_fn_1404583B0, him + kBodyHeading, me + kBodyHeading))) return false;
  if (!Steady(s, me)) return false;

  Vec3 unused{};
  const float ticks_speed = HeadingSpeed(s);
  const Vec3& v = At<Vec3>(Ask<uint64_t>(s, pes_fn_140A6C6D0, me, AddressOf(unused), ticks_speed));
  const float speed = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  const float fast = Ask<float>(s, pes_fn_14043C430, kNumbers.fast_of);
  const float slow = Ask<float>(s, pes_fn_14043C430, kNumbers.slow_of);
  float pace = 0.0f;
  if (!(slow >= speed)) pace = speed >= fast ? 1.0f : (speed - slow) / (fast - slow);
  Ask(s, pes_fn_140A92C80, pace * kNumbers.pace_angle_deg + kNumbers.pace_angle_deg, 1.0f);

  Vec3 led = At<Vec3>(him + kBodyPlace);
  float way = Ask<float>(s, pes_fn_140439F50, analysis, uint32_t(other));
  way = wrap(way);
  Ask(s, pes_fn_140A8F7C0, AddressOf(led), AddressOf(way), kNumbers.lead_m);
  const float distance = std::sqrt((led.z - At<float>(me + kBodyPlace + 8)) * (led.z - At<float>(me + kBodyPlace + 8)) +
                                   (led.x - At<float>(me + kBodyPlace)) * (led.x - At<float>(me + kBodyPlace)));
  const float to_me = Ask<float>(s, pes_fn_140439FE0, analysis, uint32_t(other), uint32_t(player));
  const float aside = Ask<float>(s, pes_fn_140481B00, him + kBodyHeading, to_me);
  float share = 0.0f;
  if (!(kNumbers.side_from_deg >= aside))
    share = aside >= kNumbers.side_full_deg ? 1.0f : (aside - kNumbers.side_from_deg) / (kNumbers.side_full_deg - kNumbers.side_from_deg);
  if (0.0f >= share) return false;
  float extra = share * kNumbers.side_reach_m;
  float reach = extra + kNumbers.reach_m;
  if (stretched) {
    extra += kNumbers.side_reach_m;
    reach += extra;
  }
  reach += kNumbers.lead_m;
  return !(distance > reach);
}

// (the match's AI, the man, stretched, unused here) -> true: within reach
void IsWithinReach(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const int32_t player = int32_t(s.gpr[RDX]);
  const bool stretched = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = Reaches(s, match_ai, player, stretched);
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14096F9A0, IsWithinReach, 1)
