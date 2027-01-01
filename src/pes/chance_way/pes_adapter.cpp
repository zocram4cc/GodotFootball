// The chance run's searches for a place (asked by src/pes/chance_run), read from and written to PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A627E0) X(140A48A10) X(140A48A30) X(140A489D0) X(140A4C720) X(140439EF0) X(14043A0A0) X(14043C430) X(140A71560) X(140A71990)                \
  X(141E532D0) X(140458740) X(140A6C6D0) X(140A92D40) X(140A64030) X(14069CD40) X(140A90FD0) X(1405A3080) X(1405A0EC0) X(1405A1310)                \
  X(14066F200) X(1406613F0) X(140A4FEA0) X(140A53DA0) X(140A4F720) X(14066E900) X(14066DAD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::chance_way::BestPlace;
using pes::chance_way::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisDepthLines = 0x44, kDepthLineBytes = 0x14, kAnalysisBall = 0x2482C;
constexpr uint64_t kBodyPlace = 0x55C, kBodyVelocity = 0x574;
constexpr uint64_t kTeamWayFaced = 0x250, kTeamForward = 0x254, kTeamLaneValues = 0xBAB4, kTeamLaneRuns = 0x4C00;
constexpr uint64_t kPitch = 0x2AA8, kPitchHalfLength_probe = 0x4, kPitchBoxHalfWidth = 0x14, kPitchHalfLength = 0x18, kPitchWideBeyond = 0x1C;
constexpr uint64_t kMatchOfMain = 0x270, kMatchManIsIn = 0x1748;
constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;

// Where PES's stack stands inside the function while it calls: what its callees leave there is read again by some.
class PesFrame {
 public:
  PesFrame(PesState& s, uint64_t bytes) : s_(s), bytes_(bytes) { s_.gpr[RSP] -= bytes_; }
  ~PesFrame() { s_.gpr[RSP] += bytes_; }

 private:
  PesState& s_;
  const uint64_t bytes_;
};

// One search for one man: what it looks at first, and the questions both searches ask about each lane.
class Search {
 public:
  Search(PesState& s, uint64_t match_ai, uint32_t player)
      : s_(s), match_ai_(match_ai), player_(player), side_(int32_t(player) > 10 && int32_t(player) < kPlayers),
        slot_(player < uint32_t(kPlayers) ? player % kTeamSize : 0) {}

 protected:

  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }

  uint32_t Holder() { return Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0); }
  uint64_t Body(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t Team(uint32_t side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Analysis() const { return At<uint64_t>(match_ai_ + kAnalysisOfMatchAi); }
  static float Pitch(uint64_t field) { return At<float>(At<uint64_t>(Main() + kPitch) + field); }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  float AngleBetween(float a, float b) { return std::fabs(Ask<float>(pes_fn_14043A0A0, a, b)); }
  uint32_t Opponents() const { return side_ ^ 1; }
  float DefendersLine() const { return At<float>(Analysis() + kAnalysisDepthLines + Opponents() * kDepthLineBytes); }
  bool HasRole(int role) {
    const uint64_t team = Team(side_);
    const uint64_t roles = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    return Ask<bool>(pes_fn_140A64030, player_, role, roles, team);
  }

  // Calls f(opponent) for each opponent on the pitch whose lane value (OPEN what it is) is not 0, until f answers true.
  template <typename F>
  bool AnyOpponent(uint64_t match, F f) {
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t other = Opponents() * kTeamSize + i;
      if (other >= uint32_t(kPlayers) || !At<uint8_t>(match + kMatchManIsIn + other)) continue;
      if (At<int32_t>(Team(Opponents()) + kTeamLaneRuns + 4 * i) == 0) continue;
      if (f(other)) return true;
    }
    return false;
  }

  // An opponent can reach the ball's way from the ball to `to` before a ball of that speed has passed him (INF).
  bool CutsTheWay(const Vec3& to, uint64_t other, float speed, uint8_t flag) {
    float at_speed = speed;
    return 0.0f <= Ask<float>(pes_fn_14069CD40, Analysis() + kAnalysisBall, AddressOf(to), my_place_, other + kBodyPlace,
                              AddressOf(at_speed), flag);
  }

  // Half a second from now, where he will be.
  void ForeseeHisPlace() {
    const uint32_t ticks = uint32_t(int64_t(TicksPerSecond() * 0.5f + 0.5f));
    const uint64_t body = Body(player_);
    const float t = float(ticks);
    foreseen_z_ = t * At<float>(body + kBodyVelocity + 8) + At<float>(body + kBodyPlace + 8);
    foreseen_x_ = t * At<float>(body + kBodyVelocity) + At<float>(body + kBodyPlace);
  }

  float HisHeading() {
    const uint64_t body = Body(player_);
    return Ask<float>(pes_fn_140458740, body, kNumbers.heading_speed / TicksPerSecond());
  }

  // His way from where he will be to the place, in degrees.
  float WayTo(const Vec3& place) {
    if (place.z == foreseen_z_ && place.x == foreseen_x_) return 0.0f;
    float angle = Ask<float>(pes_fn_140A92D40, place.x - foreseen_x_, place.z - foreseen_z_);
    if (0.0f > angle) angle += kTurn;
    return angle * kDegrees;
  }

  // He runs, and the way his team faces: a running man does not double back.
  void LookWhetherHeRuns(const Vec3& velocity) {
    const float running_at = Ask<float>(pes_fn_14043C430, kNumbers.running_speed_of);
    running_ = false;
    if (AngleBetween(way_faced_, heading_) < kNumbers.running_heading_max_deg) {
      const float speed = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
      running_ = running_at * kNumbers.running_share < speed;
    }
  }

  bool OwnSideRefuses(const Vec3& place) {
    if (Ask<bool>(pes_fn_1405A3080, match_ai_, player_, AddressOf(place), 0, uint8_t(1))) return true;
    if (Ask<bool>(pes_fn_1405A0EC0, match_ai_, AddressOf(place))) return true;
    if (Ask<bool>(pes_fn_1405A1310, match_ai_, player_, AddressOf(place), 0.0f)) return true;
    if (!Ask<bool>(pes_fn_14066F200, match_ai_, player_, AddressOf(place))) return true;
    return !Ask<bool>(pes_fn_1406613F0, match_ai_, player_, AddressOf(place));
  }

  float DistanceToPlace(const Vec3& place) const {
    const Vec3& me = At<Vec3>(my_place_);
    return std::sqrt(pes::chance_way::DistanceSquared(me.x, me.z, place.x, place.z));
  }
  bool WayBlocked(float angle, float distance) {
    return Ask<bool>(pes_fn_140A4FEA0, match_ai_, side_, my_place_, angle, kNumbers.blocked_kmh, distance + kNumbers.blocked_extra_m, 0.0f,
                     uint8_t(1));
  }
  bool Crowded(const Vec3& place) {
    const bool first = Ask<bool>(pes_fn_140A53DA0, match_ai_, player_, AddressOf(place), 0.0f, kNumbers.free_place_angle_deg, kNumbers.free_place_m, 0.0f);
    const uint8_t second =
        Ask<uint8_t>(pes_fn_140A4F720, match_ai_, AddressOf(place), side_, kNumbers.free_place_m, uint8_t(0), uint16_t(0));
    return second > uint8_t(first);
  }

  // The nearest opponent to the place and to the ball's way there, both squared. False: one cuts the way.
  bool RoomAt(const Vec3& place, uint64_t match, float& nearest, float& line_room) {
    nearest = 1000.0f;
    line_room = 10000.0f;
    return !AnyOpponent(match, [&](uint32_t other) {
      const uint64_t body = Body(other);
      const Vec3& at = At<Vec3>(body + kBodyPlace);
      const float to_place = pes::chance_way::DistanceSquared(at.x, at.z, place.x, place.z);
      if (to_place < nearest) nearest = to_place;
      Vec3 closest{};
      Ask(pes_fn_140A90FD0, AddressOf(closest), Analysis() + kAnalysisBall, AddressOf(place), body + kBodyPlace);
      float to_way = pes::chance_way::DistanceSquared(at.x, at.z, closest.x, closest.z);
      if (0.0f > closest.y) to_way = 1000.0f;
      if (to_way < line_room) line_room = to_way;
      return CutsTheWay(place, body, kNumbers.opponent_speed_far_mps, 1);
    });
  }

  // What both searches ask last; true: the place is taken into `best` and written out.
  bool Weigh(const Vec3& place, float distance, uint64_t match, bool opponent_near_way, BestPlace& best, uint64_t out) {
    float nearest, line_room;
    if (!RoomAt(place, match, nearest, line_room)) return false;
    const float short_of_it = distance - kNumbers.nearest_slack_m;
    if (short_of_it * short_of_it > nearest) return false;
    if (!Ask<bool>(pes_fn_14066E900, match_ai_, player_, AddressOf(place), 0)) return false;
    if (!Ask<bool>(pes_fn_14066DAD0, match_ai_, player_, AddressOf(place), uint8_t(opponent_near_way), uint8_t(0))) return false;
    const float across = std::fabs(At<float>(Analysis() + kAnalysisBall + 8) - place.z);
    if (!best.Takes(line_room, across)) return false;
    At<Vec3>(out) = place;
    return true;
  }

  // The first opponent who can reach the ball's way to the man himself.
  bool OpponentOnTheWayToHim(uint64_t match) {
    return AnyOpponent(match, [&](uint32_t other) {
      return CutsTheWay(At<Vec3>(my_place_), Body(other), kNumbers.opponent_speed_near_mps, 1);
    });
  }

  PesState& s_;
  const uint64_t match_ai_;
  const uint32_t player_, side_, slot_;
  uint64_t my_place_ = 0;
  float way_faced_ = 0.0f, heading_ = 0.0f, foreseen_x_ = 0.0f, foreseen_z_ = 0.0f;
  bool running_ = false;
};

// The search beside the defenders' line: a place on it, across from the ball.
class AlongTheLine : Search {
 public:
  using Search::Search;
  static constexpr uint64_t kFrameBytes = 0x1B8;  // of PES's 0x1406718F0

  bool Find(uint64_t out) {
    if (Holder() >= uint32_t(kPlayers)) return false;
    const uint64_t body = Body(player_);
    const Vec3& ball = At<Vec3>(Analysis() + kAnalysisBall);
    my_place_ = body + kBodyPlace;
    const Vec3& me = At<Vec3>(my_place_);
    const int8_t forward = At<int8_t>(Team(side_) + kTeamForward);
    if (float(forward) * ball.x > Pitch(kPitchHalfLength) - kNumbers.wing_short_of_goal_line_m) return false;
    const float wide = Pitch(kPitchWideBeyond);
    if (std::fabs(ball.z) > wide && (std::fabs(me.z) > std::fabs(ball.z) || std::fabs(me.z - ball.z) > kNumbers.wing_ball_across_own_side_m))
      return false;
    if (!Ask<bool>(pes_fn_140A4C720, ball.x, me.x, uint8_t(forward), kNumbers.wing_ball_ahead_of_halfway_m)) return false;
    const float across = std::fabs(me.z - ball.z);
    if (across > kNumbers.wing_ball_across_max_m || kNumbers.wing_ball_across_min_m > across) return false;

    way_faced_ = At<float>(Team(side_) + kTeamWayFaced);
    const float to_ball = Ask<float>(pes_fn_140439EF0, AddressOf(ball), my_place_);
    const float ball_aside = AngleBetween(way_faced_, to_ball);
    if (ball_aside > kNumbers.facing_away_max_deg) return false;
    if (std::fabs(me.z) > wide && ball_aside < kNumbers.wide_man_facing_min_deg) return false;
    const float line = DefendersLine();
    if (std::fabs(ball.x - line) > kNumbers.line_depth_max_m) return false;

    const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
    const bool opponent_near_way = OpponentOnTheWayToHim(match);

    Vec3 probe_plus{ball.x, ball.y, ball.z + kNumbers.probe_toward_m}, probe_minus{ball.x, ball.y, ball.z - kNumbers.probe_toward_m};
    const float length = Pitch(kPitchHalfLength_probe);
    uint8_t lane = Ask<uint8_t>(pes_fn_140A71560, length, AddressOf(probe_plus));
    const uint8_t last = Ask<uint8_t>(pes_fn_140A71560, length, AddressOf(probe_minus));
    ForeseeHisPlace();
    heading_ = HisHeading();
    const uint64_t moving = Body(player_);
    const float speed_tick = kNumbers.heading_speed / TicksPerSecond();
    Vec3 unused{};
    const Vec3 velocity = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, moving, AddressOf(unused), speed_tick));
    LookWhetherHeRuns(velocity);

    const bool stays_in_box_width = HasRole(2) || HasRole(3);
    const float box = Pitch(kPitchBoxHalfWidth);
    BestPlace best;
    for (; lane <= last; ++lane) {
      const Vec3 place{line, 0.0f, Ask<float>(pes_fn_140A71990, length, lane)};
      if (stays_in_box_width && std::fabs(place.z) > box) continue;
      if (!pes::chance_way::OnTheBallsSideOfHim(place.z, me.z, At<float>(Analysis() + kAnalysisBall + 8))) continue;
      const float angle = WayTo(place);
      if (AngleBetween(way_faced_, angle) < kNumbers.turn_away_min_deg) continue;
      if (running_ && AngleBetween(angle, heading_) > kNumbers.running_turn_max_deg) continue;
      if (kNumbers.place_across_min_m > std::fabs(me.z - place.z)) continue;
      if (!pes::chance_way::BeyondTheBallFromHim(place.z, me.z, At<float>(Analysis() + kAnalysisBall + 8))) continue;
      if (At<int32_t>(Team(side_) + kTeamLaneValues + (uint64_t(slot_) * 0x21 + lane) * 4) < kNumbers.lane_value_min) continue;
      if (OwnSideRefuses(place)) continue;
      const float distance = DistanceToPlace(place);
      if (WayBlocked(angle, distance)) continue;
      if (Crowded(place)) continue;
      Weigh(place, distance, match, opponent_near_way, best, out);
    }
    return best.Found();
  }
};

// (the match's AI, the man, the place to fill) -> true: there is one
void ChanceWayAlongTheLine(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const PesFrame frame(s, AlongTheLine::kFrameBytes);
  s.gpr[RAX] = AlongTheLine(s, match_ai, player).Find(out);
}

}  // namespace

PES_REPLACE_ANSWERS(1406718F0, ChanceWayAlongTheLine, 1, {s.gpr[R8], sizeof(Vec3)})
