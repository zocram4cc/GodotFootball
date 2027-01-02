// Whether the man at the carrier gets cover at all, whose line's place it takes, and whether he stands where cover can wait for the pass
// (0x140632210 with 0x14062ACF0 and 0x14062ADE0, 0x14062D350, 0x140630150).
#include <cmath>

#include "cover.hpp"

namespace pes::defender_cover {

using namespace pes::defence;

namespace {

constexpr uint64_t kAnalysisForwardList = 0x229B4, kAnalysisBackwardList = 0x22B9C;  // both teams' men along the pitch, for each way of attack (INF)
constexpr uint64_t kMainScene = 0x400;
constexpr int kDefensiveStyle = 4, kDefensiveLineSlider = 2, kSliderOfTheTeam = 3;

// What 0x140697560 fills: the point to head for, and more that only its other callers read.
struct LeadingPoint {
  Vec3 at, other;
  int32_t when;
  uint8_t flags[4];
};
static_assert(sizeof(LeadingPoint) == 0x20);

}  // namespace

float Covering::SliderLine() {
  const When& n = kPes.when;
  const int slider = pes::Call<uint8_t>(s_, pes_fn_1408C52E0, team_ + kTeamSheet, kDefensiveLineSlider, kSliderOfTheTeam);
  float up = 0;
  if (0.0f < float(slider)) up = float(slider) < n.slider_steps ? float(slider) / n.slider_steps : 1.0f;
  const float half_length = Field(kFieldHalfLength);
  const bool presses = Tactic(kDefensiveStyle) == 0;
  const float low = presses ? n.frontline_low : n.all_out_low, high = presses ? half_length : n.all_out_high;
  constexpr float kPercent = 100;
  return (high - low) * (up * kPercent) / kPercent + low;
}

float Covering::LineOfCover() {
  const When& n = kPes.when;
  float line = Field(kFieldHalfLength);
  if (!At<uint8_t>(team_ + kTeamChasesTheGame) && pes::Call<uint32_t>(s_, pes_fn_140A74EC0, Events(), match_) >= uint32_t(Fps() * n.settled_seconds))
    line = SliderLine();
  switch (At<uint8_t>(team_ + kTeamAttackLevel)) {  // -1, all behind, is 255 here and gets nothing
    case 0: return line + n.level0;
    case 1: return line + n.level1;
    case 3: return line + n.level3;
    case 4: return line + n.level4;
    default: return line;
  }
}

bool Covering::IsOn(const Cover& cover, bool was) {
  const float line = LineOfCover();
  const float margin = was ? kPes.when.line_hysteresis : 0.0f;
  const float ball = forward_ * BallToMeet().x;
  if (ball > 0.0f && ball > line - margin) return false;
  return DistanceToBall(Player(cover.covered)) <= kPes.when.carrier_near_the_covered;
}

int Covering::LineToCover(const Cover& cover, int line_before) {
  const pes::defender_cover::Line& n = kPes.line;
  int line = LineOf(cover.covered);
  // Only with more men in the field than the lines behind them hold is anybody spare to cover another line.
  if (pes::Call<bool>(s_, pes_fn_141F9C3B0, At<uint64_t>(Main() + kMainScene))) {  // INF: a switch of the whole match
    int outfield = 0;
    for (int k = 0; k < kTeamSize; ++k)
      if (IsOnThePitch(Player(k)) && RoleOf(k) != 0) ++outfield;
    const int back = pes::Call<uint8_t>(s_, pes_fn_14063FA70, side_, match_, team_ + kTeamShape, kBackLine);
    if (outfield <= back) return line;
    const int middle = pes::Call<uint8_t>(s_, pes_fn_14063FA70, side_, match_, team_ + kTeamShape, kMidfield);
    if (outfield <= middle + back) return line;
  }

  const float ball = forward_ * BallToMeet().x;
  // The back line's cover comes from the midfield while the ball has not passed it.
  if (line == kBackLine && (ball >= forward_ * ShapeFront() || ball >= forward_ * ShapeMiddle())) line = kMidfield;

  if (line == kMidfield) {
    // The midfielder farthest along the list: with him upfield of the ball the back line has to do it.
    const uint64_t list = analysis_ + (At<int8_t>(team_ + kTeamForward) > 0 ? kAnalysisForwardList : kAnalysisBackwardList);
    const auto midfielder = [&](uint32_t but) -> uint32_t {
      for (int k = 0; k < kTeamSize; ++k) {
        const uint32_t player = At<Nearest>(list + sizeof(Nearest) * Player(k)).player;
        if (IsPlayer(player) && IsOnThePitch(player) && player != but && LineOf(int(player % kTeamSize)) == kMidfield) return player;
      }
      return kNoMan;
    };
    const uint32_t first = midfielder(kNoMan);
    if (first != kNoMan) {
      if (At<Vec3>(Body(first) + kMotionPosition).x * forward_ > ball) line = kBackLine;
      if (first == Player(cover.covered)) {
        const uint32_t second = midfielder(first);
        if (second != kNoMan) {
          const float his = At<Vec3>(Body(second) + kMotionPosition).x * forward_;
          if (his > ball && std::abs(his - ball) > n.midfielder_upfield) line = kBackLine;
        }
      }
    }
  }

  const float margin = (line_before != 0 ? 0.0f : n.first_time_adds) + n.ball_near_the_back;
  if (!Deeper(ShapeBack(), BallToMeet().x, forward_, margin)) return kBackLine;
  if (line == kForwardLine && n.forward_line_needs_seed > forward_ * cover.seed.x) return kMidfield;
  return line;
}

bool Covering::IsWellPlaced(uint32_t player, bool was) {
  const Placed& n = kPes.placed;
  if (MotionOf(player).motion == n.motion_overtaken) return false;
  const Vec3& ball = BallToMeet();
  const float back = ShapeBack();
  float narrower = 1;
  if (Deeper(back, ball.x, forward_)) narrower = Fall(std::abs(back - ball.x), n.ball_upfield_of_the_back);
  narrower *= Set().correct_adjust_angle;
  const float width0 = Set().correct_angle_width0 - narrower, reach0 = Set().correct_dist0;
  const float home = OwnGoalwards(team_);
  const Vec3 goal{-(forward_ * Field(kFieldHalfLength)), 0, 0};
  const float to_goal = Bearing(ball, goal);
  const float wide = Rise(std::abs(pes::Signed(pes::Wrapped(to_goal) - home)), n.ball_to_the_side);
  const float flank = ball.z > 0.0f ? n.to_the_flank_left : n.to_the_flank_right;
  const float to_flank = Turned(to_goal, flank, std::abs(pes::TurnFromTo(to_goal, flank)) * wide);

  // Where he will be: with nobody on the ball, on his way to where the receiver gets it.
  const uint64_t body = Body(player);
  Vec3 point = At<Vec3>(body + kMotionPosition);
  if (!IsPlayer(LastTouch())) {
    uint32_t receiver = At<uint32_t>(analysis_ + kAnalysisNextMan);
    if (!IsPlayer(receiver)) receiver = At<uint32_t>(TeamOf(Opposite(side_)) + kTeamGoesForTheBall);
    if (IsPlayer(receiver)) {
      const Distances& arrivals = At<Distances>(analysis_ + kAnalysisBallTimes);
      float frames = arrivals.Squared(receiver);  // here the number beside a man is the frame he can be at the ball
      if (was) frames += float(uint32_t(int64_t(FpsAsFloat() * n.run_seconds_after_a_change + 0.5f)));
      LeadingPoint lead;
      const Vec3 aim =
          At<Vec3>(pes::Call<uint64_t>(s_, pes_fn_140697560, AddressOf(lead), teams_, player, receiver, At<int32_t>(team_ + kTeamBlockWay), n.aim_ahead));
      const Vec3& his = At<Vec3>(body + kMotionPosition);
      const float reach = 100.0f / (FpsAsFloat() * n.seconds_per_100_m) * frames;
      const float dx = his.x - aim.x, dz = his.z - aim.z;
      float distance = std::sqrt(dz * dz + dx * dx);
      if (!(distance < reach)) distance = reach;
      float heading = pes::Wrapped(RawBearing(his.x, his.z, aim.x, aim.z));
      pes::Call(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(heading), distance);
    }
  }

  // Within either of two sectors, straight back or turned toward the flank.
  const auto in_the_way = [&](float heading, float width, float reach) {
    return pes::Call<bool>(s_, pes_fn_140A53DF0, teams_, AddressOf(point), AddressOf(ball), heading, width, reach, 0.0f);
  };
  const float farther = wide * Set().adjust_correct_dist;
  if (in_the_way(home, width0, reach0) || in_the_way(to_flank, width0, reach0 + farther)) return true;
  const float width1 = Set().correct_angle_width1 - narrower, reach1 = Set().correct_dist1;
  return in_the_way(home, width1, reach1) || in_the_way(to_flank, width1, reach1 + farther);
}

}  // namespace pes::defender_cover
