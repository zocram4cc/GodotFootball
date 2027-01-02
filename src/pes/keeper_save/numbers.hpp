// The numbers PES 2021 decides with what the goalkeeper does about a ball that comes to him (0x142112A50 with 0x142113390, 0x1421139A0, 0x140586A10).
// Metres, km/h, seconds, degrees. Change one here and he saves differently: README.md says what each does. How long he only drops onto a hard
// ball stands in PES's gk.json (anime.collapsingElapsedTime) and is read from there.
#pragma once

namespace pes::keeper_save {

struct Numbers {
  // Catch, punch or push away: by the ball's speed where he meets it, and his ability to catch.
  struct Hands {
    float catches_all_below = 60, better_adds = 10, far_adds = 20, far = 20;  // the last two over 20 m from the kick
    float punches_below = 80, punches_better_adds = 30;
    float high_straight = 1.2f, straight = 1.1f;             // more, for a ball straight at him from farther than 30 m, or one he faces
    float at_him = 5, reach = 0.9f, from_far = 30, faces_from_far = 12, faces = 8;
    float runs = 2, wrong_way_from = 70, wrong_way_to = 110, wrong_way = 155;  // he runs away from it: he only pushes it
    float thinks_seconds = 0.5f, thinks_seconds_best = 0.25f;  // after the kick he only pushes it away
  } hands;

  // The ball at his feet, or still far.
  struct Free {
    float view_seconds = 1.1f;                // the ball's way is looked at so far
    float near_the_post = 1.2f, post_counts = 0.8f, misses_by = 1;
    float in_front_of_line = 1, ball_at_his_feet = 1, ball_is_fast = 10;
    float far_seconds = 3, far_squared = 30.25f;
    float goal_seconds = 1, goal_seconds_out = 1.5f;
    float lying = 0.2f, lying_speed = 6500;   // metres an hour: a ball that hardly moves is picked up
    float low = 0.5f;                         // the ball so low is scooped up, a higher one punched
    float kick_seconds = 0.4f;                // when nobody knows when the man will touch it
  } free;

  // He cannot hold it because somebody is there: does he clear it instead.
  struct Clears {
    float box_margin = 1.6f, box_margin_slow = 1, slow = 5;
    float later_box_margin = 2.5f, later_box_margin_slow = 1, side_adds = 0.5f, others_later_seconds = 3;
    float waits_seconds = 1.5f, waits_speed = 10;
    int waits_frames = 2, snaps = 2;
    float before_the_line = 0.108685933f, reacts_seconds = 0.2f, out_of_the_box = 1;
    float hurries_seconds = 0.5f;
  } clears;
};
inline constexpr Numbers kPes;

}  // namespace pes::keeper_save
