// Between PES's match and space.hpp: the thought of a pass into space (0x142129110), which mate it goes to (0x142125140), whether it can be played to one
// (0x1421226C0), and whether he stands behind the line of the defence (0x1421225E0). Other thoughts of PES's ask the last three too.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "space.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A4EE40) X(140A57800) X(14211CB00) X(14063E270) X(14063E010) X(140A4F720) X(1404C8E00) X(140439F90) X(14061E7C0) X(1404C8EA0) X(140439EF0) \
  X(140A8F7C0) X(14063CD90) X(140474C40) X(14063D2F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_space;
using pes::At;
using pes::Call;
using pes::Signed;
using pes::Wrapped;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kViewInDanger = 0x31C1, kViewUnknown_31C0 = 0x31C0;

class Space : Man {
 public:
  Space(PesState& s, const Thought& t) : Man(s, t), attack_(At<float>(Team(SideOf(Me())) + kTeamAttack)) {}

  void Think(Answer& answer) {
    constexpr int kPlayThrough = 4;  // INF: the plan that has a mate for it already
    if (GoesHimself() || senses_.shot_is_blocked) return;
    if (!senses_.has_the_ball && At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall))).y > n_.highest_ball) return;
    const uint32_t mate = plans_.chosen == kPlayThrough ? Planned() : Best();
    if (mate == kNobody) return;
    answer.act = kPass, answer.receiver = int32_t(mate), answer.how = kThrough;
    if (plans_.chosen == kPlayThrough) return;
    const int nth = Nth(mate);
    if (Call<bool>(s_, pes_fn_14063E270, teams_, mate, 0) && PressureOn(view_, nth).room >= n_.with_room && passes_.to_feet[nth].openness >= n_.with_openness)
      answer.how = kToFeet;
  }

  uint32_t Best() {
    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = Mate(nth);
      if (mate == Me() || !CanBePlayedTo(mate) || !IsWorthIt(mate)) continue;
      if (!IsPlayer(best) || IsBetter(mate, best)) best = mate;
    }
    return best;
  }

  bool IsBehindTheDefence(uint32_t mate) {
    if (!IsPlayer(mate)) return false;
    return BeyondTheDefence(Place(mate)) >= 0;
  }

  bool CanBePlayedTo(uint32_t mate) {
    const auto& n = n_.mate;
    if (!IsPlayer(mate) || passes_.mate[mate % kTeamSize] != kCanGetIt) return false;
    const PassTo& pass = passes_.into_space[mate % kTeamSize];
    const Vec3 &his = Place(mate), &mine = Place(Me());
    constexpr uint64_t kOffsideLine = 0x44, kOfASide = 0x14;
    if (he_.forward * his.x > At<float>(analysis_ + kOffsideLine + Others() * kOfASide) * he_.forward) return false;
    if (he_.forward * pass.to.x > FieldAt(kFieldSpotLine)) return false;
    if (ScoreAsReceiver(Me()) > ScoreAsReceiver(mate)) return false;
    if (plans_.unknown_C4 == kThroughTheMiddle && SeesTheGoalWorse(mate)) return false;

    const float distance = std::sqrt(Squared(senses_.ball.x - pass.to.x, senses_.ball.z - pass.to.z));
    if (distance < n.nearest) return false;
    if (Call<float>(s_, pes_fn_1404C8EA0, analysis_, he_.player, mate) < n.beside_squared && RunsApart(Me(), mate) < n.same_way) return false;
    const float along = std::abs(senses_.ball.x - his.x), across = std::abs(senses_.ball.z - his.z);
    if (along > n.along || across + along > n.along_and_across || pass.difficulty > n.difficulty) return false;
    if (!(distance < n.far) || pass.openness < n.wide_open) {
      const float turn = senses_.has_the_ball && distance < n.far ? n.turn_with_the_ball : n.turn;
      const float bearing = Call<float>(s_, pes_fn_140439EF0, AddressOf(mine), AddressOf(pass.to));
      if (std::abs(Signed(Wrapped(bearing) - senses_.facing)) >= turn) return false;
    }
    return NobodyWhereItStarts(pass) && NobodyWhereHeRuns(mate, pass, mine, his);
  }

 private:
  static constexpr const Numbers& n_ = kPes;
  static constexpr uint64_t kTeamAttack = 0x250;
  static constexpr int kThroughTheMiddle = 1;  // INF

  float ToTheGoal(uint32_t player) { return Call<float>(s_, pes_fn_1404C8E00, analysis_, Way(), player); }
  float RunsApart(uint32_t a, uint32_t b) { return Turned(RunsTo(a), RunsTo(b)); }
  float ScoreAsReceiver(uint32_t player) const {
    constexpr uint64_t kScores = 0x898, kEach = 0x1C;
    return At<float>(view_ + kScores + kEach * uint64_t(Nth(player)));
  }
  bool GoesHimself() {
    const auto& n = n_.goes_himself;
    if (!goal_.IsInRange() || !IsFree(Me(), Place(Me()), attack_, n.lane, n.lane_angle, n.lane_width, 0)) return false;
    const uint32_t opponent = Call<uint32_t>(s_, pes_fn_140A4EE40, teams_, SideOf(Me()) ^ 1, AddressOf(senses_.ball), 0);
    return IsPlayer(opponent) && SquaredTo(PlaceIn(opponent, ticks_ / n.opponent_ahead_ticks), senses_.ball) > n.opponent_from_ball * n.opponent_from_ball;
  }

  // The mate his plan has in mind.
  uint32_t Planned() {
    constexpr int kChosen = 10;
    struct Memory {
      uint8_t unknown_00, unknown_01, unknown_02[2];
      uint32_t mate;
    };
    const Memory& plan = At<Memory>(Call<uint64_t>(s_, pes_fn_14211CB00, AddressOf(plans_), kChosen));
    if (!IsPlayer(plan.mate) || (plan.unknown_00 && !plan.unknown_01) || !CanBePlayedTo(plan.mate) || !IsWhereItHurts(plan.mate)) return kNobody;
    return plan.mate;
  }

  // Close to the goal, or behind the line of the defence.
  bool IsWhereItHurts(uint32_t mate) {
    const Vec3 goal = {int8_t(Way()) == 1 ? FieldAt(kFieldHalfLength) : -FieldAt(kFieldHalfLength), 0, 0};
    return !(SquaredTo(passes_.into_space[mate % kTeamSize].to, goal) > n_.close_to_goal * n_.close_to_goal) || IsBehindTheDefence(mate);
  }

  bool IsWorthIt(uint32_t mate) {
    const auto& n = n_.choice;
    if (!IsWhereItHurts(mate)) return false;
    const float to_goal = ToTheGoal(mate);
    if (ToTheGoal(Me()) > to_goal && !goal_.IsInFront() && to_goal < n.at_the_goal &&
        Call<bool>(s_, pes_fn_14063E010, teams_, mate, ticks_ / n.seen_ahead_ticks))
      return true;
    return HasAWayToTheGoal(mate, to_goal);
  }

  bool HasAWayToTheGoal(uint32_t mate, float to_goal) {
    const auto& n = n_.choice;
    const int action = Action(mate);
    if (action == kSpaceRunChance || action == kOneTwoRun) return true;
    const Vec3 &mine = Place(Me()), &his = Place(mate), &to = passes_.into_space[mate % kTeamSize].to;
    const uint32_t ahead = ticks_ / n.ahead_ticks;
    const Vec3 then = PlaceIn(mate, ahead);
    const bool place_is_near = std::sqrt(Squared(mine.x - to.x, mine.z - to.z)) < n.near;
    if (!place_is_near && !(std::sqrt(Squared(mine.x - his.x, mine.z - his.z)) < n.near) &&
        Call<bool>(s_, pes_fn_140A4F720, teams_, AddressOf(then), SideOf(Me()) ^ 1, n.alone_within, uint8_t(ahead), 0))
      return false;
    const float kmh = Kmh(mate), turned = Turned(attack_, RunsTo(mate));
    if (turned < n.runs_at_goal && (kmh > n.runs || (place_is_near && kmh > n.runs_near))) return true;
    if (IsFree(mate, then, Call<float>(s_, pes_fn_140439F90, analysis_, Way(), mate), to_goal, n.lane_angle, n.lane_width, ahead)) return true;
    // Farther from the middle than the ball, wide of the goal area and not in the box yet.
    return !At<uint8_t>(view_ + kViewUnknown_31C0) && !(std::abs(senses_.ball.z) > std::abs(to.z)) && !(kmh > 0 && turned > n.runs_across) &&
           he_.forward * to.x < FieldAt(kFieldBoxLine) && std::abs(to.z) > FieldAt(kFieldGoalAreaHalfWidth) &&
           IsFree(mate, then, attack_, n.lane, n.lane_angle, n.lane_width, ahead);
  }

  bool IsBetter(uint32_t mate, uint32_t than) {
    if (goal_.IsInFront() && goal_.IsInRange()) {
      const auto seen = [&](uint32_t player) { return Call<float>(s_, pes_fn_14061E7C0, analysis_, Way(), player); };
      return seen(than) > seen(mate);
    }
    const float his = std::abs(Place(mate).z), other = std::abs(Place(than).z);
    return he_.attacking_area == 0 ? his > other : other > his;  // through the wings, through the middle
  }

  bool SeesTheGoalWorse(uint32_t mate) {
    const auto& n = n_.mate;
    if (goal_.depth > 1 && !(he_.forward * senses_.ball.x > FieldAt(kFieldBoxLine) - n.from_box_line)) return false;
    if (At<uint8_t>(view_ + kViewUnknown_31C0)) return true;
    const Goal seen = GoalSeenBy(mate, TicksIn(n.ahead_s));
    const float farther = seen.distance - goal_.distance;  // the angle counts only if this is a NaN
    return seen.sector > goal_.sector || (seen.sector == goal_.sector && (farther > 0 || (!(6 > farther) && seen.angle > goal_.angle)));
  }

  bool NobodyWhereItStarts(const PassTo& pass) {
    const auto& n = n_.mate.start;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    struct {
      Vec3 from;
      float direction, length, angle, width;
    } lane = {senses_.ball, pass.direction, n.length, n.angle, n.width};
    Call(s_, pes_fn_140A8F7C0, AddressOf(lane.from), AddressOf(pass.direction), n.from_ball);
    Found found;
    Call(s_, pes_fn_14063CD90, AddressOf(found), teams_, he_.player, Others(), AddressOf(lane), 0, 0, 0, kNobodyLeftOut);
    return found.count == 0;
  }

  bool NobodyWhereHeRuns(uint32_t mate, const PassTo& pass, const Vec3& mine, const Vec3& his) {
    const auto& n = n_.mate.opponents;
    constexpr uint32_t kUnknown = 0xFFFF00FF;
    float to_the_place;
    Call(s_, pes_fn_140474C40, AddressOf(his), AddressOf(to_the_place), AddressOf(pass.to));
    const float direction = LooksFor(attack_, to_the_place), reach = Reach(std::abs(mine.x - his.x), std::abs(mine.z - his.z));
    const uint32_t ahead = TicksIn(n_.mate.ahead_s);
    const Vec3 then = PlaceIn(mate, ahead);
    Found found;
    Call(s_, pes_fn_14063D2F0, AddressOf(found), teams_, he_.player, Others(), AddressOf(then), AddressOf(direction), reach, n.angle, 0.0f, 0, ahead, 0, kUnknown);
    for (uint32_t i = 0; i < found.count; ++i)
      if (const uint32_t opponent = found.man[i].player; IsPlayer(opponent) && IsInTheWay(opponent, mate, mine, his)) return false;
    return true;
  }

  bool IsInTheWay(uint32_t opponent, uint32_t mate, const Vec3& mine, const Vec3& his) {
    const auto& n = n_.mate.opponents;
    const Vec3& at = Place(opponent);
    if (SquaredTo(senses_.ball, PlaceIn(opponent, ticks_ / n.ahead_ticks)) > n.from_ball_squared &&
        std::abs(mine.x - his.x) * n.part_of_the_way > std::abs(his.x - at.x))
      return true;
    const float mate_across = std::abs(senses_.ball.z - his.z), across = std::abs(senses_.ball.z - at.z);
    const auto facing = [&](uint32_t player) { return At<float>(Motion(player) + kMotionFacing); };
    if (!(across > mate_across + n.outside) && std::abs(Signed(facing(opponent) - facing(mate))) < n.turned && RunsApart(mate, opponent) < n.runs_apart) return true;
    // His nearest man is this mate: he must not be ahead of him.
    constexpr uint64_t kDistances = 0x22E4C, kOfAMan = 200, kOfASide = 0x58;  // for every man all others, nearest first
    if (At<uint32_t>(analysis_ + kDistances + kOfAMan * opponent + kOfASide * uint64_t(he_.side)) != mate) return false;
    const uint32_t ahead = ticks_ / n.first_ahead_ticks;
    return PlaceIn(opponent, ahead).x * he_.forward > (across > mate_across ? n.outside_start : 0.0f) + PlaceIn(mate, ahead).x * he_.forward;
  }

  float attack_;  // the direction of his team's attack
};

// (PES's thought of a pass into space, room for the answer, what he knows)
void ThinkOfAPassIntoSpace(PesState& s) {
  Answer& answer = At<Answer>(s.gpr[RDX]);
  Space(s, At<Thought>(s.gpr[R8])).Think(answer);
}

// (what he knows, the lane is looked at: not read): the mate's number, 255 for nobody
void MateInSpace(PesState& s) { s.gpr[RAX] = Space(s, At<Thought>(s.gpr[RCX])).Best(); }

// (what he knows, the mate): both
void CanBePlayedIntoSpace(PesState& s) {
  const uint32_t mate = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Space(s, At<Thought>(s.gpr[RCX])).CanBePlayedTo(mate);
}
void IsBehindTheDefence(PesState& s) {
  const uint32_t mate = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Space(s, At<Thought>(s.gpr[RCX])).IsBehindTheDefence(mate);
}

}  // namespace

PES_REPLACE(142129110, ThinkOfAPassIntoSpace, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE_ANSWERS(142125140, MateInSpace, 4)
PES_REPLACE_ANSWERS(1421226C0, CanBePlayedIntoSpace, 1)
PES_REPLACE_ANSWERS(1421225E0, IsBehindTheDefence, 1)
