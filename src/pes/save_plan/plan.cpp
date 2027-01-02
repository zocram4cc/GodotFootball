#include "plan.hpp"

#include <cmath>
#include <numbers>

namespace pes::save_plan {

bool CanBeThereFirst(float their_frames, int my_frames) { return float(my_frames) > their_frames; }

float Degrees(float radians) {
  constexpr float kTurn = 2 * std::numbers::pi_v<float>, kPerRadian = 180 / std::numbers::pi_v<float>;
  if (0.0f > radians) radians += kTurn;
  return radians * kPerRadian;
}

bool IsOfMiddlingSpeed(float kmh, const Numbers& numbers) { return !(kmh > numbers.holds.fastest) && !(numbers.holds.slowest > kmh); }

bool IsWithinReach(float metres, float height, float his_height, const Numbers& numbers) {
  return numbers.holds.at_him > metres && his_height * 0.01f * numbers.holds.reach > height;
}

bool ClockSaysYes(unsigned frame, int catching, const Numbers& numbers) {
  const auto& n = numbers.holds;
  const float value = float(catching);
  float better = 0;
  if (!(n.catching_from >= value)) better = value >= n.catching_full ? 1.0f : (value - n.catching_from) / (n.catching_full - n.catching_from);
  constexpr float kHundred = 100;
  const float out_of = n.frames_in_100 - better * kHundred * n.better_takes / kHundred;
  return !(float(frame % 100) > out_of);
}

float KmPerHour(float fps, float per_frame) {
  constexpr float kSeconds = 60, kMinutes = 60, kMetresInAKm = 1000;
  return fps * kSeconds * kMinutes / kMetresInAKm * per_frame;
}

bool ConsidersTheQuickWays(float ball_kmh, float faces_off, const Numbers& numbers) {
  return numbers.reach.slow_ball > ball_kmh || faces_off > numbers.reach.faces_away;
}

bool FacingCallsForThem(float faces_off, const Numbers& numbers) {
  const auto& n = numbers.reach;
  return n.faces_fully > faces_off || (n.side_on_to > faces_off && faces_off > n.side_on_from);
}

int SideOfHim(float degrees_off, const Numbers& numbers) {
  const auto& n = numbers.reach;
  if (n.ahead > degrees_off) return 1;
  if (n.beside > degrees_off) return 2;
  return !(n.behind > degrees_off) ? 4 : 3;
}

bool IsOutsideTheBox(float ball_x, float ball_z, const Box& box) { return box.line > std::abs(ball_x) || std::abs(ball_z) > box.half_width; }

Where InTheBox(float ball_x, float ball_z, const Box& box, const Numbers& numbers) {
  const float edge = numbers.comes_out.inside_the_edge;
  if (box.line + edge > std::abs(ball_x) || std::abs(ball_z) > box.half_width - edge) return Where::kAtTheEdge;
  return Where::kDeepInTheBox;
}

bool OutTimeFits(float their_frames, float fps, const Numbers& numbers) {
  return !(their_frames > fps * numbers.comes_out.out_their_latest);
}

unsigned LatestPass(int fps, const Numbers& numbers) {
  return unsigned(fps) * unsigned(numbers.comes_out.out_ball_seconds) / unsigned(numbers.comes_out.out_ball_part);
}

}  // namespace pes::save_plan
