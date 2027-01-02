// Between PES's match and rules.hpp (0x14212D180): (unused, the answer, what he knows) -> whether he answers.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(14063E960) X(140A4C8E0) X(140A57800) X(14061E7C0) X(140A6C6D0) X(140A4E250) X(140A6E3C0) X(1404C8E60) X(140439FE0) X(14043A0A0) \
  X(140458740) X(14043A020) X(140477130) X(140470EB0) X(140A90D80) X(140A6CF70) X(140474C40) X(140439F90) X(14043B8B0) X(140A4E720) \
  X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::carrier::Main;
using pes::carrier::Thought;
using pes::carrier::Vec3;
using namespace pes::carrier_cross_behind;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
// PES's stack below its caller's, and where the things lent to its functions lie on it.
constexpr uint64_t kFrame = 0x200, kVelocityAt = 0x60, kHisAt = 0x70, kHisThenAt = 0x80, kTheirsAt = 0x90, kTheirsThenAt = 0xA0, kMeetAt = 0xB0,
                   kBallAt = 0xC0, kBearingAt = 0xD0;
constexpr float kSlowest_m_s = 0.6944444f;  // 2.5 km/h
constexpr uint64_t kPlansCourse = 0xC0, kMotionFacing = 0x554;

class Across {
 public:
  Across(PesState& s, const Thought& t, uint64_t stack) : s_(s), t_(t), stack_(stack) {}

  // The bearing he takes the ball on, if all of it holds.
  bool Find(float& bearing, float& course) {
    const Numbers& n = kPes;
    const uint32_t me = uint32_t(t_.he->player);
    const int side = t_.he->side, forward = int(t_.he->forward);
    course = At<float>(reinterpret_cast<uint64_t>(t_.plans) + kPlansCourse);
    const uint64_t analysis = At<uint64_t>(t_.teams + pes::touch::kTeamsAnalysis), ball = At<uint64_t>(Main() + 0x40);
    const uint64_t mine = Motion(me);
    if (!Ask<bool>(pes_fn_14063E960, t_.teams, me, n.skill)) return false;
    if (Ask<bool>(pes_fn_140A4C8E0, t_.teams, me)) return false;
    if (At<float>(Ask<uint64_t>(pes_fn_140A57800, ball) + 4) > n.ball_low) return false;
    if (!(n.goal_squared > Ask<float>(pes_fn_14061E7C0, analysis, forward, me))) return false;

    const Vec3& velocity = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, mine, stack_ + kVelocityAt, Slowest()));
    const float speed = std::sqrt(velocity.z * velocity.z + velocity.x * velocity.x);
    const float pace = n.pace_m / (TicksPerSecond() * n.pace_s);
    if (speed >= pace) return false;
    if (Ask<uint8_t>(pes_fn_140A4E250, t_.teams, me, n.opponents_near_m, uint8_t{0}) > n.opponents_near_most) return false;

    const int other = side > 1 ? 0 : side == 0;
    const auto& nearest = At<pes::touch::Ranking>(analysis + pes::touch::kAnalysisNearest);
    const uint32_t him = nearest.men[other][0].number;
    if (him >= 22) return false;
    const uint64_t theirs = Motion(him);
    const pes::touch::Doing& doing = pes::touch::DoingOf(s_, him);
    const uint64_t team = pes::touch::TeamOf(s_, other);
    if (At<int32_t>(team + pes::touch::kTeamPlaceKinds + 4 * (him % 11)) == pes::touch::kGoalkeeper) return false;
    if (Ask<bool>(pes_fn_140A6E3C0, AddressOf(doing))) return false;
    if (At<uint8_t>(AddressOf(doing) + 1) == n.down_motion) return false;

    const float his_to_ball = Ask<float>(pes_fn_1404C8E60, analysis, him);
    const float seen = Ask<float>(pes_fn_140439FE0, analysis, me, him);
    const float off = std::fabs(Ask<float>(pes_fn_14043A0A0, course, seen));
    if (!IsTheOpponentOnTheBall(his_to_ball, off, Ask<float>(pes_fn_1404C8E60, analysis, me), n)) return false;
    if (At<float>(Ask<uint64_t>(pes_fn_140A57800, ball) + 4) > n.ball_low_again) return false;

    if (std::fabs(Ask<float>(pes_fn_14043A0A0, course, RunsTo(mine))) > n.running_as_headed) return false;
    if (Ask<float>(pes_fn_14043A020, RunsTo(mine), mine + kMotionFacing) > n.running_as_headed) return false;
    if (!(n.his_least_kmh <= Ask<float>(pes_fn_140477130, mine))) return false;
    if (n.opponent_least_kmh > Ask<float>(pes_fn_140477130, theirs)) return false;
    if (Ask<float>(pes_fn_14043A020, RunsTo(theirs), theirs + kMotionFacing) > n.opponent_runs_as_he_faces) return false;
    const float beside = std::fabs(Ask<float>(pes_fn_14043A0A0, course, Ask<float>(pes_fn_140439FE0, analysis, me, him)));
    if (!IsBesideHisCourse(beside)) return false;

    // Both ways drawn ahead: they must head within a right angle of each other and meet near him.
    Drawn(mine, kHisAt, kHisThenAt);
    Drawn(theirs, kTheirsAt, kTheirsThenAt);
    const float their_run = RunsTo(theirs);
    if (!(n.ways_apart > std::fabs(Ask<float>(pes_fn_14043A0A0, RunsTo(mine), their_run)))) return false;
    At<Vec3>(stack_ + kMeetAt) = {};
    if (!Ask<bool>(pes_fn_140A90D80, stack_ + kMeetAt, stack_ + kHisAt, stack_ + kHisThenAt, stack_ + kTheirsAt, stack_ + kTheirsThenAt)) return false;
    const Vec3 &at = At<Vec3>(mine + pes::carrier::kMotionPosition), &meet = At<Vec3>(stack_ + kMeetAt);
    const float z = at.z - meet.z, x = at.x - meet.x;
    if (!(n.meet_squared > z * z + x * x)) return false;

    const float from_ball = At<float>(analysis + pes::touch::kAnalysisWayToHim + 4 * uint64_t(him));
    const float runs_off = Ask<float>(pes_fn_14043A0A0, RunsTo(mine), from_ball);  // his own run, not the opponent's
    if (!(n.opponent_from_the_ball_way > std::fabs(runs_off))) return false;

    const uint32_t ticks = Ask<uint32_t>(pes_fn_141E532E0);
    At<Vec3>(stack_ + kBallAt) = At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball, ticks / uint32_t(n.ball_ahead_part)));
    const float to_him = At<float>(Ask<uint64_t>(pes_fn_140474C40, stack_ + kBallAt, stack_ + kBearingAt, theirs + pes::carrier::kMotionPosition));
    bearing = PastTheOpponent(to_him, runs_off);
    if (0.0f > bearing) return false;
    const float to_the_goal = Ask<float>(pes_fn_140439F90, analysis, forward, me);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, to_the_goal, bearing)) > n.off_the_goal) return false;

    const float apart = Ask<float>(pes_fn_14043B8B0, analysis, me, him) + n.from_more;
    const uint32_t ahead = Ask<uint32_t>(pes_fn_141E532E0) / uint32_t(n.cone_ahead_part);
    return !Ask<bool>(pes_fn_140A4E720, t_.teams, me, bearing, n.cone, apart + n.reach_more, uint8_t(ahead), uint8_t{1}, apart);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion(uint32_t player) { return AddressOf(pes::touch::MotionOf(s_, player)); }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  float Slowest() { return kSlowest_m_s / TicksPerSecond(); }
  float RunsTo(uint64_t motion) { return Ask<float>(pes_fn_140458740, motion, Slowest()); }
  void Drawn(uint64_t motion, uint64_t from, uint64_t to) {
    At<Vec3>(stack_ + from) = At<Vec3>(motion + pes::carrier::kMotionPosition);
    At<Vec3>(stack_ + to) = At<Vec3>(stack_ + from);
    Ask<void>(pes_fn_140470EB0, stack_ + to, RunsTo(motion), kPes.ahead_m);
  }

  PesState& s_;
  const Thought& t_;
  const uint64_t stack_;
};

void TurnAcross(PesState& s) {
  const uint64_t answer = s.gpr[RDX], entry = s.gpr[RSP];
  const Thought& t = At<Thought>(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Across across(s, t, entry - kFrame + 0x60);
  float bearing = 0, course = 0;
  const bool found = across.Find(bearing, course);
  if (found) {
    At<float>(answer + 0xC) = bearing;
    At<int32_t>(answer) = kAct;
    At<int32_t>(answer + 8) = kKind;
    At<int8_t>(answer + 0x10) = CallFromPesFrame<float>(s, pes_fn_14043A0A0, course, bearing) > 0.0f ? 1 : -1;
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(14212D180, TurnAcross, 1, {s.gpr[RDX], 0x14})
