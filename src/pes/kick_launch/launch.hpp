// What becomes of a kick when the foot meets the ball: the dice for its errors, then the ball it leaves.
#pragma once
#include <optional>

#include "../kick_contact/contact.hpp"
#include "../kick_error/error.hpp"
#include "../kick_memory.hpp"
#include "numbers.hpp"

namespace pes::kick_launch {

using kick_contact::Movement;
using kick_contact::Stray;
using kick_error::Miskick;

// Which way a ball goes. PES keeps its speed in metres a step here.
struct Course {
  float bearing, elevation, speed;
};
Course CourseOf(const Vec3& velocity);

struct Kick {
  kick::Choice chosen;
  kick::Part part;
  kick::Swing swing;
  kick::Style style;
  bool is_shot, is_manual, is_aimed_by_user, chips_well;
  float gauge;
  float running_at_clip;      // km/h along the ground, when the clip began
  Vec3 velocity, spin;        // as meant; metres a step, and as kick_contact::SpinOfKick
  Course meant;
  Vec3 target;
  float half_goal;
  Vec3 ball;                  // where it is now
  float ball_speed, ball_hop; // metres a step along the ground, in the step after the next; metres
  float corner_ball_slow, corner_ball_fast;  // Corner::ball_fast in metres a step
  kick_error::Errors errors;
  kick_error::Failure failure;
};

// The course with its errors.
struct Drawn {
  Course course;
  Miskick miskick;
  std::optional<Stray> glance;  // the ball was too fast for him: how he hits it instead; the course is then as meant
};
Drawn DrawCourse(const Kick& kick, Dice& dice);

// Where he hits the ball for this, no farther from its middle than `most`.
Stray DrawStray(const Kick& kick, const Drawn& drawn, kick_contact::Miss most, float skill, Dice& dice);

// The ball and its own movement, as the foot meets it.
struct Incoming {
  Vec3 movement;              // of its next step, metres a step
  Vec3 velocity, spin;        // metres and radians a second, in space
  float facing;               // of the kicker, when his clip began
  float steps_per_second;
};
struct Struck {
  Movement ball;              // metres a step, spin as SpinOfKick
  float off_centre;           // how far from its middle he hit it
};
struct SpeedRange {
  float least, most;          // km/h (kick_speed)
};
Struck StrikeBall(const Kick& kick, Stray stray, const Incoming& incoming, const SpeedRange& possible);

// Whether he loses his balance over the kick.
struct Footing {
  kick::Choice chosen;
  kick::Swing swing;
  Miskick miskick;
  bool is_pushed;             // on a kick for which PES has jostled clips: a stronger man beside him is in a duel
  bool may_stagger;           // his action and his clip allow it
  float clip_turns;           // degrees the clip turns him by
};
bool LosesBalance(const Footing& footing);

}  // namespace pes::kick_launch
