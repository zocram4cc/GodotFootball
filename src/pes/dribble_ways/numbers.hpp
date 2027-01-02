// The numbers of the dribbler's searches, as PES has them in its program.
#pragma once

#include <cstdint>

namespace pes::dribble_ways {

struct Numbers {
  // --- the direction of least danger
  int directions = 72;                 // directions looked at, all round
  float full_circle = 360.f;           // degrees
  float half_circle = 180.f;           // degrees
  float quarter_circle = 90.f;         // degrees
  int steps = 15;                      // points looked at along each direction
  float step = 2.f / 3.f;              // metres between two of them
  float falloff_length = 10.f;         // metres: a point this far off would weigh nothing
  float line_margin = 0.5f;            // metres inside the touchline or goal line that still count as off the pitch
  float off_pitch = 100.f;             // the least such a point counts
  float lean_cost = 0.6f;              // what the weight adds to every point, and takes back per falloff_length toward the lean
  float standing_point = 1.1920929e-7f;  // metres: a point nearer than this has no direction
  float weight_from = 0.5f;            // the weight above this makes the near points count for more
  float weight_full = 1.f;             // and no more above this
  float power_near = 3.f;              // the power of the falloff at weight_from
  float power_span = 3.f;              // and what a full weight adds to it

  // --- the man who runs across his path, which bends the lean
  uint32_t last_player = 21;           // numbers above it are nobody
  float crossing_speed = 15.f;         // km/h: a slower man is not running across
  float facing_his_course = 60.f;      // degrees: he has to face this near his course
  float path_ahead = 5.f;              // metres of the dribbler's course looked at
  float look_ahead = 0.5f;             // seconds of the other man's run looked at
  float crossing_from = 30.f;          // degrees between the two runs: above this
  float crossing_to = 150.f;           // and below this it is a crossing
  float lean_twice = 2.f;              // the lean goes two thirds of the way to the side point
  float lean_thirds = 3.f;

  // --- the list of opponents where they will be
  float notice_easy = 1.f;             // how alert he is to opponents at level 0, and with the least of the ability
  float notice_full = 3.f;             // at the higher levels, and with the most of it
  float notice_level_three = 2.5f;     // at level 3
  float half = 0.5f;                   // the range of the ability is its centre and half its width each way
  float notice_length = 10.f;          // metres: a man this far plus these over his alertness is looked at
  float sleepy = 1.f;                  // metres more instead, for a man flagged out of it
  float watched = 5.f;                 // metres more instead, for a man 0x140A638C0 names
  float lead_length = 10.f;            // metres: a man this far away is led by all the frames asked for
  float in_front = 90.f;               // degrees: only a man this near the attacking direction can be in the way
  float way_length = 10.f;             // metres of the way looked along
  float circle_per_metre = 0.4f;       // radius of the circle round a man, per metre of his distance
  float circle_least = 2.f;            // metres
  float behind_allowed = -0.3f;        // a share of the way: a circle may reach this far behind him
  float beside = 1.f;                  // metres to the side of his place, when no way round the circle is found

  // --- going past a man
  int feint_kind = 6, feint_step = 6, feint_detail = 17;  // the latest entry of the list that marks a run just begun: OPEN
  float carry_weight = 0.9f;           // the weight the plain carry is chosen with
  float carry_weight_clear = 1.f;      // and when the man is far from the ball
  float walking = 25.f / 36.f;         // m/s (2.5 km/h): slower than this a man has no heading
  float far_squared = 16.f;            // m2: the crossing man farther than 4 m from the ball is left alone
  float at_his_feet_squared = 6.25f;   // m2: the dribbler has to be within 2.5 m of the ball
  float glance = 0.5f;                 // seconds of the other man's run looked at
  float lane = 5.f;                    // metres of the ball's way looked at
  float cut_across_from = 4.f, cut_across_to = 25.f;  // m2: a crossing point 2 to 5 m off is cut behind
  float cut_behind = 80.f;             // degrees turned then
  float turn_least = 60.f, turn_most = 90.f;  // degrees toward the side point
  int skill = 37;                      // which trick flag this is: OPEN
  float half_turn_share = 0.5f;        // the trick turns half the way
  float carry_thirds = 3.f;            // the plain carry turns two thirds of the way
  int pairs = 2;                       // a byte of the man at +0x4C has to be at least this: OPEN

  // --- letting the ball run on
  int held_back = 5;                   // which flag of the side this is: OPEN
  float goal_line_margin = 20.f;       // metres from the goal line: nearer than this it is not done
  float ball_slowest = 40.f, ball_fastest = 60.f;  // km/h
  float along_the_attack = 20.f;       // degrees between the ball's way and the attacking direction, at most
  float room_ahead = 15.f;             // metres, by 0x140A4DDC0
  float goal_point_squared = 12.25f;   // m2: nearer than 3.5 m to the thought's point it is not done
  float first_reach = 5.f, first_angle = 180.f, first_extra = 0.f;        // the search for who gets there first
  float second_reach = 20.f, second_angle = 120.f, second_extra = 3.f;    // and the wider one: it must find only him
  float ahead_of_search = 0.2f;        // seconds
  float round = 0.5f;
  float full_speed_at = 5.f;           // metres: a man this far off has to run this fast times
  float speed_asked = 20.f;            // km/h to count
  float angle_none_from = 60.f;        // km/h asked: the angle falls to nothing here
  float angle_widest = 90.f;           // degrees a man coming toward him may be off
  float mate_across = 8.f;             // metres sideways a mate may be
  float mate_along = 5.f;              // and along the pitch

  // --- which of the three ways
  int way_no = 4, way_open = 5, way_sure = 6;
  float straight = 30.f;                // degrees: course and angle within this of the attack count as straight ahead
  float two_pi = 6.2831854820251465f, degrees_per_radian = 57.2957763671875f;
  float strict_angle = 60.f;            // degrees between course and angle, for a strict man
  float attack_base = 40.f, attack_per_weight = 20.f, percent = 100.f;  // degrees off the attacking direction
  float slow_kmh = 10.f, slow_turn = 40.f;  // faster than this he does not turn more, below level 2 (or the other flag)
  float fast_kmh = 15.f, fast_turn = 60.f;  // and this at every level
  float room_wanted = 12.f;             // metres, by 0x140A4DDC0
  float step_ahead = 1.f;               // metres: where the sector starts
  int predict_kind = 5;                 // argument of 0x14063D3C0: OPEN
  float room_share = 1.2f;              // of the distance to the predicted point that has to be free
  float strict_length = 10.f, strict_half_angle = 60.f;
  float off_from = 10.f, off_to = 60.f, off_span = 50.f;    // degrees off the ball's way
  float pace_from = 15.f, pace_to = 30.f;                   // km/h along the angle
  float pace_span = -15.f;
  float length_behind = 5.f, length_per_share = 6.f, length_least = 10.f;  // metres
  float angle_per_slow = 90.f, angle_per_off = 60.f, angle_most = 180.f, angle_base = 50.f;  // degrees
  float halve = 0.5f, middle_divisor = 2.f;
  float spread_none = 90.f;             // degrees: a sector this wide gets no extra
  float extra_most_share = 2.f;
  float search_ahead = 0.3f;            // seconds
  float sector_wider = 40.f;            // degrees added when each found man is asked again
};

}  // namespace pes::dribble_ways
