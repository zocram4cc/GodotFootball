// The lines of the team that has not the ball. The order of the sums is PES's (0x1405F9EB0, 0x1405FA990): another one rounds differently.
#include <algorithm>
#include <cmath>

#include "../bands.hpp"
#include "../part_of_the_way.hpp"
#include "../pes_math.hpp"
#include "lines.hpp"

namespace pes::team_lines {
namespace {

class WithoutTheBall {
 public:
  WithoutTheBall(const Team& team, const Moment& now, const Tuning& tuning) : team_(team), coach_(team.coach), pitch_(team.pitch), now_(now), tuning_(tuning) {}

  // It follows the ball from its deepest to its highest place; both ends of the ball's way there move with the coach's settings.
  float WantedBackLine() const {
    const float shift = ShiftByStyle();
    float highest_at = pitch_.goal_line * kHighestLineBall + tuning_.highest_line_ball_shift + shift;
    float deepest_at = pitch_.goal_line * kDeepestLineBall + tuning_.deepest_line_ball_shift + shift;
    if (now_.in_play) {
      const float attacking = Rise(Level(), {kNormalLevel, kAttackingLevel}) * tuning_.attacking_level_shift;
      highest_at -= attacking, deepest_at -= attacking;
    }
    if (team_.raises_its_line) highest_at += tuning_.raised_line_shift, deepest_at += tuning_.raised_line_shift;
    float deepest = kInsideTheBox_m - pitch_.box;
    if (coach_.gegenpress) deepest += kGegenpressLine_m;
    return PartOfTheWay(deepest, kHighestLine_m, Rise(now_.ball.x, {deepest_at, highest_at}));
  }

  float BackLine(float wanted) const {
    const float line = PushedUp(wanted).value_or(Lowered(wanted));
    return std::max(AtTheRestart(std::min(line, 0.0f)), -pitch_.goal_area);
  }

  float FrontOfForwards(float back_line) const {
    float front = now_.is_corner ? kForwardsAtCorner_m : FrontByLength(back_line);
    front = std::min(front, pitch_.penalty_spot);
    return std::max(front, kForwardsOutOfCircle_m - pitch_.circle_radius);
  }

  float ShareOfDrawnForwards() const { return now_.is_corner ? kCornerDepth_m / DrawnForwards() : 1; }

  float RearOfForwards(float front) const {
    const float deeper = PartOfTheWay(kDeeperWithDeepBall_m, kDeeperCautious_m, Caution());
    const float deep_ball = Fall(now_.ball.x, {-pitch_.box - kDeepBallBehindBox_m, kDeepBallEnds_m});
    // Here and below each pair stands in this order for PES's minss and maxss: which of the two a NaN leaves.
    const float depth = std::max(deep_ball * deeper + kForwardsDepth_m, DrawnForwards() * ShareOfDrawnForwards());
    return std::max(front - depth, -pitch_.circle_radius - kForwardsBehindCircle_m);
  }

  // The midfield, and the front of the back line with it.
  void Midfield(Lines& lines) const {
    const float back_line = lines.defenders.rear;
    float front = PercentOfTheWay(back_line, lines.forwards.front, MidfieldPercent());
    float rear = front - tuning_.midfield_depth;
    lines.defenders.front = std::min(back_line + kBackLineDepth_m, PercentOfTheWay(back_line, rear, kBackLineReachPercent));
    rear -= RearDrops() * std::abs(lines.defenders.front - rear);
    if (const float nearest = GapToMidfield() + back_line; rear < nearest) {
      front += std::abs(rear - nearest);
      rear = nearest;
    }
    // PES turns the place by the team's direction once more, which moves it to the other half for the team that attacks towards minus.
    if (team_.springs_the_trap && now_.ball.x + kTrapGap_m < team_.direction * rear) rear = team_.direction * kTrapGap_m + now_.ball.x;
    lines.midfielders = {front, rear};
  }

 private:
  float Level() const { return float(coach_.attack_level); }
  // 1 at the normal attack level and below, 0 with all men forward.
  float Caution() const { return Fall(Level(), {kNormalLevel, kAllForward}); }
  float DrawnForwards() const { return std::max(team_.drawn.forwards.Depth(), kLeastDepth_m); }

  // --- Back line

  // The higher the setting Defensive Line, the earlier the line comes up behind the ball.
  float ShiftByStyle() const {
    const float setting = float(coach_.defensive_line);
    if (coach_.defensive_style == DefensiveStyle::kFrontlinePressure)
      return Rise(setting, {kLowestSetting, kHighestSetting}) * kSettingRaisesPressing_m + tuning_.frontline_pressure_shift;
    return Sine(Fall(setting, {kLowestSetting, kHighestSetting}) * kQuarterTurn) * kSettingLowersRetreat_m + tuning_.all_out_defence_shift;
  }

  // INF: the player himself pushes the line up; then it heeds neither the ball nor the attack level.
  std::optional<float> PushedUp(float line) const {
    if (!team_.line_by_hand) return {};
    if (team_.springs_the_trap) return team_.trap_line + kOffsideTrapUp_m;
    if (*team_.line_by_hand < kHandSetMiddle) return {};
    return line + Rise(*team_.line_by_hand, {kHandSetMiddle, 1}) * kHandSetUp_m;
  }

  float Lowered(float line) const {
    line = team_.line_by_hand ? line - Fall(*team_.line_by_hand, {0, kHandSetMiddle}) * kHandSetDown_m : LoweredByLevel(line);
    line = std::min(line, BehindTheBall(line));
    return team_.everybody_back ? line : UpWhenDeep(line);
  }

  float LoweredByLevel(float line) const {
    if (now_.restart == Restart::kGoalKick) return line - Fall(Level(), {kAllBack, kNormalLevel}) * kGoalKickDrops_m;
    const float deepest = -pitch_.box;
    if (!(deepest < line)) return line;
    const float normal = Level() == kNormalLevel ? kNormalLevelDrops_m : 0;
    constexpr float kLevelBelowNormal = 1;
    return std::max(line + (normal - Fall(Level(), {kLevelBelowNormal, kNormalLevel}) * kDefensiveLevelDrops_m), deepest);
  }

  float BehindTheBall(float line) const {
    const float distance = tuning_.distance_to_ball_varies > 0 ? tuning_.distance_to_ball * ShareOfDistanceKept(line) : tuning_.distance_to_ball;
    return now_.Taking(Restart::kFreeKick) ? now_.spot + distance : distance + now_.ball.x;
  }

  // The line keeps away from the ball while somebody can play it behind the line: less, the more the man on it turns away from our goal.
  float ShareOfDistanceKept(float line) const {
    const Ball& ball = now_.ball;
    constexpr float kMetres = 1000, kSecondsAnHour = 3600;
    const bool played_away = ball.turned_from_our_goal > kPlayedAwayTurn && line + kBallGone_m < ball.x &&
                             ball.speed_mPerS > kPlayedAwaySpeed_kmh * kMetres / (now_.frames_per_second * kSecondsAnHour);
    if (!ball.owner && played_away) return 0;
    const std::optional<Man>& man = ball.owner ? ball.owner : ball.next_man ? ball.next_man : ball.chaser;
    if (!man || man->ours) return 0;
    if (team_.back_line_now < line) return played_away ? kPlayedAwayShare : 1;
    return Fall(man->turned_from_our_goal, {kFacesUs, kFacesAway});
  }

  // A line at its own box comes up behind a ball that is played or carried away from the goal.
  float UpWhenDeep(float line) const {
    const Ball& ball = now_.ball;
    const float behind_ball = ball.x - kBallGone_m;
    if (line >= kInsideTheBox_m - pitch_.box || behind_ball <= line) return line;
    if (!ball.owner && ball.turned_from_our_goal > kDeepPlayedAwayTurn && ball.speed_mPerS > kDeepPlayedAwaySpeed_mPerS) return behind_ball;
    const std::optional<Man>& man = ball.owner ? ball.owner : ball.next_man;
    return man ? PartOfTheWay(line, behind_ball, Rise(man->turned_from_our_goal, {kDeepFacesUs, kDeepFacesAway})) : line;
  }

  float AtTheRestart(float line) const {
    if (now_.Taking(Restart::kThrowIn) && now_.rearmost_outfielder)
      return std::min(line, std::max(*now_.rearmost_outfielder + kThrowInAhead_m, now_.spot - kThrowInBehindSpot_m));
    if (now_.Taking(Restart::kFreeKick)) return AtTheFreeKick(line, now_.free_kick);
    return line;
  }

  // On the edge of the box, ten metres from the ball; when the kick comes the men fall back to the goal area.
  float AtTheFreeKick(float line, const FreeKick& kick) const {
    line = std::min(std::max(line, -pitch_.box - (team_.line_by_hand ? kHandSetFreeKick_m : 0)), kick.ten_metres_on);
    return kick.line_falls_to_goal ? std::min(line, -pitch_.goal_area) : line;
  }

  // --- Forwards

  float FrontByLength(float back_line) const {
    const float length = coach_.defensive_style == DefensiveStyle::kFrontlinePressure ? tuning_.length_frontline_pressure : tuning_.length_all_out_defence;
    const float by_level = PartOfTheWay(length, tuning_.length_all_back, Fall(Level(), {kAllBack, kNormalLevel})) + LongerWhenWeak();
    float front = -((float(coach_.compactness) - kLowestSetting) * tuning_.shorter_per_compactness) + (by_level + back_line);
    if (team_.chases_the_game || now_.restart == Restart::kThrowIn || team_.has_a_presser) front = std::max(front, now_.ball.x);
    if (now_.Taking(Restart::kGoalKick) || now_.Taking(Restart::kFreeKick)) front = std::min(front, -team_.opponents_back_line);
    return front;
  }

  float LongerWhenWeak() const {
    for (const auto [below, longer_m] : kWeakTeamsAreLonger)
      if (team_.com_level < below) return longer_m;
    return 0;
  }

  // --- Midfield

  // How far the ball is ahead of the line the opponents are offside behind.
  float BallFarAhead() const { return Rise(now_.ball.seen_x, {team_.offside_line + kNearOffsideLine_m, team_.offside_line + kFarFromOffsideLine_m}); }
  float BallNear(float far_m) const { return Fall(now_.ball.seen_x, {team_.offside_line + kNearOffsideLine_m, team_.offside_line + far_m}); }

  // Teams with fluid formations: by the depth the coach drew within the midfield.
  float FluidShare() const {
    return coach_.fluid_formation && tuning_.follows_the_drawing ? Rise(team_.drawn.midfielders.Depth(), {kFluidDepthNone_m, kFluidDepthFull_m}) : 0;
  }

  // While pressing the ball back the normal levels are no more cautious than the attacking ones.
  float CautionInMidfield() const { return coach_.gegenpress ? 0 : Caution(); }

  // Where between the back line and the forwards its front stands.
  float MidfieldPercent() const {
    float percent = PercentByStyle();
    if (now_.in_play) {
      percent = PartOfTheWay(percent, kHalfwayPercent, BallFarAhead() * Rise(Level(), {kNormalLevel, kAttackingLevel}));
      percent = PartOfTheWay(percent, kBlockPercent, Caution());
    }
    const float free_kick = LongFreeKick();
    const float ball_behind = Fall(now_.ball.x, {kBallInBox_m - pitch_.box, kBallInHalf_m});
    percent = percent + free_kick * kFreeKickPercent - (1 - free_kick) * ball_behind * tuning_.midfield_drops_behind_ball;
    constexpr float kAll = 100;
    if (!coach_.swarms_the_box) percent = percent > kAll ? kAll : std::max(percent, tuning_.midfield_percent - tuning_.midfield_drops_behind_ball);
    if (AgainstLongGoalKick()) percent = std::min(percent, kGoalKickPercent);
    const float ball_in_box = Fall(now_.ball.x, {kCautiousDropFull_m - pitch_.box, kCautiousDropNone_m - pitch_.box});
    percent = percent + CautionInMidfield() * tuning_.midfield_percent_cautious - ball_in_box * tuning_.midfield_drops_cautious * CautionInMidfield();
    return percent + FluidShare() * kFluidPercent;
  }

  float PercentByStyle() const {
    if (coach_.defensive_style == DefensiveStyle::kAllOutDefence || coach_.swarms_the_box) return kBlockPercent;
    return PartOfTheWay(tuning_.midfield_percent, tuning_.midfield_percent_deep, BallNear(kFarFromOffsideLine_m));
  }

  float LongFreeKick() const {
    if (now_.restart != Restart::kFreeKick || now_.restart_step_two || now_.short_free_kick) return 0;
    return Fall(now_.spot, {kFreeKickFull_m, kFreeKickNone_m});
  }
  bool AgainstLongGoalKick() const { return now_.restart == Restart::kGoalKick && now_.long_goal_kick; }

  float RearDrops() const {
    const float wide = Rise(now_.ball.from_middle, {kWideNone_m, kWideFull_m}) * kWideRearDrops;
    return std::max(FluidShare() * kFluidRearDrops + BallNear(kRearDropsFar_m) * tuning_.midfield_rear_drops, wide);
  }

  float GapToMidfield() const {
    if (coach_.swarms_the_box) return kGapWhenSwarming_m;
    if (AgainstLongGoalKick()) return kGapGoalKick_m;
    return PartOfTheWay(tuning_.gap_to_midfield, tuning_.gap_to_midfield_cautious, CautionInMidfield());
  }

  const Team& team_;
  const Coach& coach_;
  const Pitch& pitch_;
  const Moment& now_;
  const Tuning& tuning_;
};

}  // namespace

float StandWithoutTheBall(Lines& lines, DepthKept& kept, const Team& team, const Moment& now, const Tuning& tuning) {
  const WithoutTheBall reckoning(team, now, tuning);
  const float wanted = reckoning.WantedBackLine();
  lines.defenders.rear = reckoning.BackLine(wanted);
  lines.forwards.front = reckoning.FrontOfForwards(lines.defenders.rear);
  lines.forwards.rear = reckoning.RearOfForwards(lines.forwards.front);
  kept.forwards = reckoning.ShareOfDrawnForwards();
  kept.defenders = tuning.defenders_depth;
  if (now.restart == Restart::kCorner) {  // the last front of the back line stays as it is
    lines.midfielders = {-team.pitch.penalty_spot, -team.pitch.penalty_spot};
    return wanted;
  }
  kept.midfielders = tuning.midfielders_depth;
  reckoning.Midfield(lines);
  return wanted;
}

}  // namespace pes::team_lines
