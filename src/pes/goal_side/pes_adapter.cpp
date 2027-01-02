// How many degrees a place is outside the cone from a man to the goal (0x140526430; nought: goal side of him). UNPROVEN.
#include <bit>
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"
#include "rules.hpp"

void pes_fn_140A92D40(PesState& s);
void pes_fn_140439E50(PesState& s);
void pes_fn_14043A0A0(PesState& s);

namespace {

using pes::At;

enum Register { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMain = 0x1436F3DC8;

float Bearing(PesState& s, float to_x, float to_z, float from_x, float from_z, float full_rad, float degrees) {
  if (from_z == to_z && from_x == to_x) return 0.0f;
  float angle = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
  if (0.0f > angle) angle += full_rad;
  return angle * degrees;
}

float Outside(PesState& s, uint64_t place, uint64_t him, int8_t way, bool keep_middle) {
  namespace rules = pes::goal_side;
  const rules::Numbers n;
  const uint64_t main = At<uint64_t>(kMain), state = At<uint64_t>(main + 0x270);
  const int32_t kind = At<int32_t>(state + 0x116C);  // OPEN: the kind of restart INF
  if (kind == 2 && At<int32_t>(state + 0x1554) != 2 && At<int32_t>(state + 0x11D4) == 0) return 0.0f;
  if (kind == 3 && At<int32_t>(state + 0x1554) == 5) return 0.0f;

  const float mine_x = At<float>(place), mine_z = At<float>(place + 8);
  const float his_x = At<float>(him), his_z = At<float>(him + 8);
  const float towards = float(-int(way));
  float goal[3] = {towards * At<float>(At<uint64_t>(main + 0x2AA8)), 0.0f, 0.0f};
  // from him to the place (the sum as PES's: nought when the two are one)
  const float to_place = Bearing(s, mine_x, mine_z, his_x, his_z, n.full_rad, n.degrees);
  const float ax = his_x - mine_x, az = his_z - mine_z;
  const float apart = std::sqrt(az * az + ax * ax);
  const float gz = his_z - 0.0f, gx = his_x - goal[0];
  const float to_goal_squared = gz * gz + gx * gx;
  float to_goal = 0.0f;
  pes::CallFromPesFrame(s, pes_fn_140439E50, reinterpret_cast<uint64_t>(&to_goal), him, reinterpret_cast<uint64_t>(goal));

  const float place_deg = rules::Positive(to_place, n.full_deg);
  float off, cone;
  if (n.near_squared > to_goal_squared) {
    off = rules::Between(place_deg, to_goal, n.half_deg, n.full_deg);
    cone = n.near_cone_deg;
  } else if (!(n.far_squared > to_goal_squared) && !keep_middle) {
    // Far out: against straight at the goal line from the place, not from him to the goal
    const float line_x = towards * At<float>(At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8));
    float straight = 0.0f;
    if (!(line_x == At<float>(place)))
      straight = rules::Positive(Bearing(s, line_x, At<float>(place + 8), At<float>(place), At<float>(place + 8), n.full_rad, n.degrees), n.full_deg);
    off = rules::Between(place_deg, straight, n.half_deg, n.full_deg);
    cone = rules::Closeness(apart, n.close_full_m, n.close_none_m) * n.close_extra_deg + n.far_cone_deg;
  } else {
    off = rules::Between(place_deg, to_goal, n.half_deg, n.full_deg);
    cone = rules::Closeness(apart, n.close_full_m, n.close_none_m) * n.close_extra_deg + n.middle_cone_deg;
  }
  if (!(off > cone)) return 0.0f;
  return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, off, cone));
}

// (unused, place, him, way, keep_middle) -> degrees
void GoalSide(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // one register and 0xA0 bytes
  const uint64_t place = s.gpr[RDX], him = s.gpr[R8];
  const int8_t way = int8_t(s.gpr[R9]);
  const bool keep_middle = uint8_t(s.rd(s.gpr[RSP] + 0x28, 1)) != 0;
  s.gpr[RSP] -= kBelow;
  const float outside = Outside(s, place, him, way, keep_middle);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(outside);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140526430, GoalSide)
