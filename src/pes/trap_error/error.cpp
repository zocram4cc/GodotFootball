// The order of the sums and of the dice is PES's (0x140862530, 0x1408614C0): another one rounds differently or draws other errors.
#include "error.hpp"

#include <algorithm>
#include <cmath>

#include "../pes_math.hpp"

namespace pes::trap_error {
namespace {

constexpr float kMetresPerKm = 1000, kSecondsPerHour = 3600, kSeconds = 60, kMinutes = 60;

class FirstTouch {
 public:
  FirstTouch(Leaves& ball, const Moment& moment, Dice& dice, const Numbers& n)
      : ball_(ball), m_(moment), dice_(dice), n_(n), wanted_(ball.way), in_the_air_(IsInTheAir()) {}

  void Spoil() {
    TurnAside();
    const float control = ControlUnderPressure();
    SpringOff(TooHardFor(control), OfSix());
    MissThePace(1 - control);
    KeepItsPace(control);
    if (m_.motion.lifts_the_ball && !m_.has_sombrero) FailToLift();
  }

 private:
  float PerTick(float kmh) const { return kmh * kMetresPerKm / (m_.ticks_per_second * kSecondsPerHour); }
  float Kmh(float per_tick) const { return m_.ticks_per_second * kMinutes * kSeconds / kMetresPerKm * per_tick; }
  float OfSix() { return dice_.MeanShare(6); }

  bool IsInTheAir() const {
    return m_.ball.height > n_.in_the_air.above || std::abs(m_.ball.comes.y) > PerTick(n_.in_the_air.rises_or_falls);
  }

  void TurnAside() {
    const auto& n = n_.aside;
    // PES's minss and maxss hand back their second number for a NaN, std::min and std::max their first: hence the order of the arguments, here and below.
    float most = std::min(AngleBetween(BearingOf(ball_.way), BearingOf(m_.ball.comes)), AsideAtMost());
    most = std::min(m_.motion.is_3438 ? n.at_most_with_motion_3438 : n.at_most_ever, most);
    const bool evenly = m_.motion.errs_evenly || m_.motion.lifts_the_ball;
    const float aside = (dice_.MeanShare(evenly ? 1 : 2) - 0.5f) * (most + most);
    ball_.way = Turned(ball_.way, aside);
    ball_.spin = Turned(ball_.spin, aside);
  }

  float AsideAtMost() const {
    const auto& n = n_.aside;
    const float most = in_the_air_ ? n.at_most_in_the_air : n.at_most;
    const float speed = Length(m_.ball.comes), too_fast = PerTick(m_.control * m_.control * n.too_fast_with_control + n.too_fast);
    if (!(speed > too_fast)) return most;
    return most + (in_the_air_ ? n.more_in_the_air : n.more) * std::min(1.0f, (speed - too_fast) / PerTick(n.over));
  }

  float ControlUnderPressure() const {
    const auto& n = n_.bounce;
    return m_.seconds_since_last_touch < n.pressed_s ? std::max(m_.control - n.control_when_pressed, 0.0f) : m_.control;
  }

  // How much more he had to brake the ball than he can.
  float TooHardFor(float control) const {
    const auto& n = n_.bounce;
    const float lacks = 1 - control;
    const float from_behind = (Sine(m_.ball.from_where_he_looks + 90) * 0.5f + 0.5f) * n.from_behind;
    const float harder = float(double(HisSpeed()) * n.his_speed + double(from_behind));
    const float made_good = harder * control * n.control_makes_good;
    const float can_brake = n.brakes - lacks * n.less_without_control - (harder - made_good) - lacks * made_good;
    const float too_hard = std::max(Braked() - can_brake, 0.0f);
    return too_hard * (in_the_air_ ? 1 : n.on_the_ground);
  }

  // As he, moving himself, feels it: along the way it came.
  float Braked() const {
    const Vec3 body = m_.his_steady_movement, comes = m_.ball.comes;
    const Vec3 before = {comes.x - body.x, comes.y - body.y, comes.z - body.z};
    const float change_x = ball_.way.x - body.x - before.x, change_z = ball_.way.z - body.z - before.z;
    const Vec3 came = Direction(before);
    return -Kmh(came.z * change_z + came.x * change_x);
  }
  float HisSpeed() const { return Kmh(LengthOnTheGround(m_.his_steady_movement)); }

  void SpringOff(float too_hard, float chance) {
    const auto& n = n_.bounce;
    const float for_certain = std::min(n.up_at_most, too_hard * n.up), rest = too_hard - for_certain;
    const float by_chance = LeftForChance(for_certain);
    const float up = (by_chance > rest ? rest / by_chance : 1) * chance * by_chance + for_certain;
    if (ball_.way.y > PerTick(n.played_down)) Rise(PerTick(up));
    else PlayDown(PerTick(up));
  }
  float LeftForChance(float for_certain) const {
    const float left = n_.bounce.up_at_most - for_certain, rises = Kmh(ball_.way.y);
    return left + rises > left ? left - rises * n_.bounce.rising_counts : left;
  }

  void Rise(float more) {
    const auto& n = n_.bounce;
    Vec3& way = ball_.way;
    const float rises = way.y + std::max(more, 0.0f);
    const float left_for_pace = way.y * way.y + way.x * way.x + way.z * way.z - rises * rises;
    if (left_for_pace < 0 || m_.ball.height > n.low_ball) {
      way.y = rises;
      return;
    }
    const float pace = std::max(LengthOnTheGround(wanted_) * n.keeps_of_its_pace, std::sqrt(left_for_pace));
    const Vec3 on_the_ground = Direction({way.x, 0, way.z});
    way = {pace * on_the_ground.x, rises, pace * on_the_ground.z};
  }

  void PlayDown(float more) {
    ball_.way.y -= more;
    const float came = m_.ball.comes.y;
    if (wanted_.y > came) ball_.way.y = std::max(came, ball_.way.y);
  }

  void MissThePace(float lacks) {
    const auto& n = n_.pace;
    const float most = HisSpeed() / n.his_speed_over + n.always;
    if (!m_.motion.lifts_the_ball) {
      const Vec3 farther = Along(m_.plays_it_to, PerTick(OfSix() * lacks * most));
      ball_.way.x += farther.x, ball_.way.z += farther.z;
      return;
    }
    if (!m_.has_sombrero) lacks = lacks * n.without_sombrero + n.without_sombrero;
    const float farther = PerTick(most * n.lifted * lacks);
    const Vec3 way = ball_.way, comes = m_.ball.comes, his = m_.his_movement;
    const Vec3 goes = Direction({way.x - comes.x + his.x, way.y - comes.y + his.y, way.z - comes.z + his.z});
    ball_.way.x += goes.x * (OfSix() * farther);
    ball_.way.y += goes.y * (OfSix() * farther);
    ball_.way.z += goes.z * (OfSix() * farther);
  }

  void KeepItsPace(float control) {
    const auto& n = n_.keeps_its_pace;
    const Vec3 way = ball_.way, comes = m_.ball.comes;
    const bool is_slower = way.z * way.z + way.x * way.x < comes.z * comes.z + comes.x * comes.x;
    if (!is_slower || !(m_.ball.from_where_he_looks < n.comes_within)) return;
    const float leaves_to = BearingOf(way), came_to = BearingOf(comes);
    if (!(AngleBetween(came_to, leaves_to) < n.leaves_within) || !(m_.motion.turns < n.motion_turns_less_than)) return;

    const Vec3 to = Direction(way);
    const float lost = to.z * comes.z + to.x * comes.x - LengthOnTheGround(way);
    const float kept = lost < 0 ? 0 : lost * ShareKept(control);
    const Vec3 more = Along(leaves_to, kept);
    const float of_it = AngleBetween(Wrapped(m_.facing_at_start), came_to) > n.turned_from ? n.when_turned : 1;
    ball_.way.x += of_it * more.x, ball_.way.z += of_it * more.z;
  }
  float ShareKept(float control) {
    const auto& n = n_.keeps_its_pace;
    const float most = n.most - dice_.MeanShare(2) * n.most_varies;
    return (most - control) * (most - n.least) + n.least;
  }

  void FailToLift() {
    const auto& n = n_.failed_lift;
    if (LiftFails()) ball_.way.y *= AtLeastHalf() * n.height_more + n.height_from;
    if (!LiftFails()) return;
    ball_.way.x *= AtLeastHalf() * n.length_more + n.length_from;
    ball_.way.z *= AtLeastHalf() * n.length_more + n.length_from;
  }
  bool LiftFails() {
    constexpr int kSides = 1024;
    return float(dice_.Roll(kSides)) / float(kSides) < (1 - m_.control * m_.control) * n_.failed_lift.chance;
  }
  // 0 to 1, near 0 most of the time.
  float AtLeastHalf() {
    const float share = OfSix(), upper = share < 0.5f ? 1 - share : share;
    return (upper - 0.5f) + (upper - 0.5f);
  }

  Leaves& ball_;
  const Moment& m_;
  Dice& dice_;
  const Numbers& n_;
  const Vec3 wanted_;
  const bool in_the_air_;
};

}  // namespace

float ControlOf(const Skill& skill, const Tuning& tuning, const Numbers& numbers) {
  const auto& n = numbers.control;
  const int ball_control = (skill.ball_control_now + skill.ball_control_by_data) / 2;
  const int lost = skill.with_weak_foot ? int((1 - Rise(float(skill.weak_foot_accuracy), n.weak_foot_accuracy)) * tuning.weak_foot_costs) : 0;
  return Rise(float(ball_control - std::min(lost, ball_control)), n.ball_control) * tuning.rate;
}

void Spoil(Leaves& ball, const Moment& moment, Dice& dice, const Numbers& n) { FirstTouch(ball, moment, dice, n).Spoil(); }

}  // namespace pes::trap_error
