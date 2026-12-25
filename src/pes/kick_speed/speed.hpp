// How softly and how hard a man can kick the ball the way he is about to.
#pragma once
#include <optional>

#include "../dice.hpp"
#include "../kick_memory.hpp"
#include "numbers.hpp"

namespace pes::kick_speed {

struct Range {
  float least, most;
};

// What decides the row of PES's table of speeds (SpeedRow), beside the kind of kick.
struct Contact {
  int height_band;
  kick::Direction direction;
  kick::Style style;
  uint16_t clip;
  bool ball_comes_fast;
};
int SpeedRow(int kind, const Contact& contact);
bool HasMomentum(bool on_the_run, float swinging_s);

struct Kick {
  int kind, height_band;
  kick::Part part;
  bool is_open_play, is_shot;
  bool is_header;                         // a header in the clip he plays now, not only by its kind
  int row;
  bool has_momentum, is_at_full_stretch;
  kick::Direction direction;              // as the kick was chosen
  kick::Direction direction_now;          // after what he has turned since
  float turned_from_target;               // degrees
  float kicking_power, swinging_s, gauge;
  bool with_weak_foot;
  int weak_foot_usage, heading;
  float meeting_speed, ball_speed;        // between him and the ball; the ball's own
  float ball_course_from_wanted, facing_from_wanted;  // degrees
  bool unknown_2924;                      // INF: the ball's +0x2924, set while PES follows its last touch
  float run_towards_target;               // km/h, below 0 away from it
  std::optional<int> stronger_by;         // Physical Contact over the opponent's, when one is on him
};

struct Answer {
  Range range;
  bool hammered;
};
int RowInTable(const Kick& kick);  // the same row but for two kinds
// `allowed`: the row's speeds.
Answer SpeedsOf(const Kick& kick, Range allowed, Dice& dice);

}  // namespace pes::kick_speed
