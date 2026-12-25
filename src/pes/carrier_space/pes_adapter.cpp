// Between PES's match and space.hpp: the thought of a pass into space (0x142129110), which mate it goes to (0x142125140), whether it can be played to one
// (0x1421226C0), and whether he stands behind the line of the defence (0x1421225E0). Other thoughts of PES's ask the last three too.
#include <cmath>
#include <cstdint>

#include "../angles.hpp"
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "space.hpp"

#define PES_FUNCTIONS(X)                                                                                                                           \
  X(140A48A10) X(140A48A30) X(140A8F890) X(14063DE20) X(140A4EE40) X(140A57800) X(14211CB00) X(14063E270) X(14063E010) X(140A4F720) X(1404C8E00)    \
  X(140439F90) X(140477130) X(140458740) X(14061E7C0) X(14063C560) X(140698CC0) X(140698D10) X(1404C8EA0) X(140439EF0) X(140A8F7C0) X(14063CD90) \
  X(140474C40) X(14063D2F0) X(142139650) X(141E532D0) X(141E532E0)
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

constexpr uint32_t kNobody = 255;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18, kFieldSpotLine = 0x20;  // 52.56, 9.16, 36.14 and 41.56 m
constexpr uint64_t kMotionFacing = 0x554, kMotionVelocity = 0x574, kMotionAction = 0x5D0;  // metres a tick
constexpr uint64_t kViewInDanger = 0x31C1, kViewUnknown_31C0 = 0x31C0;
constexpr float kRound = 0.5f;

struct Answer {
  int32_t act, unknown_04, receiver, how;
};
constexpr int kPass = 2;
enum How { kToFeet = 0, kThrough = 3 };

// The opponents in some part of the pitch.
struct Found {
  uint32_t looked_at = kNobody, count = 0;
  struct {
    uint32_t player = kNobody;
    float squared_distance = 0;  // INF
  } man[kTeamSize];
};
static_assert(sizeof(Found) == 0x60);

float Squared(float x, float z) { return z * z + x * x; }

class Space {
 public:
  Space(PesState& s, const Thought& t)
      : s_(s), thought_(t), he_(*t.he), senses_(*t.senses), plans_(*t.plans), teams_(t.teams), view_(t.view), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)),
        passes_(At<Passes>(view_ + kViewPasses)), goal_(GoalOf(view_)), attack_(At<float>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), SideOf(uint32_t(he_.player))) + kTeamAttack)),
        ticks_(Call<uint32_t>(s, pes_fn_141E532E0)), ticks_s_(Call<float>(s, pes_fn_141E532D0)) {}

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
      const uint32_t mate = uint32_t(SideOf(uint32_t(he_.player)) * kTeamSize + nth);
      if (mate == uint32_t(he_.player) || !CanBePlayedTo(mate) || !IsWorthIt(mate)) continue;
      if (!IsPlayer(best) || IsBetter(mate, best)) best = mate;
    }
    return best;
  }

  bool IsBehindTheDefence(uint32_t mate) {
    if (!IsPlayer(mate)) return false;
    constexpr uint64_t kViewDefence = 0x2B0;  // a line across the pitch: how far up it is at each z
    const Vec3& at = Place(mate);
    return he_.forward * at.x - he_.forward * Call<float>(s_, pes_fn_142139650, view_ + kViewDefence, at.z) >= 0;
  }

  bool CanBePlayedTo(uint32_t mate) {
    const auto& n = n_.mate;
    if (!IsPlayer(mate) || passes_.mate[mate % kTeamSize] != kCanGetIt) return false;
    const PassTo& pass = passes_.into_space[mate % kTeamSize];
    const Vec3 &his = Place(mate), &mine = Place(uint32_t(he_.player));
    constexpr uint64_t kOffsideLine = 0x44, kOfASide = 0x14;
    if (he_.forward * his.x > At<float>(analysis_ + kOffsideLine + Others() * kOfASide) * he_.forward) return false;
    if (he_.forward * pass.to.x > FieldAt(kFieldSpotLine)) return false;
    if (ScoreAsReceiver(uint32_t(he_.player)) > ScoreAsReceiver(mate)) return false;
    if (plans_.unknown_C4 == kThroughTheMiddle && SeesTheGoalWorse(mate)) return false;

    const float distance = std::sqrt(Squared(senses_.ball.x - pass.to.x, senses_.ball.z - pass.to.z));
    if (distance < n.nearest) return false;
    if (Call<float>(s_, pes_fn_1404C8EA0, analysis_, he_.player, mate) < n.beside_squared && RunsApart(uint32_t(he_.player), mate) < n.same_way) return false;
    const float along = std::abs(senses_.ball.x - his.x), across = std::abs(senses_.ball.z - his.z);
    if (along > n.along || across + along > n.along_and_across || pass.difficulty > n.difficulty) return false;
    if (distance >= n.far || pass.openness < n.wide_open) {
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

  uint64_t Motion(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  const Vec3& Place(uint32_t player) { return At<Vec3>(Motion(player) + kMotionPosition); }
  Vec3 PlaceIn(uint32_t player, uint32_t ticks) {
    const uint64_t motion = Motion(player);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    const float t = float(ticks);
    return {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }
  uint32_t TicksIn(float seconds) const { return uint32_t(int64_t(ticks_s_ * seconds + kRound)); }
  int Others() const { return he_.side == 0; }
  int Way() const { return int(he_.forward); }
  static int Nth(uint32_t player) { return IsPlayer(player) ? int(player % kTeamSize) : 0; }
  float SquaredTo(const Vec3& a, const Vec3& b) { return Call<float>(s_, pes_fn_140A8F890, AddressOf(a), AddressOf(b)); }
  float Kmh(uint32_t player) { return Call<float>(s_, pes_fn_140477130, Motion(player)); }
  float ToTheGoal(uint32_t player) { return Call<float>(s_, pes_fn_1404C8E00, analysis_, Way(), player); }
  // Where he runs to; where he looks, when he is slower than that.
  float RunsTo(uint32_t player) {
    constexpr float kSlowest_mPerS = 2.5f / 3.6f;
    return Call<float>(s_, pes_fn_140458740, Motion(player), kSlowest_mPerS / ticks_s_);
  }
  static float Turned(float from, float to) { return std::abs(Signed(Wrapped(to) - Wrapped(from))); }
  float RunsApart(uint32_t a, uint32_t b) { return Turned(RunsTo(a), RunsTo(b)); }
  float ScoreAsReceiver(uint32_t player) const {
    constexpr uint64_t kScores = 0x898, kEach = 0x1C;
    return At<float>(view_ + kScores + kEach * uint64_t(Nth(player)));
  }
  // Nobody of the other team in the way of so long and wide a lane, so many ticks ahead.
  bool IsFree(uint32_t player, const Vec3& from, float bearing, float length, float angle, float width, uint32_t ticks) {
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    const float direction = Wrapped(bearing);
    return Call<bool>(s_, pes_fn_14063DE20, teams_, player, AddressOf(from), AddressOf(direction), length, angle, width, 0, ticks, 0, kNobodyLeftOut);
  }

  bool GoesHimself() {
    const auto& n = n_.goes_himself;
    if (!goal_.IsInRange() || !IsFree(uint32_t(he_.player), Place(uint32_t(he_.player)), attack_, n.lane, n.lane_angle, n.lane_width, 0)) return false;
    const uint32_t opponent = Call<uint32_t>(s_, pes_fn_140A4EE40, teams_, SideOf(uint32_t(he_.player)) ^ 1, AddressOf(senses_.ball), 0);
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
    return SquaredTo(passes_.into_space[mate % kTeamSize].to, goal) <= n_.close_to_goal * n_.close_to_goal || IsBehindTheDefence(mate);
  }

  bool IsWorthIt(uint32_t mate) {
    const auto& n = n_.choice;
    if (!IsWhereItHurts(mate)) return false;
    const float to_goal = ToTheGoal(mate);
    if (ToTheGoal(uint32_t(he_.player)) > to_goal && !goal_.IsInFront() && to_goal < n.at_the_goal &&
        Call<bool>(s_, pes_fn_14063E010, teams_, mate, ticks_ / n.seen_ahead_ticks))
      return true;
    return HasAWayToTheGoal(mate, to_goal);
  }

  bool HasAWayToTheGoal(uint32_t mate, float to_goal) {
    const auto& n = n_.choice;
    constexpr int kAction30 = 30, kAction37 = 37;  // INF: he starts his run
    const uint64_t motion = Motion(mate);
    const int action = At<int32_t>(motion + kMotionAction);
    if (action == kAction30 || action == kAction37) return true;
    const Vec3 &mine = Place(uint32_t(he_.player)), &his = At<Vec3>(motion + kMotionPosition), &to = passes_.into_space[mate % kTeamSize].to;
    const uint32_t ahead = ticks_ / n.ahead_ticks;
    const Vec3 then = PlaceIn(mate, ahead);
    const bool place_is_near = std::sqrt(Squared(mine.x - to.x, mine.z - to.z)) < n.near;
    if (!place_is_near && !(std::sqrt(Squared(mine.x - his.x, mine.z - his.z)) < n.near) &&
        Call<bool>(s_, pes_fn_140A4F720, teams_, AddressOf(then), SideOf(uint32_t(he_.player)) ^ 1, n.alone_within, uint8_t(ahead), 0))
      return false;
    const float kmh = Kmh(mate), turned = Turned(attack_, RunsTo(mate));
    if (turned < n.runs_at_goal && (kmh > n.runs || (place_is_near && kmh > n.runs_near))) return true;
    if (IsFree(mate, then, Call<float>(s_, pes_fn_140439F90, analysis_, Way(), mate), to_goal, n.lane_angle, n.lane_width, ahead)) return true;
    // Farther from the middle than the ball, wide of the goal area and not in the box yet.
    return !At<uint8_t>(view_ + kViewUnknown_31C0) && std::abs(senses_.ball.z) <= std::abs(to.z) && !(kmh > 0 && turned > n.runs_across) &&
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
    struct alignas(16) {
      uint8_t bytes[0x60];
    } player;
    struct alignas(16) {
      uint8_t unknown_000[0x16C];
      Goal goal;
    } seen;
    constexpr uint64_t kViewOwnGoal = 0x10C;  // INF
    Call(s_, pes_fn_14063C560, AddressOf(player), teams_, mate);
    Call(s_, pes_fn_140698CC0, AddressOf(seen));
    const Vec3 then = PlaceIn(mate, TicksIn(n.ahead_s));
    Call(s_, pes_fn_140698D10, AddressOf(seen), teams_, AddressOf(player), AddressOf(then), view_ + kViewOwnGoal, 0);
    return seen.goal.sector > goal_.sector || (seen.goal.sector == goal_.sector && seen.goal.distance - goal_.distance > 0);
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
    if (across <= mate_across + n.outside && std::abs(Signed(facing(opponent) - facing(mate))) < n.turned && RunsApart(mate, opponent) < n.runs_apart) return true;
    // His nearest man is this mate: he must not be ahead of him.
    constexpr uint64_t kDistances = 0x22E4C, kOfAMan = 200, kOfASide = 0x58;  // for every man all others, nearest first
    if (At<uint32_t>(analysis_ + kDistances + kOfAMan * opponent + kOfASide * uint64_t(he_.side)) != mate) return false;
    const uint32_t ahead = ticks_ / n.first_ahead_ticks;
    return PlaceIn(opponent, ahead).x * he_.forward > (across > mate_across ? n.outside_start : 0.0f) + PlaceIn(mate, ahead).x * he_.forward;
  }

  PesState& s_;
  const Thought& thought_;
  const Himself& he_;
  const Senses& senses_;
  const Plans& plans_;
  uint64_t teams_, view_, analysis_;
  const Passes& passes_;
  const Goal& goal_;
  float attack_;     // the direction of his team's attack
  uint32_t ticks_;   // of a second
  float ticks_s_;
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
