// The order of the sums is PES's (0x140688300, 0x1405FBE10): another one rounds differently.
#include "width.hpp"

#include <algorithm>
#include <cmath>

#include "../bands.hpp"
#include "../part_of_the_way.hpp"

namespace pes::line_width {
namespace {

constexpr float kHalf = 0.5f;

// From `half` on either side to `reach` on the ball's, by that share; the line keeps its width. PES subtracts: a width of 0 lies at minus 0.
Across MovedOver(float half, float reach, float share) {
  const float left = -half - (reach - half) * (share * 100.0f) / 100.0f;
  return {left, half + half + left};
}

Across InsideTheTouchLines(Across a, float touch_line) {
  const float most = touch_line - kInsideTouchLine_m;
  const auto inside = [most](float at) { return most < std::abs(at) ? most * (at < 0 ? -1.0f : 1.0f) : at; };
  return {inside(a.left), inside(a.right)};
}

float Wide(float ball_from_middle, const Pitch& pitch) { return Rise(ball_from_middle, {kWideFrom_m, pitch.box_side - kWideInsideBox_m}); }

class LineWithoutTheBall {
 public:
  LineWithoutTheBall(int men, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning)
      : men_(men), team_(team), now_(now), pitch_(pitch), tuning_(tuning) {}

  // `pull`: how much of the ball's distance from the middle counts, 0 to 1; `most`: how far the line may move over then.
  Across Stands(bool is_midfield, float pull, bool reaches_the_touch_line, std::span<const ByMen> most) const {
    float half = Half(is_midfield);
    float wide = Wide(now_.ball_from_middle, pitch_);
    if (ClosesUp()) {
      wide = pull * wide;
      half += (WidthLeft() * half - half) * (Closed() * (1 - wide * kClosesLessWhenWide) * 100.0f) / 100.0f;
    }
    float reach = PartOfTheWay(half, (reaches_the_touch_line ? 1 : kBallSideShare) * pitch_.touch_line, wide);
    if (std::abs(half) > reach) reach = half;
    for (const ByMen& limit : most)
      if (men_ <= limit.men) {
        wide = std::min(wide, limit.share);
        break;
      }
    return InsideTheTouchLines(MovedOver(half, reach, wide), pitch_.touch_line);
  }

 private:
  float AllBack() const { return Fall(float(team_.attack_level), {0, 2}); }

  float Half(bool is_midfield) const {
    float half = BySituation();
    if (now_.Taking(Restart::kGoalKick)) {
      half -= tuning_.narrower_at_goal_kick;
      if (is_midfield && men_ == 3) half += kThreeMidfieldersGoalKick_m;
    } else {
      half -= AllBack() * kNarrowerAllBack_m;
    }
    if (men_ == 0) return half;
    const float least = float(men_ - 1) * LeastGap() * kHalf;
    return least > half ? least : std::min(half, pitch_.touch_line * kWidestShare);
  }

  float BySituation() const {
    if (now_.is_corner) return tuning_.at_corner;
    if (now_.against_a_penalty) return pitch_.goal_area_side + kPenaltyBesideGoalArea_m;
    const float by_men = men_ >= 5 ? tuning_.of_five : men_ == 4 ? tuning_.of_four : men_ == 3 ? tuning_.of_three : kOfFewer_m;
    return by_men + WiderByCompactness(team_.compactness, tuning_);
  }

  float LeastGap() const {
    if (now_.Taking(Restart::kGoalKick) || now_.is_corner) return tuning_.least_gap_goal_kick;
    return PartOfTheWay(tuning_.least_gap, tuning_.least_gap_all_back, AllBack());
  }

  bool ClosesUp() const { return now_.in_play || now_.restart == Restart::kThrowIn || now_.restart == Restart::kFreeKick; }

  // 1 with the ball at the own box; before that by how near it is to the back line.
  float Closed() const {
    const float from_line = std::abs(team_.back_line - now_.ball_x);
    const float near = now_.just_kicked_off ? Fall(from_line, {kNearLineKickOff_m, kFarFromLineKickOff_m}) : Fall(from_line, {kNearLine_m, kFarFromLine_m});
    const float by_line = now_.ball_x < team_.back_line ? tuning_.closes_up_near_ball : near * tuning_.closes_up_near_ball;
    const float deep = Fall(now_.ball_x, {-pitch_.box, kDeepBallEnds_m});
    const float closed = by_line > deep ? by_line : deep;  // PES's maxss: a NaN ball is handed on
    return now_.restart == Restart::kFreeKick ? (kClosedAtFreeKick > closed ? kClosedAtFreeKick : closed) : closed;
  }

  float WidthLeft() const {
    float left = tuning_.width_when_closed;
    for (const auto [below, wider] : kWeakTeamsStayWide)
      if (team_.com_level < below) {
        left += wider;
        break;
      }
    return std::clamp(left, 0.0f, 1.0f);
  }

  const int men_;
  const Team& team_;
  const Moment& now_;
  const Pitch& pitch_;
  const Tuning& tuning_;
};

// The line does not move over while the ball is at the own box.
float Pull(const Moment& now, const Pitch& pitch, float later) {
  return Rise(now.ball_x, {later - (pitch.box + kPullFromBox_m), later - kPullFull_m});
}
float AtLeastAtThrowIn(float pull, const Moment& now) { return now.restart == Restart::kThrowIn ? std::clamp(pull, kPullAtThrowIn, 1.0f) : pull; }

// How far the ball has come towards the opponents' box, from a little into their half.
float BallUp(const AsDrawn& line, const Pitch& pitch) { return line.with_the_ball ? Rise(line.ball_x, {kUpFrom_m, pitch.box * kUpTo}) : 0; }

// Half the line's width at rest, and how far it reaches on both sides with the ball at the side of the pitch.
Across OverToTheBall(float half, float ball_side, float far_side, float wide) {
  return {PartOfTheWay(-half, -ball_side, wide), PartOfTheWay(half, far_side, wide)};
}

}  // namespace

float WiderByCompactness(int compactness, const Tuning& tuning) {
  const float setting = float(compactness);
  if (setting > kMiddleSetting) return -(Rise(setting, {kMiddleSetting, kTightest}) * tuning.by_compactness);
  return Fall(setting, {kLoosest, kMiddleSetting}) * tuning.by_compactness;
}

Across BackLineWithoutTheBall(int men, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning) {
  const float pull = team.defenders <= kFewDefenders ? Pull(now, pitch, kThreeDefendersLater_m) * kThreeDefendersPull : Pull(now, pitch, 0);
  return LineWithoutTheBall(men, team, now, pitch, tuning).Stands(false, AtLeastAtThrowIn(pull, now), team.swarms_the_box && men > kFewDefenders, kDefendersMoveOver);
}

Across MidfieldWithoutTheBall(int men, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning) {
  return LineWithoutTheBall(men, team, now, pitch, tuning).Stands(true, AtLeastAtThrowIn(Pull(now, pitch, 0), now), team.swarms_the_box, kMidfieldersMoveOver);
}

Across ForwardsWithoutTheBall(int men, Across drawn, const Team& team, const Moment& now, const Pitch& pitch, const Tuning& tuning) {
  const float wide = Wide(now.ball_from_middle, pitch);
  if (tuning.keeps_the_drawn_width) {
    const float width = std::abs(drawn.left - drawn.right), left = -PartOfTheWay(width, pitch.touch_line * kDrawnForwardsReach, wide);
    return InsideTheTouchLines({left, left + width}, pitch.touch_line);
  }
  const bool fluid = team.fluid_formation && tuning.follows_the_drawing && now.in_play;
  // Each pair in this order for PES's minss and maxss: a NaN drawn width gives the most, a NaN gap the drawn one.
  const float half = std::max(fluid ? std::min(kFluidForwards_m, (drawn.right - drawn.left) * kHalf) : kForwards_m, float(men - 1) * tuning.least_gap);
  return InsideTheTouchLines(MovedOver(half, pitch.touch_line * kForwardsReach, wide), pitch.touch_line);
}

Across BackLineWithTheBall(const AsDrawn& line, const Pitch& pitch) {
  const float wide = Rise(line.ball_from_middle, {kWideFrom_m, pitch.box_side + kWideOutsideBox_m});
  return OverToTheBall(line.half, PercentOfTheWay(pitch.box_side, pitch.touch_line, kDefendersPercentToTouchLine), kFarDefender_m, wide);
}

Across MidfieldAsDrawn(const AsDrawn& line, const Pitch& pitch) {
  const float wide = Rise(line.ball_from_middle, {kWideFrom_m, pitch.box_side + kWideOutsideBox_m});
  const float half = line.half + line.wider;
  const float ball_side = PartOfTheWay(half, pitch.touch_line * kReach, wide), far_side = half - (half + pitch.goal_area_side) * (wide * 100.0f) / 100.0f;
  const float up = BallUp(line, pitch);
  const float near_box = PercentOfTheWay(pitch.goal_area_side, pitch.box_side, up * kPercentToBox);
  return OverToTheBall(PartOfTheWay(half, near_box, up), PartOfTheWay(ball_side, pitch.goal_area_side, up), PartOfTheWay(far_side, near_box, up), wide);
}

Across ForwardsAsDrawn(const AsDrawn& line, const Pitch& pitch) {
  const float wide = Rise(line.ball_from_middle, {kWideFrom_m, pitch.box_side + kWideOutsideBox_m});
  const float half = line.half + line.wider, narrow = pitch.goal_area_side;
  const float ball_side = PercentOfTheWay(narrow, pitch.box_side, wide * kForwardsPercentToBox), far_side = narrow * kFarForwards;
  const float up = BallUp(line, pitch);
  return OverToTheBall(PartOfTheWay(half, narrow, up), PartOfTheWay(ball_side, narrow, up), PartOfTheWay(far_side, narrow, up), wide);
}

}  // namespace pes::line_width
