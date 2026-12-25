// Every number behind what becomes of a kick when the foot meets the ball. The values are PES 2021's; this is the one place to change them. Speeds in
// km/h, lengths in metres, angles in degrees. Places on the ball in its radii.
#pragma once
#include "../bands.hpp"
#include "../ball_flight/flight.hpp"

namespace pes::kick_launch {

struct Numbers {
  // A twisted kick or one played behind himself strays by more than a clean one: by 71 to 100 % of the worst, and by so much at least.
  float miskick_least = 8;

  // A shot at the outer half of the goal is not to stray to the goalkeeper: one that would is drawn again.
  struct Corner {
    float outer = 0.5f;                   // from this part of the half goal on
    int draws_again = 6;
    float inwards_most = 1.8f;            // it may stray inwards to so far from that line; less for a soft shot of a slow ball
    float soft = 0.5f, for_gauge = 0.5f;  // the parts of it
    Band gauge = {0.2f, 1};
    Band ball_fast = {30, 50};
  } corner;

  float low_shot_strays_down = 0.5f;      // a shot off the ground
  struct Chip {                           // of a ball below his chest, while he runs
    Band runs = {11, 19}, runs_with_skill = {16, 22};
    float lower = 0.3f;                   // by up to so much
    int luck_from = 2001, luck_most = 1001;
    int highest_band = 1;                 // of kick::Choice::height_band
  } chip;

  float passes_rise_most = 20;            // how fast a ground or through pass can go up, unless he hits past the ball

  // The ball was too fast for him: he hits it where he did not want to. By how much he misses its middle: a big miss, a middling one, a small one.
  struct Glance {
    struct Miss {
      float for_hampered, least;
    };
    Miss side[3] = {{0.14f, 0.16f}, {0.1f, 0.11f}, {0.06f, 0.06f}};
    Miss height[3] = {{0.15f, 0.1f}, {0.06f, 0.06f}, {0.03f, 0.03f}};  // the first of each only for a ball in the air
    Band control = {0.2f, 1};
    Band in_the_air = {2 * ball_flight::kBallRadius_m, 4 * ball_flight::kBallRadius_m};  // the ball's hop
    float height_first = 50;              // percent, of a ball in the air
    float header = 1.25f, high_header = 1.5f;
    int high_header_band = 9;
    float turn_most = 5, lift_most = 5, speed_most = 0.1f;
  } glance;

  // Any other kick hit beside the middle: the error it was drawn, told as a place on the ball.
  struct OffCentre {
    float side = 0.8f, height = 0.6f;     // of the error's angle
    float foot = 0.1f;                    // of it goes into the foot's own way, to either side
    float speed = 0.25f;                  // of the error in speed
    float skill = 0.25f;                  // so much closer to the middle at least does the best man hit it
    float miskick_from = 0.8f;            // twisted or backwards: at least so near to the most he can miss by
  } off_centre;
  float opposite_side = 100;              // a ball that leaves so far round, but on the other side: he hits its other side instead

  // The ball's own movement in the kick.
  struct Own {
    float spin_left[5] = {1, 0.6f, 0.2f, 1, 1};  // by kick::Swing
    float back_most = 1.5f;                // INF: how squarely he holds the foot against it, 1 to this, so that it comes off along his kick
    float straight = 0.01f;
    float slower_than = 15;                // a ball coming off so slowly adds nothing
  } own;
  float spin_most = 8;                     // turns a second

  // He loses his balance.
  struct Stagger {
    float pushed_within = 1;               // by a stronger opponent
    float turned_clip = 45;                // the clip turns him more than this
    int highest_band = 4;
    float on_the_run_from = 13.5f, fast_from = 20;
  } stagger;

  // INF: a message to the kicker's user when the kick strayed by more than this.
  struct Told {
    float elevation = 6.7f, bearing = 6.7f, speed = 6.5f;
    Band hard = {60, 95};                  // two degrees less of the bearing for a hard one
  } told;
};
inline constexpr Numbers kPes;

}  // namespace pes::kick_launch
