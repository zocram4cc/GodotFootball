// The place led away from a point (0x140596560), read from and written to PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A4F210) X(140A48A10) X(140439E50) X(140A928C0) X(140A8F7C0) X(140A544D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::lead_place::kNumbers;
using pes::lead_place::ShortWay;
using pes::lead_place::Sign;
using pes::lead_place::Wrap;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kFrameBytes = 0x88;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBallAcross = 0x24834, kBodyPlace = 0x55C, kTeamForward = 0x254, kPitch = 0x2AA8;

// (the match's AI, the man, the point, a direction wanted or below 0) -> the point moved on by 7 m, kept on the pitch
void LeadThePoint(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], point_at = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const float wanted = s.x_f32(3);
  s.gpr[RSP] -= kFrameBytes;
  const uint32_t side = int32_t(player) > 10 && int32_t(player) < kPlayers;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  float team_way = 0.0f, way = 0.0f;
  CallFromPesFrame(s, pes_fn_140A4F210, AddressOf(team_way), At<uint8_t>(team + kTeamForward));
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  CallFromPesFrame(s, pes_fn_140439E50, AddressOf(way), body + kBodyPlace, point_at);

  // The ball and the point on the same side of him, across.
  const auto same_side = [&] {
    const float me = At<float>(body + kBodyPlace + 8);
    const float ball = At<float>(At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kAnalysisBallAcross);
    return Sign(ball - me) == Sign(At<float>(point_at + 8) - me);
  };

  if (0.0f > wanted || wanted == team_way) {
    // Only a way further than this from the team's own is changed.
    if (std::fabs(ShortWay(team_way - way)) > kNumbers.along_team_way_deg) {
      if (!same_side()) {
        way = Sign(ShortWay(way - team_way)) * kNumbers.along_team_way_deg + team_way;
        way = Wrap(way);
      } else {
        const float step = std::fabs(ShortWay(way - team_way)) * kNumbers.turned_share;
        float turned = 0.0f;
        const uint64_t answer =
            CallFromPesFrame<uint64_t>(s, pes_fn_140A928C0, AddressOf(turned), AddressOf(team_way), AddressOf(way), step);
        if (answer != AddressOf(way)) way = At<float>(answer);
      }
    }
  } else if (!same_side()) {
    way = Wrap(wanted);
  } else {
    // The wanted direction where it leaves the team's way further than his own to the point.
    const float own = std::fabs(ShortWay(way - team_way));
    const float asked = std::fabs(ShortWay(Wrap(wanted) - team_way));
    if (asked > own) way = Wrap(wanted);
  }

  CallFromPesFrame(s, pes_fn_140A8F7C0, point_at, AddressOf(way), kNumbers.lead_m);
  CallFromPesFrame(s, pes_fn_140A544D0, At<uint64_t>(Main() + kPitch), point_at, 0.0f, 0.0f);
  s.gpr[RSP] += kFrameBytes;
}

}  // namespace

PES_REPLACE(140596560, LeadThePoint, {s.gpr[R8], sizeof(Vec3)})
