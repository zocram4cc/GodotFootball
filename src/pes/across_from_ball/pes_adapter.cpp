// Between PES's match and rules.hpp: 0x140616CB0 ({teams, .., +0x18 side}, man) -> al, asked by 0x140615AC0.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A4C9A0) X(140A48A10) X(140A48A30) X(140A4C720) X(140A62850) X(140A53DA0) X(140A627E0) X(140A50250) X(14043A0A0) X(141E532D0) \
  X(140A6C6D0) X(140458740) X(1404C8DC0) X(140596C30) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::across_from_ball;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8, kBallSeenAt = 0x2482C;
constexpr float kDegrees = 57.2957763671875f, kTurn_rad = 6.2831854820251465f;

uint64_t Main() { return At<uint64_t>(kMain); }

bool Answer(PesState& s, uint64_t asked, int32_t man) {
  const Numbers& n = kNumbers;
  if (Call<bool>(s, pes_fn_140A4C9A0, At<uint64_t>(asked), man, n.first_margin)) return false;
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const uint64_t mine = motion + 0x55C;
  const uint64_t ball = At<uint64_t>(At<uint64_t>(asked) + 0x18) + kBallSeenAt;
  if (!AcrossTheRightDistance(std::abs(At<float>(mine + 8) - At<float>(ball + 8)))) return false;
  if (!(std::abs(At<float>(mine) - At<float>(ball)) <= n.along_most_m)) return false;

  const int side = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float my_x = At<float>(mine), ball_x = At<float>(ball);
  const float dx = my_x - ball_x, dz = At<float>(mine + 8) - At<float>(ball + 8);
  if (dz * dz + dx * dx > n.ball_squared_m) return false;
  if (!Call<bool>(s, pes_fn_140A4C720, ball_x, my_x, At<uint8_t>(team + 0x254), n.line_margin_m)) return false;
  if (!Call<bool>(s, pes_fn_140A4C9A0, At<uint64_t>(asked), man, n.second_margin)) return false;

  const float team_way = At<float>(team + 0x250);
  const int32_t other = Call<int32_t>(s, pes_fn_140A62850, At<uint64_t>(asked), man);
  const uint64_t theirs = Call<uint64_t>(s, pes_fn_140A48A10, Main(), other) + 0x55C;
  if (n.other_along_least_m > std::abs(At<float>(mine) - At<float>(theirs))) return false;
  if (!(std::abs(At<float>(mine + 8) - At<float>(theirs + 8)) <= n.other_across_most_m)) return false;
  if (!Call<bool>(s, pes_fn_140A53DA0, At<uint64_t>(asked), other, mine, team_way, n.room_deg, n.room_m, 0.f)) return false;

  int32_t holder = Call<int32_t>(s, pes_fn_140A627E0, At<uint64_t>(asked), 0);
  const int32_t ours = Call<int32_t>(s, pes_fn_140A50250, At<uint64_t>(asked), At<int32_t>(asked + 0x18), 0);
  if (uint32_t(holder) > 21 && ours != 0) holder = At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), At<int32_t>(asked + 0x18)) + 0x78);
  const float facing = At<float>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), holder) + 0x554);
  if (!(std::abs(Call<float>(s, pes_fn_14043A0A0, team_way, facing)) <= n.against_deg)) return false;

  const float balls_side = SideOf(At<float>(ball + 8) - At<float>(mine + 8));
  float per_frame = n.pace_mps / Call<float>(s, pes_fn_141E532D0);
  Vec3 step;
  const uint64_t moves = Call<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(step), per_frame);
  const float vx = At<float>(moves), vz = At<float>(moves + 8);
  per_frame = n.pace_mps / Call<float>(s, pes_fn_141E532D0);
  const float heading = Call<float>(s, pes_fn_140458740, motion, per_frame);
  const float speed = std::sqrt(vz * vz + vx * vx);
  if (!(speed <= Call<float>(s, pes_fn_1404C8DC0, n.running_kmh))) {
    const float towards = balls_side <= 0.f ? 180.f : 0.f;
    if (n.to_the_ball_deg > std::abs(Call<float>(s, pes_fn_14043A0A0, towards, heading))) return false;
  }

  // Yes when the place 0x140596C30 names is on the ball's side of him; else when it lies almost his team's way.
  Vec3 place;
  Call(s, pes_fn_140596C30, AddressOf(place), At<uint64_t>(asked), man);
  const Vec3& he = At<Vec3>(mine);
  const bool apart = !(place.z == he.z && place.x == he.x);
  if (apart) Call<float>(s, pes_fn_140A92D40, place.x - he.x, place.z - he.z);  // PES asks and drops the answer
  const float ball_side_now = SideOf(At<float>(ball + 8) - he.z), place_side = SideOf(place.z - he.z);
  if (ball_side_now == place_side) return true;
  float bearing = 0.f;
  if (apart) {
    bearing = Call<float>(s, pes_fn_140A92D40, place.x - he.x, place.z - he.z);
    if (0.f > bearing) bearing += kTurn_rad;
    bearing *= kDegrees;
  }
  return std::abs(Call<float>(s, pes_fn_14043A0A0, team_way, bearing)) <= n.other_side_deg;
}

// (asked, man) -> al
void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0x118;  // two registers and 0x108 bytes
  const uint64_t asked = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool answer = Answer(s, asked, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140616CB0, Asked, 1, {s.gpr[RCX], 0x1C})
