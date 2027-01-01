#include "left_alone.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

constexpr uint32_t kTeam = 11, kMen = 22;

// How much nearer to us the line is pulled by how close the back men stand to the man who marked him.
float BackMensAllowance(LeftQuestions& q, const Numbers& n, uint32_t marker, int32_t side_first) {
  uint8_t closest = uint8_t(n.closeness_none);
  for (uint32_t place = 0; place < kTeam; ++place) {
    const uint32_t number = uint32_t(side_first) + place;
    if (number > 21 || !q.IsBackManOnPitch(number, place)) continue;
    const uint8_t at = q.Closeness(marker, number);
    closest = at < closest ? at : closest;
  }
  const float at = float(closest);
  float share = 1.0f;
  if (n.closeness_full < at) share = at >= n.closeness_none ? 0.0f : (at - n.closeness_none) / (n.closeness_full - n.closeness_none);
  return share * q.Allowance();
}

// Nobody near the end of it: the ball must be played from far from the side's set spot for him to be left.
bool LeftForTheFarBall(LeftQuestions& q, uint32_t ball_man) {
  if (ball_man <= 21) return false;
  if (q.NearLine(q.BackLineX(), q.PlaceX(), -q.Setting110())) return false;
  return q.BallFarFromSpot8(q.SettingB4());
}

// A team that holds its line (+0xC12A) leaves a man beyond its depth, unless its own back man runs there with him.
bool LeftBeyondTheLine(LeftQuestions& q, const Numbers& n, bool marked_before, float allowance) {
  const float unmarked = marked_before ? 0.0f : 1.0f, way = q.Forward();
  if (!(q.Depth() - (unmarked + 1.0f) > q.PlaceX() * way)) return false;
  if (q.NearLine(q.BallAcrossX(), q.PlaceX(), 0.0f)) return false;
  const float second = q.SecondDepth();
  return second - allowance + unmarked > q.PlaceX() * way && q.SettledFor(n.settled_seconds);
}

}  // namespace

bool LeftAlone(LeftQuestions& q, const Numbers& n, uint32_t man) {
  if (q.WeHaveTheBallInPlay() && std::fabs(q.OwnLine() - q.HisX()) > n.off_the_line_m) return true;
  const uint32_t ball_man = q.BallMan();
  if (ball_man == man) return false;
  if (q.TheirChaser() == man) return false;
  const float way = q.Forward();
  if (!(way * q.BallX() > way * q.OwnLine())) return false;
  if (uint32_t(q.RestartKind() - 2) <= 2) return false;

  const uint32_t place = man < kMen ? man % kTeam : 0;
  const uint32_t marker = q.MarkerBefore(place);
  const float allowance = marker <= 21 ? BackMensAllowance(q, n, marker, q.SideFirst()) : 0.0f;

  bool slow = q.AsksOfThePlace();
  if (ball_man <= 21 || q.TheirChaser() <= 21) {
    bool longer;
    if (q.BallIsSlow(n.slow_ball_s, longer) && longer) slow = true;
  }
  const bool of_the_side = q.AsksOfTheSide();

  if (way * q.BallX() - n.ball_ahead_m > way * q.PlaceX()) {
    if (!q.NearLine(q.OwnLine(), q.HisX(), -(allowance + q.SettingD0()))) return true;
    if (way * q.OwnLine() - n.past_line_m > way * q.HisX() && n.facing_angle > q.FacingAngle()) return true;
    const uint32_t ours = q.FirstOfSide(), theirs = q.FirstOfOthers();
    if (ours <= 21 && theirs <= 21 && theirs == man && (marker > 21 || marker == q.SideManNamed())) {
      if (way * q.XOf(ours) > way * q.HisX() && slow && !of_the_side) {
        if (!q.NearLine(q.BackLineX(), q.HisX(), -q.SettingD8())) return true;
        if (!q.NearLine(q.XOf(ours), q.OwnLine(), -n.second_line_margin_m) && 0.0f > way * q.HisX() && q.SettledFor(n.settled_seconds))
          return true;
      }
    }
  }

  if (q.TeamHoldsLine() && !of_the_side) {
    const uint32_t before = q.MarkerBefore(place);
    if (LeftBeyondTheLine(q, n, before <= 21, allowance)) {
      // PES's own last look: a back man already running back with him leaves the question to the far ball.
      const uint32_t nearest = before <= 21 ? before : q.NearestOfOurs();
      const float unmarked = before <= 21 ? 0.0f : 1.0f;
      float to_x;
      const bool covered = nearest <= 21 && q.IsBackPlace(nearest % kTeam) && q.RunsFor(nearest % kTeam, to_x) &&
                           way * q.PlaceX() > q.SecondDepth() - n.past_line_m + unmarked &&
                           way * to_x > q.SecondDepth() - n.run_short_m + unmarked;
      if (!covered) {
        q.Asks14();
        return true;
      }
    }
  }
  return LeftForTheFarBall(q, ball_man);
}

}  // namespace pes::marking_needs
