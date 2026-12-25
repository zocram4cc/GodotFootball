#include "tackle.hpp"

#include <algorithm>

namespace pes::defender_tackle {

int TackleBoldness(const Temper& t) { return t.is_booked ? 0 : t.is_destroyer + t.most_aggressive; }

int SlideBoldness(const Temper& t) {
  constexpr int kBoldest = 3;
  if (t.is_booked) return 0;
  return std::min(kBoldest, t.is_destroyer + t.pressuring_aggressive + 2 * t.most_aggressive + t.tight_marking + t.chases_the_game + t.is_tired + t.flag_b8a2);
}

float TouchToCome(float frame, float contact_frame) {
  constexpr float kQuarterTurn = 90;
  const float to_come = !(frame > 0) ? 1 : frame < contact_frame ? (frame - contact_frame) / (0 - contact_frame) : 0;
  return to_come * kQuarterTurn;
}

int FramesNeeded(int motion_frames, int boldness, int fps, const Numbers& numbers) { return motion_frames - int(float(fps) * numbers.tackle.late_seconds[boldness]); }

int KindOfReach(float distance, const Numbers& numbers) { return distance > numbers.tackle.middle ? 2 : distance > numbers.tackle.near; }

bool TakesItWithoutATackle(float turned, float his_distance_squared, float mine_squared, const Numbers& numbers) {
  const auto& n = numbers.unneeded;
  float opposed = turned > n.same_way_until ? turned < n.other_way_from ? (turned - n.same_way_until) / (n.other_way_from - n.same_way_until) : 1 : 0;
  opposed = opposed * n.nearer_by_when_turned_adds + n.nearer_by;
  return opposed * opposed < his_distance_squared - mine_squared;
}

float SlideSpeed(int boldness, const Numbers& numbers) {
  constexpr float kBoldest = 3, kPercent = 100;
  const float careful = boldness <= 0 ? 1 : boldness < kBoldest ? (float(boldness) - kBoldest) / -kBoldest : 0;
  return careful * kPercent * numbers.slide.speed_of_the_careful_adds / kPercent + numbers.slide.speed;
}
float SlideReach(int boldness, const Numbers& numbers) { return float(boldness) * numbers.slide.within_per_boldness + numbers.slide.within; }

}  // namespace pes::defender_tackle
