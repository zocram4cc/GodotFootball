// UNPROVEN: not built, not compared. The arithmetic keeps PES's order of operations.
#include "race.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A62850) X(140456EA0) X(140A48A10) X(141E532D0) X(140655760) X(1405A0D20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::point_race {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kTeamForwardByte = 0x254, kTeamMarksByte = 0x558, kMotionVelocity = 0x574;
const Numbers& n = kPes;

}  // namespace

float Rate(PesState& s, uint64_t teams, int32_t man, uint64_t point) {
  const int32_t side = man >= 11 && man < 22;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const auto team = [&](int of) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), of); };
  const auto body = [&](uint32_t of) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), of); };
  const auto fps = [&] { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto frames_in = [&](float seconds) { return uint32_t(int64_t(fps() * seconds + 0.5f)); };

  const uint64_t own = team(side);
  const uint32_t holder = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, teams, man);
  alignas(16) int32_t cell[4] = {side};
  const int32_t other = pes::CallFromPesFrame<int32_t>(s, pes_fn_140456EA0, AddressOf(cell));

  // The nearest of theirs to the point who marks him or nobody.
  uint32_t nearest = 0xFF;
  float best = n.start_squared;
  for (int i = 0; i < 11; ++i) {
    const int32_t them = other * 11 + i;
    if (uint32_t(them) > 21 || At<uint8_t>(match + kMatchOnThePitch + them) == 0) continue;
    const uint32_t marks = At<uint32_t>(team(other) + kTeamMarksByte + 4 * i);
    if (marks <= 21 && marks != uint32_t(man)) continue;
    const Vec3& at = At<Vec3>(body(uint32_t(them)) + kMotionPosition);
    const Vec3& to = At<Vec3>(point);
    const float dx = at.x - to.x, dz = at.z - to.z;
    const float d = dz * dz + dx * dx;
    if (best > d) best = d, nearest = uint32_t(them);
  }

  const float ahead = float(frames_in(n.look_ahead));
  const uint64_t me = body(uint32_t(man));
  const Vec3 &at = At<Vec3>(me + kMotionPosition), &runs = At<Vec3>(me + kMotionVelocity);
  const float my_z = ahead * runs.z + at.z, my_x = ahead * runs.x + at.x;
  const int8_t forward = At<int8_t>(own + kTeamForwardByte);
  const int32_t mine = pes::CallFromPesFrame<int32_t>(s, pes_fn_140655760, teams, man, point, 0);

  float rate = 1.0f;
  for (int turn = 0; turn < 2; ++turn) {
    const uint32_t him = turn == 0 ? holder : nearest;
    if (him > 21) continue;
    if (turn == 1 && (holder == nearest || pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, teams, him) <= 21)) continue;
    const float t = float(frames_in(n.look_ahead));
    const uint64_t his = body(him);
    const Vec3 &where = At<Vec3>(his + kMotionPosition), &goes = At<Vec3>(his + kMotionVelocity);
    const float his_z = t * goes.z + where.z, his_x = t * goes.x + where.x;
    if (float(forward) * my_x > float(forward) * his_x) continue;
    int32_t lead = pes::CallFromPesFrame<int32_t>(s, pes_fn_140655760, teams, him, point, 0) - mine;
    lead += int32_t(int64_t(fps() * n.grace + 0.5f));
    if (pes::CallFromPesFrame<bool>(s, pes_fn_1405A0D20, teams, man) && n.close_x > std::fabs(my_x - his_x) &&
        n.close_z > std::fabs(my_z - his_z))
      lead += int32_t(int64_t(fps() * n.close_grace + 0.5f));
    const float all = float(frames_in(n.look_ahead));
    float share = float(lead);
    if (!(0.0f < share))
      share = 0.0f;
    else
      share = share < all ? share / all : 1.0f;
    rate = share < rate ? share : rate;
  }
  return rate;
}

}  // namespace pes::point_race
