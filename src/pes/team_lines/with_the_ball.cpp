// The lines of the team with the ball. The order of the sums is PES's (0x1405FB6F0, 0x1405FB2D0): another one rounds differently.
#include <algorithm>
#include <cmath>

#include "../bands.hpp"
#include "../part_of_the_way.hpp"
#include "../pes_math.hpp"
#include "lines.hpp"

namespace pes::team_lines {
namespace {

class WithTheBall {
 public:
  WithTheBall(const Team& team, const Moment& now, const Tuning& tuning) : team_(team), pitch_(team.pitch), now_(now), tuning_(tuning) {}

  // The forwards lead, the back line follows at the block's length.
  void ForwardsAndBackLine(Lines& lines) const {
    if (now_.Taking(Restart::kKickOff)) {
      lines.defenders.rear = tuning_.kick_off_line;
      lines.forwards.front = Length() + tuning_.kick_off_line;
    } else {
      lines.forwards.front = FrontOfForwards();
      lines.defenders.rear = BackLine(lines.forwards.front);
    }
    if (now_.is_corner) lines.defenders.rear = BackLineAtCorner(lines.defenders.rear);
    lines.defenders.rear = std::max(lines.defenders.rear, -pitch_.goal_area);
  }

  // At a throw-in the forwards stay on this side of the opponents' back line. PES compares its place along the pitch with one in the team's own frame.
  float BeforeTheirBackLine(float front) const {
    const float theirs = team_.opponents_line_on_the_pitch;
    // written so that a NaN goes PES's way
    if (!now_.Taking(Restart::kThrowIn) || !(std::abs(front) > std::abs(theirs)) || (0 > theirs) != (0 > front)) return front;
    return 0 > front ? -std::abs(theirs) : std::abs(theirs);
  }

  Line Midfield(const Lines& lines) const {
    const float highest = lines.forwards.rear - tuning_.gap_midfield_to_forwards;
    const float lowest = std::max(lines.defenders.front + tuning_.gap_to_midfield, PercentOfTheWay(-pitch_.box, -pitch_.penalty_spot, kMidfieldDeepestPercent));
    const float depth = team_.drawn.midfielders.Depth();
    const float front = now_.Taking(Restart::kThrowIn)
                            ? PartOfTheWay(highest - std::max(highest - lowest - depth, 0.0f), highest, tuning_.midfield_share_throw_in)
                            : PartOfTheWay(AsDrawn(lines), highest, Rise(now_.ball.x, {-pitch_.box - kMidfieldFromBox_m, pitch_.box}));
    return {front, front - depth};
  }

 private:
  // Here and below each pair stands in this order for PES's compares, minss and maxss: which of the two a NaN leaves.
  float Length() const { return now_.goal_kick_was_last ? std::min(kGoalKickLength_m, tuning_.length) : tuning_.length; }

  float FrontOfForwards() const {
    float front = PartOfTheWay(DeepestFront(), HighestFront(), ShareOfTheWayUp());
    if (now_.Taking(Restart::kThrowIn)) front -= Fall(now_.ball.x, {kThrowInFull_m, pitch_.box - kThrowInFull_m}) * kThrowInDrops_m;
    if (now_.goal_kick_was_last) front = std::min(front, HighestAfterGoalKick());
    if (now_.restart == Restart::kGoalKick) front = std::min(kStoppedGoalKickForwards_m, front);
    return front;
  }

  float DeepestFront() const {
    float level = Rise(float(team_.coach.attack_level), {kAllBack, kAllForward});
    if (!now_.in_play && now_.restart != Restart::kThrowIn) level = std::clamp(level * kLevelStopped, kLevelStoppedLeast, kLevelStopped);
    return level * kFrontAtLevel_m + kFrontAtLowest_m;
  }

  float HighestFront() const {
    const float highest = pitch_.box + kFrontPastBox_m;
    return now_.Taking(Restart::kThrowIn) ? std::min(std::max(highest, now_.spot), pitch_.penalty_spot + kThrowInPastSpot_m) : highest;
  }

  // With the ball from the own box to the opponents' the forwards go up.
  float ShareOfTheWayUp() const {
    const float from = HeldBack() * kHoldAfterKickOff_m + (tuning_.forwards_deepest_ball - pitch_.box);
    const float share = Rise(now_.ball.x, {from, pitch_.box + tuning_.forwards_highest_ball});
    if (!now_.in_play) return Sine(share * kQuarterTurn);
    return tuning_.forwards_go_up_late ? 1 - Sine(share * kQuarterTurn + kQuarterTurn) : share;
  }

  // After a kick-off they wait for some seconds, and at every restart.
  float HeldBack() const {
    if (!now_.in_play) return 1;
    const auto frames = [&](float seconds) { return float(uint32_t(int64_t(now_.frames_per_second * seconds + 0.5f))); };
    return Fall(float(now_.since_kick_off), {frames(kHoldFull_s), frames(kHoldEnds_s)});
  }

  float HighestAfterGoalKick() const {
    const float highest = std::max(team_.opponents_offside_line, now_.ball.seen_x);
    return highest < kGoalKickCloseLine_m ? kGoalKickForwards_m : highest;
  }

  float BackLine(float front_of_forwards) const {
    const float length = Length();
    float line = front_of_forwards + PartOfTheWay(-length, -(length * 0.5f), ShareShorter());
    line = std::min(std::max(line, -pitch_.box), kBackLinePastHalfway_m);
    return now_.Taking(Restart::kThrowIn) ? std::min(line, HighestAtThrowIn()) : line;
  }

  float HighestAtThrowIn() const {
    const float behind = now_.spot - kThrowInBehind_m;
    return now_.rearmost_in_throw_in ? std::min(behind, *now_.rearmost_in_throw_in) : behind;
  }

  float ShareShorter() const {
    if (team_.line_by_hand) return *team_.line_by_hand;
    if (!now_.Taking(Restart::kGoalKick)) return tuning_.shorter_by;
    return now_.short_goal_kick ? tuning_.shorter_by_short_goal_kick : kGoalKickShare;
  }

  float BackLineAtCorner(float line) const {
    const float theirs = team_.opponents_rearmost;
    return line < theirs && std::abs(line - theirs) > kCornerBehind_m ? std::min(theirs - kCornerBehind_m, kCornerHighest_m) : line;
  }

  // Where the front of the midfield would be if the whole formation were stretched between the back line and the forwards.
  float AsDrawn(const Lines& lines) const {
    const float drawn = team_.whole_team.Depth();
    const float stretched = drawn == 0 ? 0 : (lines.forwards.front - lines.defenders.rear) / drawn;
    return lines.forwards.front - stretched * (team_.drawn.forwards.front - team_.drawn.midfielders.front);
  }

  const Team& team_;
  const Pitch& pitch_;
  const Moment& now_;
  const Tuning& tuning_;
};

}  // namespace

void StandWithTheBall(Lines& lines, DepthKept& kept, const Team& team, const Moment& now, const Tuning& tuning) {
  const WithTheBall reckoning(team, now, tuning);
  reckoning.ForwardsAndBackLine(lines);
  lines.forwards.front = reckoning.BeforeTheirBackLine(lines.forwards.front);
  kept = {.defenders = 1, .midfielders = 1, .forwards = tuning.forwards_depth};
  lines.forwards.rear = lines.forwards.front - std::max(team.drawn.forwards.Depth(), kLeastDepth_m) * kept.forwards;
  lines.defenders.front = team.drawn.defenders.Depth() * kept.defenders + lines.defenders.rear;
  lines.midfielders = reckoning.Midfield(lines);
}

}  // namespace pes::team_lines
