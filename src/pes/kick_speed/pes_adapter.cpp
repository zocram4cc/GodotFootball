// Where PES asks how softly and how hard the kicker can hit the ball: reads what speed.hpp asks for out of PES's match. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "speed.hpp"

void pes_fn_140723DE0(PesState& s);  // (degrees, kind, degrees the ball comes from) -> Direction
void pes_fn_1406EA340(PesState& s);  // (kicker, the fallen too, from metres, from degrees, to degrees) -> his nearest opponent
void pes_fn_1407246E0(PesState& s);  // (kicker) -> he plays a header
void pes_fn_140A48A10(PesState& s);  // (match, player) -> his running
void pes_fn_141EB50B0(PesState& s);  // (kicker, answer, 1): how he moves, metres a step

namespace {

using namespace pes::kick;
using namespace pes::kick_speed;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Signed;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kSpeedTable = 0x14344EDA0;  // 16 rows of a Range without momentum and one with it
constexpr uint32_t kLeansOnOpponent = 3u << 27;                         // INF
constexpr uint64_t kMotionBumpedInto = 0x610, kMotionIsBumped = 0x661;  // INF: the man he last ran into, and that it still counts

// Pure readers for the core's Kick.
class Reading {
 public:
  Reading(PesState& s, uint64_t at) : s_(s), view_(s, at), he_(view_.Memory()), chosen_(view_.Chosen()) {}

  Kick Read() const {
    const int kind = chosen_.kind;
    const Part part = TechniqueOf(kind).part;
    const Vec3 ball = MovementOf(TheBall(), 0);
    const Vec3 against_him = {ball.x - he_.velocity_at_clip.x, ball.y - he_.velocity_at_clip.y, ball.z - he_.velocity_at_clip.z};
    const bool has_momentum = HasMomentum(chosen_.on_the_run, he_.swinging_s);
    const float to_target = pes::Bearing(he_.position, he_.target);
    return {
        .kind = kind,
        .height_band = chosen_.height_band,
        .part = part,
        .is_open_play = IsOpenPlayKick(he_.action),
        .is_shot = he_.action == Action::kShot,
        .is_header = PlaysHeader(),
        .row = SpeedRow(kind, Touch()),
        .has_momentum = has_momentum,
        .is_at_full_stretch = IsStretchedKind(kind) || he_.clip == kStretchedDrive,
        .direction = chosen_.direction,
        .direction_now = DirectionNow(to_target),
        .turned_from_target = AngleBetween(Wrapped(he_.facing_at_clip), to_target),
        .kicking_power = float(view_.Points(Ability::kKickingPower)),
        .swinging_s = he_.swinging_s,
        .gauge = he_.gauge,
        .with_weak_foot = view_.IsWithWeakFoot(),
        .weak_foot_usage = view_.Points(Ability::kWeakFootUse),
        .heading = view_.Points(Ability::kHeading),
        .meeting_speed = KmhOf(pes::Length(against_him)),
        .ball_speed = KmhOf(pes::Length(ball)),
        .ball_course_from_wanted = AngleBetween(pes::BearingOf(ball), he_.wanted_bearing),
        .facing_from_wanted = AngleBetween(Wrapped(he_.facing_at_clip), he_.wanted_bearing),
        .unknown_2924 = TheBall().unknown_2924,
        .run_towards_target = RunTowards(has_momentum ? he_.wanted_bearing : Wrapped(he_.facing_at_clip)),
        .stronger_by = StrongerBy(),
    };
  }

 private:
  static constexpr uint16_t kStretchedDrive = 2428;  // clip kick_long_3_0_instep_y2_135_far

  bool PlaysHeader() const { return Call<bool>(s_, pes_fn_1407246E0, view_.Address()); }
  Contact Touch() const {
    return {.height_band = chosen_.height_band, .direction = chosen_.direction, .style = he_.style, .clip = he_.clip, .ball_comes_fast = BallComesFast()};
  }

  bool BallComesFast() const {
    Vec3 his;
    Call(s_, pes_fn_141EB50B0, view_.Address(), AddressOf(his), 1);
    const Vec3 ball = MovementOf(TheBall(), 0);
    const float x = ball.x - his.x, z = ball.z - his.z, fast = StepOf(kPes.comes_fast);
    return fast * fast <= z * z + x * x;
  }

  // A clip that turns him on the ball leads from one direction into another.
  Direction DirectionNow(float to_target) const {
    constexpr float kHardlyTurned = 0.01f;  // of the turn
    if (!IsOpenPlayKick(he_.action) || !(he_.turned_share > kHardlyTurned)) return chosen_.direction;
    const float now = Signed(to_target - Wrapped(he_.facing_at_clip));
    float before = Signed(to_target - Wrapped(he_.facing_before_turn));
    if (!(std::abs(now) < std::abs(before))) return chosen_.direction;
    if ((now < 0) != (before < 0)) before = -before;
    float turned = Signed(Wrapped(before) - Wrapped(now)) * he_.turned_share + now;
    if (he_.with_left) turned = -turned;
    const float ball_course = Signed(pes::BearingOf(MovementOf(TheBall(), 1)) - he_.facing);
    return Call<Direction>(s_, pes_fn_140723DE0, turned, chosen_.kind, ball_course);
  }

  float RunTowards(float bearing) const {
    const Vec3 way = {pes::Sine(bearing), 0, pes::Cosine(bearing)};
    const Vec3& his = he_.velocity_at_clip;
    return KmhOf(way.y * his.y + way.x * his.x + way.z * his.z);
  }

  // The opponent who hinders him: the nearest one within a second of a jostle, else the one he has run into and leans on.
  std::optional<uint32_t> Opponent() const {
    if (int(StepsPerSecondWhole()) > int(he_.frames_since_jostle)) {
      const uint32_t nearest = Call<uint32_t>(s_, pes_fn_1406EA340, view_.Address(), 1, 0.0f, 0.0f, pes::kFullTurn);
      if (IsPlayer(nearest)) return nearest;
    }
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), int(he_.number));
    const uint32_t other = At<uint32_t>(motion + kMotionBumpedInto);
    if (!At<bool>(motion + kMotionIsBumped) || !IsPlayer(other) || SideOf(he_.number) == SideOf(int(other))) return std::nullopt;
    if (!(InfoOf(s_, other).flags & kLeansOnOpponent)) return std::nullopt;
    return other;
  }
  std::optional<int> StrongerBy() const {
    if (!IsOpenPlayKick(he_.action) || PlaysHeader()) return std::nullopt;
    const auto opponent = Opponent();
    if (!opponent) return std::nullopt;
    return view_.Points(Ability::kPhysicalContact) - PointsOf(s_, *opponent, Ability::kPhysicalContact);
  }

  static uint32_t StepsPerSecondWhole() { return At<uint32_t>(0x14351AE50); }

  PesState& s_;
  KickerView view_;
  const Kicker& he_;
  const Choice chosen_;
};

// (kicker, least, most): km/h
void AnswerSpeeds(PesState& s) {
  const KickerView view(s, s.gpr[RCX]);
  Kicker& kicker = At<Kicker>(s.gpr[RCX]);
  float &least = At<float>(s.gpr[RDX]), &most = At<float>(s.gpr[R8]);
  if (kicker.kind != kNoKind && uint16_t(kicker.kind) > kKinds) return;
  if (kicker.action == Action::kPuntKick) {
    least = kPes.punt_least, most = kPes.punt_most;
    return;
  }

  const Kick kick = Reading(s, view.Address()).Read();
  const bool counts_momentum = kick.has_momentum && kick.part != Part::kHeel;
  const Range allowed = At<const Range[2]>(kSpeedTable + RowInTable(kick) * sizeof(Range[2]))[counts_momentum];
  const Answer answer = SpeedsOf(kick, allowed, kicker.dice);
  least = answer.range.least, most = answer.range.most;
  if (answer.hammered) kicker.flags |= kHammered;
}

}  // namespace

PES_REPLACE(14071ECF0, AnswerSpeeds, {s.gpr[RDX], sizeof(float)}, {s.gpr[R8], sizeof(float)}, {s.gpr[RCX] + offsetof(Kicker, flags), sizeof(uint32_t)},
            {s.gpr[RCX] + offsetof(Kicker, dice), sizeof(pes::Dice)})
