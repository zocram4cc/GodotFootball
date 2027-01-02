// What a place costs a man (0x14061A160), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A92D40(PesState& s);
void pes_fn_14043A0A0(PesState& s);
void pes_fn_140A71260(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::place_cost::kNumbers;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kFrameBytes = 0x98, kContextMatchAi = 0x0, kContextTeam = 0x8;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBallAcross = 0x24834, kBodyPlace = 0x55C, kTeamWayFaced = 0x250, kTeamForward = 0x254;

// (what the manager handed out, the man, the place) -> the cost
void CostOfThePlace(PesState& s) {
  const uint64_t context = s.gpr[RCX], place_at = s.gpr[R8];
  const int32_t player = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const uint8_t forward = At<uint8_t>(At<uint64_t>(context + kContextTeam) + kTeamForward);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(player));
  const Vec3 place = At<Vec3>(place_at), me = At<Vec3>(body + kBodyPlace);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(context + kContextMatchAi) + kAnalysisOfMatchAi);
  float cost = std::sqrt((me.z - place.z) * (me.z - place.z) + (me.x - place.x) * (me.x - place.x));
  const float faced = At<float>(At<uint64_t>(context + kContextTeam) + kTeamWayFaced);
  float way = 0.0f;
  if (!(place.z == me.z && place.x == me.x)) {
    way = CallFromPesFrame<float>(s, pes_fn_140A92D40, place.x - me.x, place.z - me.z);
    if (0.0f > way) way += 6.2831854820251465f;
    way *= 57.2957763671875f;
  }
  const auto turn_from = [&](float direction) { return std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, direction, way)); };

  const Vec3& now = At<Vec3>(body + kBodyPlace);
  if ((now.z - place.z) * (now.z - place.z) + (now.x - place.x) * (now.x - place.x) > kNumbers.near_m2 &&
      turn_from(faced) > kNumbers.off_team_way_max_deg)
    cost += kNumbers.penalty_m;

  const uint64_t directions = CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, forward);
  float reverse = At<float>(directions + 4 * int64_t(player)) + 180.0f;
  if (!(0.0f > reverse)) {
    if (reverse >= 360.0f) reverse += -360.0f;
  } else {
    reverse += 360.0f;
  }
  if (turn_from(reverse) > kNumbers.off_direction_max_deg) cost += kNumbers.penalty_m;

  const float across = At<float>(body + kBodyPlace + 8);
  const bool place_side = 0.0f > At<float>(place_at + 8) - across;
  const bool ball_side = 0.0f > At<float>(analysis + kAnalysisBallAcross) - across;
  if (place_side != ball_side && turn_from(faced) > kNumbers.away_from_ball_turn_deg && std::fabs(At<float>(place_at + 8)) > std::fabs(across))
    cost += kNumbers.penalty_m;

  s.gpr[RSP] += kFrameBytes;
  s.set_x_f32(0, cost);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14061A160, CostOfThePlace)
