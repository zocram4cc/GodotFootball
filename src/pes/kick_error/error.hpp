// How far a kick or header can stray from where it is meant to go.
#pragma once
#include <optional>

#include "../dice.hpp"
#include "../kick_memory.hpp"
#include "numbers.hpp"

namespace pes::kick_error {

// One of the three errors: `most` at the very worst, on the plus side with the chance `plus_share`; `spread` is that of the bell curve it is drawn from.
struct Error {
  float most, plus_share, spread;
};
struct Errors {
  Error bearing, elevation;  // degrees
  Error speed;               // of the speed
};

// The kick does not stray but fails.
enum class Miskick : int { kBallTooFast = 0, kTwisted = 1, kBackwards = 2, kNone = 3 };
struct Failure {
  Miskick miskick = Miskick::kNone;
  float share = 0;           // how much of the error is certain
  float control = 1;         // of the ball, after what hampers him
};

struct Opponent {
  float distance;                   // metres
  int stronger_by;                  // his Physical Contact over the opponent's
  bool is_in_a_duel;
  int frames_since_duel, frames_per_second;
};

// Everything the errors follow from.
struct Kick {
  kick::Choice chosen;              // its direction as the clip corrects it (DirectionOf)
  kick::Direction direction_chosen; // before that
  kick::Part part;
  kick::Swing swing;
  kick::Style style;
  uint16_t clip;
  bool with_left, is_shot, is_open_play, is_cross, is_late;
  bool clip_has_one_contact, is_header_in_clip;
  bool is_manual, is_aimed_by_user, is_users;  // a user steers the kicker, and how
  bool users_errors_are_off;
  float skill, gauge, sprint;       // the last in percent of a full second
  bool plays_first_time_well, clears_acrobatically, strikes_acrobatically;  // his player skills for this kick
  float hampered;                   // kick_pressure

  // The ball as it is to go.
  float speed, bearing, elevation, elevation_exact, target_height, goal_height;
  // Its movement now.
  float height, height_next, ball_speed, ball_speed_flat, ball_speed_flat_next, ball_rising, ball_bearing, ball_bearing_next, ball_hop;
  // Himself.
  float facing, facing_at_start, aimed_bearing, wanted_bearing;
  bool swings;
  float running, running_forward, moving, moving_flat;  // km/h: now; the last two when the clip began
  float meeting, meeting_flat;      // the ball against him
  std::optional<Opponent> near;     // on his feet
  std::optional<int> bumped_stronger_by;  // in the air: the man who pushed him
  float hardest;                    // km/h (kick_speed), filled if AsksForHardest
};

// The direction PES reckons with, from the clip and how he has turned.
kick::Direction DirectionOf(const Kick& kick);
bool AsksForHardest(const Kick& kick);

Errors ErrorsOf(const Kick& kick);
Failure FailureOf(const Kick& kick, Dice& dice);
// What hampers him, 0 to over 1, from the opponents.
float Hampered(const Kick& kick);

// Parts of the above.
struct Qualities {
  float bearing, elevation, speed;                       // for the size of the errors
  float bearing_spread, elevation_spread, speed_spread;
};
Qualities QualitiesOf(const Kick& kick);                 // quality.cpp
float ForcedShare(const Kick& kick);
void PutRightByClip(const Kick& kick, Errors& errors);   // by_clip.cpp
struct Sides {
  float bearing, elevation, speed;
};
Sides SidesOf(const Kick& kick);                         // sides.cpp
float PlacingOf(const Kick& kick);                       // placing.cpp

inline bool IsBackwards(kick::Direction direction) {
  using kick::Direction;
  return direction == Direction::kBehindMinus || direction == Direction::kMinus135 || direction == Direction::kPlus135 || direction == Direction::kBehindPlus;
}
// The three ways PES tells apart where it sorts the directions between its steps too.
enum class Way { kBackwards, kAcross, kAhead, kNone };
inline Way WayOf(kick::Direction direction) {
  const uint32_t step = uint32_t(int(direction));  // PES asks step <= 17 unsigned: a negative one is none of the three
  if (step <= 2 || (step >= 15 && step <= 17)) return Way::kBackwards;
  if (step <= 4 || step == 13 || step == 14) return Way::kAcross;
  return step <= 12 ? Way::kAhead : Way::kNone;
}
inline bool IsLofted(kick::Style style) {  // 0x1407245B0
  using kick::Style;
  return style == Style::kThroughPass2 || style == Style::kLoftedPass || style == Style::kHighPass || style == Style::kClearance || style == Style::kChipShot;
}
inline float Of(const BySwing& values, kick::Swing swing, float broken_off) { return swing < kick::Swing::kBrokenOff ? values.of[int(swing)] : broken_off; }
inline float Between(float at_0, float at_1, float share) { return (at_1 - at_0) * share + at_0; }

}  // namespace pes::kick_error
