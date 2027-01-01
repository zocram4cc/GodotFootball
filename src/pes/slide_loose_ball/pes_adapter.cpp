// Between PES's match and rules.hpp: 0x140973000 (a thinker {+4 man, +0x38 teams}, the ball's place, urgency) -> al. Asked by 0x140971BA0, the slide.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A489F0) X(140A48A10) X(140A48910) X(140A714A0) X(140A4EE40) X(140A4DD60) X(140A62FE0) X(140A3E190) X(140A60300)  \
  X(140A50E00) X(140A6E5E0) X(140A57720) X(140439F50) X(140481B00) X(140A6E3C0) X(140A58320) X(140439EF0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::slide_loose_ball;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMain = 0x1436F3DC8, kPlaceOfFour = 5140, kPlaceElse = 5152;

uint64_t Main() { return At<uint64_t>(kMain); }

Vec3 Foot(PesState& s, uint64_t info) {
  const bool four = Call<int32_t>(s, pes_fn_140A58320, info) == kNumbers.foot_question;
  return At<Vec3>(info + (four ? kPlaceOfFour : kPlaceElse));
}

bool MaySlide(PesState& s, uint64_t he, uint64_t point, int urgency) {
  const Numbers& n = kNumbers;
  const int32_t first = At<int32_t>(he + 4);
  const int side = first >= 11 && first < 22 ? 1 : 0;
  const uint64_t teams = At<uint64_t>(he + 0x38);
  const uint64_t block = At<uint64_t>(teams + 0x18), events = At<uint64_t>(teams + 0xE0);
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t info = Call<uint64_t>(s, pes_fn_140A489F0, Main(), At<int32_t>(he + 4));
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), At<int32_t>(he + 4));
  const uint8_t direction = At<uint8_t>(team + 0x254);
  const int32_t man = At<int32_t>(he + 4);
  const uint64_t ball = At<uint64_t>(Main() + 0x40);
  const Distances& from = At<Distances>(Call<uint64_t>(s, pes_fn_140A714A0, block, direction));
  float squared = 0.f;
  if (uint32_t(man) <= 21) squared = from.of[man >= 11 ? 1 : 0][from.rank[man]].distance_squared;
  if (!(n.least_from_goal_m < std::sqrt(squared))) return false;

  const int32_t other = Call<int32_t>(s, pes_fn_140A4EE40, teams, side, point, 0);
  if (uint32_t(other) <= 21 && n.mate_has_it >= Call<float>(s, pes_fn_140A4DD60, teams, other, point)) return false;
  uint64_t mine = Call<uint64_t>(s, pes_fn_140A62FE0, teams, At<int32_t>(he + 4));
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, events, 0);
  if (Call<bool>(s, pes_fn_140A60300, event + 4, AddressOf(mine))) return false;
  if (At<float>(point + 4) > n.ball_low_m) return false;
  const int32_t him = Call<int32_t>(s, pes_fn_140A50E00, teams, At<int32_t>(he + 4));
  if (uint32_t(him) > 21) return false;
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, Main(), him);
  const uint64_t his_info = Call<uint64_t>(s, pes_fn_140A489F0, Main(), him);
  const uint64_t his_motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), him);
  const float his = Call<float>(s, pes_fn_140A4DD60, teams, him, point);
  if (urgency < n.early) {
    if (float(int8_t(direction)) * At<float>(point) > 0.f) return false;
    if (n.opponent_least >= his) return false;
    if (urgency < 1 && Call<bool>(s, pes_fn_140A6E5E0, int(At<int8_t>(body + 1)))) return false;
  }

  const Vec3& speed = At<Vec3>(Call<uint64_t>(s, pes_fn_140A57720, ball));
  const float kmh = std::sqrt(speed.x * speed.x + speed.z * speed.z) * n.kmh_per_mps;
  if (!(n.fast_ball_kmh <= kmh) && his > MostForASlowBall(urgency)) return false;
  const float to_him = Call<float>(s, pes_fn_140439F50, block, him);
  if (Call<float>(s, pes_fn_140481B00, his_motion + 0x554, to_him) > n.opponent_facing_deg) return false;
  if (Call<bool>(s, pes_fn_140A6E3C0, body)) return false;
  if (At<uint8_t>(body + 1) == n.down_action) return false;

  const Vec3 my_place = Foot(s, info);
  const Vec3 his_place = Foot(s, his_info);
  const float of_me = Call<float>(s, pes_fn_140A4DD60, teams, At<int32_t>(he + 4), AddressOf(my_place));
  const float of_him = Call<float>(s, pes_fn_140A4DD60, teams, him, AddressOf(his_place));
  if (std::abs(of_me - of_him) > MostUnequal(urgency)) return false;
  if (urgency >= n.sure) return true;
  const float to_ball = Call<float>(s, pes_fn_140439EF0, his_motion + 0x55C, point);
  const float to_me = Call<float>(s, pes_fn_140439EF0, his_motion + 0x55C, motion + 0x55C);
  return !(std::abs(Call<float>(s, pes_fn_14043A0A0, to_ball, to_me)) > n.from_side_deg);
}

// (thinker, place, urgency) -> al
void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0xD8;  // seven registers and 0xA0 bytes
  const uint64_t he = s.gpr[RCX], point = s.gpr[RDX];
  const int urgency = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const bool answer = MaySlide(s, he, point, urgency);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140973000, Asked, 1, {s.gpr[RCX] + 4, 4})
