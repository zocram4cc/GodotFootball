// Between PES's match and choice.hpp: the walk over the analysis' places, with PES's questions in PES's order.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "choice.hpp"

#define PES_FUNCTIONS(X)                                                                                                                \
  X(140A48A10) X(140A71260) X(140A92D40) X(14043A0A0) X(140A62850) X(1405969B0) X(140619F30) X(140A76240) X(1404587B0) X(141E532D0)     \
  X(14061B3A0) X(140A4FEA0) X(1404F6700) X(14069CD40) X(140A4C720) X(140439FE0) X(14061A400)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using namespace pes::box_point;

constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisPlaceCount = 0x1CB0C, kAnalysisPlaces = 0x1CB10, kPlaceBytes = 20;
constexpr uint64_t kBodyPlace = 0x55C, kBodyWay = 0x554, kTeamForward = 0x254, kTeamWay = 0x250, kTeamHasMan = 0xB8E8, kTeamMan = 0xB8D4;
constexpr uint64_t kField = 0x2AA8, kMatchSettings = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kEntryBelow = 0x1A8;  // eight registers and 0x168 bytes
constexpr float kFullTurn = 360.0f;

struct Search {
  PesState& s;
  const Numbers& n;
  uint64_t context;  // (teams, team record, ., side)
  uint32_t man;

  float Bearing(const Spot& from, const Spot& to) {
    if (to.z == from.z && to.x == from.x) return 0.0f;
    constexpr float kFullTurnRadians = 6.2831855f, kDegrees = 57.295776f;
    float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > radians) radians += kFullTurnRadians;
    return radians * kDegrees;
  }
  float Signed(float a, float b) { return CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b); }
  float Off(float a, float b) { return std::fabs(Signed(a, b)); }
  float Rate() { return CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  uint32_t Side() { return At<uint32_t>(context + 0x18); }
  uint32_t Theirs() { return Side() <= 1 ? uint32_t(Side() == 0) : 0; }
  int Number(uint32_t player) { return CallFromPesFrame<int32_t>(s, pes_fn_1404587B0, player); }
  // Whether somebody of `team`, not in `mask`, is in the arc from `from`.
  bool Somebody(uint32_t team, const Spot& from, float radius, float angle, float arc, uint8_t frames, uint32_t mask) {
    return CallFromPesFrame<bool>(s, pes_fn_14061B3A0, At<uint64_t>(context), team, AddressOf(from), radius, angle, arc, frames, mask);
  }
  uint8_t FifthOfASecond() {
    float frames = Rate() * 0.2f;
    frames += 0.5f;
    return uint8_t(uint64_t(frames));
  }
  uint8_t ASecond() { return uint8_t(uint64_t(Rate() + 0.5f)); }

  bool Run(Spot& out) {
    const uint64_t teams = At<uint64_t>(context);
    const uint64_t analysis = At<uint64_t>(teams + 0x18);
    const uint64_t record = At<uint64_t>(context + 8);
    const Spot& ball = At<Spot>(analysis + kAnalysisBall);
    const int8_t forward = At<int8_t>(record + kTeamForward);
    const float toward = float(forward);
    Area area{};
    {
      const uint64_t field = At<uint64_t>(Main() + kField);
      area.line_x = At<float>(field + 0x18);
      area.half_width = At<float>(field + 0x14);
      area.ball_wide_z = At<float>(field + 0x1C);
    }
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
    const Spot& mine = At<Spot>(body + kBodyPlace);
    const float way = At<float>(At<uint64_t>(context + 8) + kTeamWay);
    const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, uint32_t(uint8_t(forward)));
    // Backwards for him.
    float back = At<float>(table + 4 * int64_t(int32_t(man))) + 180.0f;
    if (0.0f > back)
      back += kFullTurn;
    else if (!(back < kFullTurn))
      back -= kFullTurn;
    const float to_ball = Bearing(mine, ball);
    const uint32_t number = man <= 21 ? man % 11 : 0;

    uint32_t chosen = 255, chosens_marker = 255;
    if (At<uint8_t>(At<uint64_t>(context + 8) + kTeamHasMan) != 0) {
      chosen = At<uint32_t>(At<uint64_t>(context + 8) + kTeamMan);
      if (chosen <= 21) chosens_marker = CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, At<uint64_t>(context), chosen);
    }
    area.ball_deep_x = At<float>(At<uint64_t>(Main() + kField) + 0x10);
    const uint32_t q = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, At<uint64_t>(context), Side());
    const uint64_t qs = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), q);

    // From the byline: the ball is level with the goal area, and that man heads across.
    bool byline = false;
    if (area.ball_wide_z > std::fabs(ball.z) && toward * ball.x > area.ball_deep_x - 4.0f)
      byline = 90.0f > Off(way, At<float>(qs + kBodyWay));

    Best best;
    for (uint8_t i = 0; uint32_t(i) < At<uint32_t>(analysis + kAnalysisPlaceCount); ++i) {
      float entry[5];
      for (int k = 0; k < 5; ++k) entry[k] = At<float>(analysis + kAnalysisPlaces + kPlaceBytes * i + 4 * k);
      Spot place{};
      if (!CallFromPesFrame<bool>(s, pes_fn_140619F30, context, man, AddressOf(entry), AddressOf(place))) continue;
      if (!InTheArea(n, area, toward, place) || !CanBeReached(n, area, toward, mine, ball, place)) continue;
      const float reach = SquaredGround(place, mine.x, mine.z);
      if (reach > n.reach_squared) continue;
      const float from_ball = SquaredGround(place, ball.x, ball.z);
      if (n.from_ball_squared > from_ball) continue;
      const float heading = Bearing(mine, place);
      if (Off(back, heading) > n.behind_deg || Off(to_ball, heading) > n.behind_deg) continue;
      const float pass = Bearing(ball, place);
      if (byline && Off(way, pass) > n.byline_turn_deg) continue;
      if (from_ball > n.long_ball_squared) {
        const float turn = Signed(way, heading);
        if (std::fabs(turn) > n.long_ball_turn_deg) {
          const float side = 0.0f > turn ? -1.0f : 1.0f;
          if (CallFromPesFrame<float>(s, pes_fn_1404F6700, Signed(way, to_ball)) != side) continue;
        }
      }
      uint32_t markers = 0;  // the chosen man's marker does not count against the place
      if (!Free(place, ball, mine, number, chosen, chosens_marker, reach, from_ball, heading, pass, way, markers)) continue;
      if (Marked(place, ball, mine, forward, markers, reach, heading, way)) continue;
      const float score = CallFromPesFrame<float>(s, pes_fn_14061A400, context, man, AddressOf(place));
      best.Offer(place, score, reach);
    }
    if (!best.Found()) return false;
    out = best.spot;
    return true;
  }

  // Nobody on the place, nor in his way there, nor in the ball's.
  bool Free(const Spot& place, const Spot& ball, const Spot& mine, uint32_t number, uint32_t chosen, uint32_t chosens_marker, float reach,
            float from_ball, float heading, float pass, float way, uint32_t& theirs) {
    uint32_t own = 1u << (number & 31);
    if (chosen <= 21) {
      const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), chosen);
      const Spot& going = At<Spot>(CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body));
      if (SquaredGround(place, going.x, going.z) > n.chosen_man_m_squared) {
        own |= 1u << (Number(chosen) & 31);
        if (chosens_marker <= 21) theirs |= 1u << (Number(chosens_marker) & 31);
      }
    }
    const uint32_t side_at_start = Side();
    uint8_t frames = FifthOfASecond();
    if (Somebody(side_at_start <= 1 ? uint32_t(side_at_start == 0) : 0, place, n.crowd_m, 0.0f, kFullTurn, frames, theirs)) return false;
    frames = ASecond();
    if (Somebody(Side(), place, n.crowd_m, 0.0f, kFullTurn, frames, own)) return false;
    float lane = std::sqrt(reach);
    uint32_t side = Side();
    frames = FifthOfASecond();
    lane += n.lane_m;
    if (Somebody(side <= 1 ? uint32_t(side == 0) : 0, mine, lane, heading, n.lane_deg, frames, theirs)) return false;
    frames = FifthOfASecond();
    if (Somebody(Side(), mine, lane, heading, n.lane_deg, frames, own)) return false;

    float length = std::sqrt(from_ball);
    if (from_ball > n.ball_far_squared) {
      const float width = length * n.ball_lane_share;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4FEA0, At<uint64_t>(context), Theirs(), AddressOf(ball), pass, n.ball_lane_least_m,
                                 length, width, uint8_t(0)))
        return false;
    }
    if (n.ball_turn_deg > Off(way, pass)) {
      side = Side();
      frames = FifthOfASecond();
      length += n.lane_m;
      if (Somebody(side <= 1 ? uint32_t(side == 0) : 0, ball, length, pass, n.lane_deg, frames, theirs)) return false;
    }
    return true;
  }

  // An opponent who gets there, or who stands between him and the place.
  bool Marked(const Spot& place, const Spot& ball, const Spot& mine, int8_t forward, uint32_t skip, float reach,
              float heading, float way) {
    bool goal_side = false;
    for (int k = 0; k < 11; ++k) {
      const uint32_t opponent = Theirs() * 11 + uint32_t(k);
      if (opponent > 21 || At<uint8_t>(At<uint64_t>(Main() + kMatchSettings) + kOnPitch + opponent) == 0) continue;
      if ((int32_t(skip) >> (opponent % 11)) & 1) continue;
      const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
      const Spot& his = At<Spot>(body + kBodyPlace);
      float limit = n.opponent_speed;
      if (CallFromPesFrame<float>(s, pes_fn_14069CD40, AddressOf(ball), AddressOf(place), AddressOf(mine), AddressOf(his),
                                  AddressOf(limit), uint8_t(1)) >= 0.0f)
        return true;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4C720, place.x, his.x, uint32_t(uint8_t(forward)), 0.0f)) continue;
      if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, mine.x, his.x, uint32_t(uint8_t(forward)), 1.0f)) continue;
      if (SquaredGround(place, his.x, his.z) > reach) continue;
      const float to_him = CallFromPesFrame<float>(s, pes_fn_140439FE0, At<uint64_t>(At<uint64_t>(context) + 0x18), man, opponent);
      if (Off(way, to_him) > n.goalside_turn_deg) continue;
      if (!(Off(heading, to_him) > n.goalside_cone_deg)) goal_side = true;
    }
    return goal_side;
  }
};

// (context, man, out) -> whether one was found
void PlaceInTheArea(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  Search search{s, kPes, s.gpr[RCX], uint32_t(s.gpr[RDX])};
  const uint64_t out = s.gpr[R8];
  s.gpr[RSP] -= kEntryBelow;
  Spot found{};
  const bool any = search.Run(found);
  s.gpr[RSP] += kEntryBelow;
  if (any) At<Spot>(out) = found;
  s.gpr[RAX] = any;
}

}  // namespace

PES_REPLACE_ANSWERS(1406192D0, PlaceInTheArea, 1, {s.gpr[8], 12})
