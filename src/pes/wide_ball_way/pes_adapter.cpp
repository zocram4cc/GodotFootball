// A man goes with the ball out wide (0x140605570), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(141E5D4C0) X(1405A0D20) X(140A3E190) X(140A48A10) X(140A4C9A0) X(140A48A30) X(140A714E0) X(140A4C720) X(140A4F1E0) X(140439EF0)                \
  X(14043A0A0) X(1405975C0) X(140A62180) X(1406405C0) X(1405969B0) X(140A4FEA0) X(1405A4830) X(140596C30) X(140A76240) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::wide_ball_way::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0x148, kContextMatchAi = 0x0, kContextRegistry = 0x10, kContextSide = 0x18, kObjectOn = 0xD7;
constexpr uint64_t kMatchAiPasses = 0xE0, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kBodyPlace = 0x55C;
constexpr uint64_t kAnalysisDepthLines = 0x44, kAnalysisOtherLines = 0x38, kLineBytes = 0x14, kManMarks = 0xB2;
constexpr uint64_t kAnalysisOpenIfBallAbove = 0x22D6E, kAnalysisOpenIfBallBelow = 0x22E36;  // a byte a man
constexpr uint64_t kTeamWayFaced = 0x250, kTeamForward = 0x254, kTeamPositions = 0x4C00, kTeamPlaceAcross = 0x4B54, kPlaceBytes = 12;
constexpr uint64_t kTeamOwnBlock = 0xC48, kTeamStates = 0xA2A0;
constexpr uint64_t kPitch = 0x2AA8, kPitchSideLine = 0x4, kPitchBoxHalfWidth = 0x14, kPitchHalfLength = 0x18, kPitchWideBeyond = 0x1C;
constexpr uint64_t kMatchOfMain = 0x270, kMatchManIsIn = 0x1748;

float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }
float Pitch(uint64_t field) { return At<float>(At<uint64_t>(Main() + kPitch) + field); }

class Run {
 public:
  Run(PesState& s, uint64_t context, uint32_t player) : s_(s), context_(context), player_(player) {}

  bool Goes() {
    const uint64_t object = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(context_ + kContextRegistry), kNumbers.registry_object);
    if (At<uint8_t>(object + kObjectOn) == 0) return false;
    if (!Ask<bool>(pes_fn_1405A0D20, MatchAi(), player_)) return false;
    if (At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(MatchAi() + kMatchAiPasses), 0)) == kNumbers.pass_kind_out) return false;
    me_ = Body(player_) + kBodyPlace;
    const uint64_t analysis = At<uint64_t>(MatchAi() + kAnalysisOfMatchAi);
    const uint64_t ball_at = analysis + kAnalysisBall;
    const Vec3& ball = At<Vec3>(ball_at);
    const Vec3& me = At<Vec3>(me_);
    if (std::fabs(ball.z) > Pitch(kPitchSideLine) - kNumbers.ball_off_side_line_m) return false;
    if (!Ask<bool>(pes_fn_140A4C9A0, MatchAi(), player_, kNumbers.gap_m)) return false;

    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), Side());
    forward_ = At<uint8_t>(team + kTeamForward);
    const uint64_t marks = Ask<uint64_t>(pes_fn_140A714E0, analysis, forward_);
    if (player_ >= uint32_t(kPlayers) || At<uint8_t>(marks + player_ + kManMarks) == 0) return false;
    if (Margin(ball.x, me.x, 0.0f)) return false;

    const float their_line = At<float>(analysis + kAnalysisDepthLines + Theirs() * kLineBytes);
    int32_t zone = Ask<int32_t>(pes_fn_140A4F1E0, ball_at, forward_);
    const float way = float(int8_t(forward_));
    const float ball_x = ball.x;
    if (way * ball_x > Pitch(kPitchHalfLength) - kNumbers.deep_zone_m) zone = 0;
    if (kNumbers.ball_wide_m > std::fabs(ball.z)) return false;
    if (!Margin(their_line, ball_x, zone != 0 ? kNumbers.line_margin_zone_m : kNumbers.line_margin_m)) return false;

    const float faced = At<float>(team + kTeamWayFaced);
    const float to_ball = Ask<float>(pes_fn_140439EF0, me_, ball_at);
    const float least_off = zone != 0 ? kNumbers.team_way_off_zone_deg : kNumbers.team_way_off_deg;
    if (least_off > std::fabs(Ask<float>(pes_fn_14043A0A0, faced, to_ball))) return false;
    if (Ask<uint8_t>(pes_fn_1405975C0, MatchAi(), Side(), uint8_t(1), 0) >= kNumbers.count_too_many) return false;
    const uint32_t slot = player_ % kTeamSize;
    if (At<int32_t>(team + kTeamPositions + 4 * slot) <= kNumbers.positions_out) return false;
    Ask(pes_fn_140A62180, MatchAi(), Side(), 3);
    if (Ask<bool>(pes_fn_1406405C0, MatchAi(), team + kTeamOwnBlock, player_, 0)) {
      if (!(std::fabs(At<float>(team + kTeamPlaceAcross + kPlaceBytes * slot) - ball.z) <= kNumbers.place_across_m) &&
          kNumbers.place_ball_wide_m > std::fabs(ball.z))
        return false;
    }
    if (zone != 0) {
      if (!(std::fabs(me.z) <= Pitch(kPitchWideBeyond)) && std::fabs(me.z) > std::fabs(ball.z)) return false;
      const uint64_t again = Ask<uint64_t>(pes_fn_140A714E0, analysis, forward_);
      if (At<uint8_t>(again + player_ + kManMarks) < 3 &&
          Margin(At<float>(analysis + kAnalysisOtherLines + int64_t(int32_t(Side())) * kLineBytes), ball.x, kNumbers.their_margin_m))
        return false;
    }
    const uint32_t passer = Ask<uint32_t>(pes_fn_1405969B0, MatchAi(), Side());
    const uint64_t passers_body = Body(passer);
    if (Margin(At<float>(passers_body + kBodyPlace), me.x, kNumbers.passer_margin_m)) return false;
    return NothingInTheWay(analysis, ball_at, passer, zone, faced);
  }

 private:
  bool NothingInTheWay(uint64_t analysis, uint64_t ball_at, uint32_t passer, int32_t zone, float faced) {
    const Vec3& ball = At<Vec3>(ball_at);
    const Vec3& me = At<Vec3>(me_);
    const uint64_t bytes = ball.z > 0.0f ? kAnalysisOpenIfBallAbove : kAnalysisOpenIfBallBelow;
    const bool open = passer < uint32_t(kPlayers) && At<uint8_t>(analysis + passer + bytes) != 0;
    if (!(std::fabs(me.z - ball.z) <= (open ? kNumbers.across_max_m : kNumbers.across_max_open_m))) return false;
    const float box = Pitch(kPitchBoxHalfWidth), wide = Pitch(kPitchWideBeyond);
    // The point the ball would be played to, across past the ball.
    const float point_z = Sign(ball.z - me.z) * kNumbers.beyond_ball_m + ball.z;
    const float point_x = ball.x;
    if (std::fabs(me.z) < wide) {
      if (!Ask<bool>(pes_fn_140A4FEA0, MatchAi(), Side(), me_, faced, kNumbers.way_deg, kNumbers.way_reach_m, kNumbers.way_extra_m, uint8_t(1)) &&
          Ask<bool>(pes_fn_140A4C9A0, MatchAi(), player_, kNumbers.gap_further_m) && std::fabs(point_z) > std::fabs(me.z))
        return false;
    }
    const bool by_the_line = open && std::fabs(point_z) > std::fabs(me.z) && std::fabs(point_z) > wide - kNumbers.by_the_line_m;

    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = Side() * kTeamSize + i;
      if (mate == player_ || mate >= uint32_t(kPlayers) || mate == passer) continue;
      const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
      if (!At<uint8_t>(match + kMatchManIsIn + mate)) continue;
      const uint64_t at_address = Body(mate) + kBodyPlace;
      const Vec3& at = At<Vec3>(at_address);
      if (Sign(point_z) == Sign(at.z) && std::fabs(point_z) > wide) {
        const uint64_t mates_team = Ask<uint64_t>(pes_fn_140A48A30, Main(), Side());
        if (At<int32_t>(mates_team + kTeamStates + 4 * i) == kNumbers.state_taken) return false;
      }
      if (by_the_line && Sign(point_z) == Sign(at.z) && std::fabs(at.z) > std::fabs(me.z) &&
          std::fabs(me.z - at.z) > kNumbers.mate_across_m && std::fabs(at.z) > wide) {
        if (kNumbers.mate_along_m > std::fabs(me.x - at.x)) return false;
        if (Margin(me.x, at.x, 0.0f)) return false;
      }
      if (!(kNumbers.mate_by_point_m <= std::fabs(point_z - at.z))) {
        if (std::fabs(ball.z) > box || zone != 0 || !(kNumbers.mate_along_m <= std::fabs(at.x - ball.x))) {
          if (Ask<bool>(pes_fn_140A4C9A0, MatchAi(), mate, kNumbers.mate_gap_m)) return false;
          if (Margin(me.x, at.x, kNumbers.mate_along_m)) return false;
        }
      }
      if (std::fabs(ball.z) > wide && Sign(ball.z) == Sign(at.z) && std::fabs(at.z) > std::fabs(ball.z) &&
          !Ask<bool>(pes_fn_1405A4830, MatchAi(), mate, 0, uint8_t(1))) {
        alignas(16) float where[4] = {};
        Ask(pes_fn_140596C30, AddressOf(where), MatchAi(), mate);
        if (std::fabs(where[2]) > wide) return false;
      }
      if (kNumbers.mate_near_point_m2 > (at.z - point_z) * (at.z - point_z) + (at.x - point_x) * (at.x - point_x)) return false;
      if (!(kNumbers.mate_level_m <= std::fabs(at.x - me.x)) && Sign(me.z) == Sign(at.z)) {
        const uint64_t his_point = Ask<uint64_t>(pes_fn_140A76240, Body(mate));
        const float heads = Ask<float>(pes_fn_140439EF0, at_address, his_point);
        float to_point = 0.0f;
        if (!(point_z == at.z && point_x == at.x)) {
          to_point = Ask<float>(pes_fn_140A92D40, point_x - at.x, point_z - at.z);
          if (0.0f > to_point) to_point += 6.2831854820251465f;
          to_point *= 57.2957763671875f;
        }
        if (kNumbers.mate_heading_off_deg > std::fabs(Ask<float>(pes_fn_14043A0A0, heads, to_point))) return false;
      }
    }
    return true;
  }

  // PES's test of one x against another along the side's way (0x140A4C720).
  bool Margin(float x, float than, float margin) { return Ask<bool>(pes_fn_140A4C720, x, than, forward_, margin); }
  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }
  uint64_t Body(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t MatchAi() const { return At<uint64_t>(context_ + kContextMatchAi); }
  uint32_t Side() const { return At<uint32_t>(context_ + kContextSide); }
  uint32_t Theirs() const { return Side() <= 1 ? uint32_t(Side() == 0) : 0; }

  PesState& s_;
  const uint64_t context_;
  const uint32_t player_;
  uint64_t me_ = 0;
  uint8_t forward_ = 0;
};

// (what the manager handed out, the man) -> true: he goes
void GoesWithTheBallWide(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = Run(s, context, player).Goes();
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140605570, GoesWithTheBallWide, 1)
