// Every number behind how far a kick strays from where it was meant to go. The values are PES 2021's; this is the one place to change them. Speeds in
// km/h, lengths in metres, angles in degrees. A quality is 1 for perfect and falls; a chance runs from 0 to 1.
#pragma once
#include <cstdint>

#include "../bands.hpp"

namespace pes::kick_error {

inline constexpr float kBallRadius = 0.108685933f, kBall = 0.217371866f;  // its diameter, as PES has it

// Something for a short, a middle, a long swing and a header.
struct BySwing {
  float of[4];
};

struct Numbers {
  // The errors, from the qualities.
  struct Size {
    float bearing = 22.5f, elevation = 22.5f;  // degrees astray at the very worst
    float speed = 0.3f;                        // of the speed
    float spread = 4.25f, least_spread = 0.75f;  // how evenly PES's bell curve fills that: 0.75 mostly near 0
    float long_shot_from = 0.75f, long_shot_part = 0.25f;  // shots with a longer swing keep their speed: the quality counts a quarter
  } size;

  // Turned so far from where he stood at the start of his swing, he plays it backwards.
  struct Turned {
    float right_back = 157.5f;
    BySwing half_back = {{130, 120, 115, 180}}, half_back_on_the_run = {{125, 115, 110, 180}};
  } turned;

  // A middle swing forced to a hard kick: how much it is then like a long one.
  struct Forced {
    Band backwards = {50, 60}, across = {60, 75}, ahead = {65, 85};
    float at_most = 0.9f, lofted_least = 0.5f, lofted_more = 0.5f;
  } forced;

  // ---- The contact of foot and ball

  struct Contact {
    BySwing swing = {{0.9f, 0.88f, 0.86f, 0.86f}};
    float diving_header = 0.95f, overhead = 0.8f, high_volley = 0.85f, falling = 0.9f, rabona = 0.9f, heel = 0.7f;
    BySwing awkward = {{0.95f, 0.95f, 0.9f, 0.925f}};  // for a ball behind him, beside him or at full stretch

    // The faster he runs across the way of the ball, the worse.
    struct Running {
      float limit = 11, sprint = 28;        // up to the limit his speed counts as it is, above only as far as he has been sprinting
      BySwing limit_more_when_turned = {{2.5f, 5, 11, 5}};
      Band turned = {50, 100};              // the ball's way from where he faces
      Band across = {45, 135};              // the same, as it was last asked for
      float from = 22, from_less = 8.5f, to = 28, to_less = 6;  // the less he runs along with the ball the earlier
      float loss = 0.1f, loss_without_skill = 0.6f;
    } running;

    float across_loss = 0.3f;               // heads, outside and toe: times the square of how far across
    // All others by the direction of the ball.
    double backwards = 0.3, backwards_on_the_run = 0.2, backwards_by_skill = 0.3;
    float across_without_skill = 0.05f, across_without_skill_on_the_run = 0.1f;
    float long_across = 0.05f, long_across_without_skill = 0.1f, long_across_without_skill_on_the_run = 0.15f;
    float high_header = 0.9f, high_header_on_the_run = 0.85f;  // the ball in the highest band

    // Played as it comes, without a touch before.
    struct Moving {
      Band height = {0.326057792f, 0.652115583f};  // 1.5 to 3 balls: a higher one is a volley, which costs nothing here
      float with_skill = 0.85f, late = 0.95f;      // First-time Shot or One-touch Pass; a ball met late
      BySwing slow = {{10, 10, 10, 10}}, fast = {{50, 40, 30, 30}};  // the ball
      float least = 0.1f, more = 0.9f;
      BySwing loss = {{0.4f, 0.8f, 0.6f, 0.6f}};
    } moving;
  } contact;

  // ---- What he tries: harder and higher kicks stray more

  struct Effort {
    Band gauge = {0.2f, 1};
    Band shot_elevation = {6, 10};
    float aimed_height_of_goal = 0.7f;      // a shot he aims himself counts at least as its height, up to so much of the goal's
    float chip_turn = 0.4f;                 // of a quarter turn of the cosine
    float controlled_by_gauge = 0.25f, controlled_by_height = 0.02f, by_gauge = 0.35f, by_height = 0.04f;
    struct Pass {
      Band speed;                           // of a man without skill, and
      float loss;
    };
    Pass ground = {{60, 85}, 0.3f}, low = {{55, 80}, 0.4f}, other = {{60, 80}, 0.375f};
    float speed_by_skill = 10, loss_less_for_skill = 0.95f;
    Band pass_elevation = {20, 30};         // for a ball on the ground
  } effort;

  // ---- The ball he plays first time

  struct FirstTime {
    float with_skill = 0.8f, late = 0.95f;
    float slow = 15, fast = 50, by_skill = 15;  // how fast they meet
    double across = 8;                      // across his body, short swing or header
    struct Easier {
      float slow, fast;
    };
    Easier ahead_header = {15, 8}, ahead_short = {12, 6}, ahead_middle = {6, 0};
    float side_from = 55, side_to = 130, side_less_for_skill = 20;  // where the ball goes, from where he faces: from behind him it is easy
    Band height = {kBall, 0.434743732f};
    float height_least = 0.2f, height_more = 0.8f;
    float loss = 0.3f, loss_without_skill = 0.3f;
    // On top of it for how high the ball flies.
    Band elevation_speed = {10, 35};
    float elevation_loss = 0.1f, elevation_loss_without_skill = 0.1f;
  } first_time;

  // ---- The opponents

  struct Pressure {
    float header_more = 1.5f, fake = 0.3f;  // the kick that is only a feint, kind 110
    float loss = 0.4f, open = 1.3f, skill_helps = 0.5f, duel = 1.5f;
    float duel_strength = 0.8f, duel_strength_less = 0.4f;
    Band stronger_by = {-20, 20};           // Physical Contact, his against the opponent's
    Band duel_distance = {1, 2};
    int duel_fades_from_part_of_s = 6;      // INF: from a sixth of a second to a whole one after the opponent's own duel
    float bump = 0.25999999f;               // INF: how hard he was pushed in the air
  } pressure;

  float spread_least = 0.25f, spread_by_skill = 0.75f;  // skill alone narrows the bell curve
  float speed_least = 0.5f, speed_part = 0.5f;  // the contact counts half for the speed
  float elevation_part = 0.5f, elevation_part_in_the_air = 0.9f, elevation_part_acrobat = 0.7f;  // and by so much for the elevation
  float speed_backwards = 0.3f;

  // ---- To which side it goes wrong: the chance of the greater bearing, elevation, speed

  struct Sides {
    float even = 0.5f;
    Band ball_speed = {30, 50}, ball_speed_stretched = {9, 15.000001f};  // the ball that comes drags the kick along
    BySwing dragged = {{0.3f, 0.15f, 0.1f, 0.3f}};
    float dragged_long_stretched = 0.2f;
    Band aimed_off = {5, 25};               // a user's pass: towards where his stick points
    float aimed = 0.4f, aimed_from = 0.49f, aimed_to = 0.51f;

    double ball_is_high = 0.3260577991604805;
    Band height = {kBall, 0.434743732f}, gauge = {0.5f, 0.9f}, falls_or_rises = {-8, 8}, rises = {10, 20};
    BySwing high_least = {{0.05f, 0.15f, 0.25f, 0}}, high_more = {{0.9f, 0.7f, 0.5f, 0}}, rising = {{0.2f, 0.1f, 0, 0.2f}};
    float high_other = 0.5f;
    float low_shot = 0.75f;
    Band running = {10, 25};
    Band turned = {80, 130};
    float turned_less_for_running = 20, over_the_ball = 0.5f;
    Band sprint = {16, 22}, lofted = {20, 30};
    float sprint_lofted = 0.5f;

    double ball_faster = 0.7;               // the ball comes faster than he kicks it: the kick gets too hard
    float ball_faster_least = 0.3f, ball_faster_most = 0.7f, ball_faster_more = 0.4f;
    float limit_from = 0.7f, limit_to = 0.85f;  // near the hardest he can: it gets too soft
  } sides;

  // ---- Clips that send it wrong in their own way

  struct ByClip {
    float not_a_kick_speed = 0.1f;
    float late_header_bearing = 0.9f, late_header_rest = 0.1f;
    int always_high_headers[13] = {2082, 2122, 2123, 2129, 2131, 2132, 2145, 2146, 2170, 2176, 2180, 2191, 4243};  // clearances, falls, turns by 180
    int often_high_headers[21] = {2092, 2096, 2108, 2110, 2113, 2115, 2116, 2119, 2121, 2124, 2134, 2136, 2147, 2148, 2155, 2165, 2166, 2169, 2172, 2173, 2179};  // dives, to the side
    float often_high = 0.5f;
    Band hampered = {0.2f, 1};              // the square of what hampers him
    float high_when_hampered = 0.5f;
    float high_in_the_air = 0.9f, high_acrobat = 0.7f;
    int always_high[3] = {2428, 2436, 2579};         // the long instep at full stretch, the outside at y4
    int always_low[2] = {2592, 2594};                // short heels to 135 and 180
    int sliding[2] = {2563, 2564};
    int volley_across = 2643;                        // kick_short_0_0_inside_y4_090
    int inside_across[3] = {2474, 2477, 2617};       // kick_mid_0_0_inside_y0_090, the two of a duel: played to 135 they go to his standing foot's side or never
    int inside_volley_backwards = 2554;              // kick_mid_3_0_inside_y2_135
    float sliding_least = 0.8f, sliding_part = 0.2f, volley_least = 0.75f, volley_part = 0.25f;
  } by_clip;

  // ---- How well he is placed for the way the ball comes in and goes out

  struct Placing {
    // By the angle between the two ways, 0 for straight back where it came from: the quality near that, at two angles on either side and beyond the
    // farther one, straight between them.
    struct Curve {
      float near, middle, far;              // degrees
      float at_near, at_middle, at_far;
      float slow;                           // for a ball that hardly moves against him, whatever the angle
    };
    Curve ahead[4] = {{45, 120, 160, 1, 0.95f, 0.8f, 1}, {45, 110, 155, 1, 0.9f, 0.7f, 1}, {45, 100, 150, 1, 0.9f, 0.7f, 1}, {45, 80, 120, 1, 0.95f, 0.7f, 1}};
    Curve across[4] = {{45, 100, 140, 0.95f, 0.8f, 0.6f, 0.930000007f}, {45, 100, 140, 0.920000017f, 0.779999971f, 0.579999983f, 0.9f},
                       {45, 100, 140, 0.8f, 0.6f, 0.5f, 0.75f}, {45, 80, 120, 0.95f, 0.9f, 0.75f, 0.95f}};
    Curve backwards[4] = {{45, 100, 150, 0.45f, 0.45f, 0.45f, 0.45f}, {45, 100, 150, 0.4f, 0.4f, 0.4f, 0.4f}, {45, 100, 150, 0.3f, 0.3f, 0.3f, 0.3f},
                          {45, 100, 150, 0.6f, 0.6f, 0.6f, 0.6f}};
    Curve forced_across = {0, 0, 0, 0.0699999928f, 0.129999995f, 0.0299999714f, 0.0999999642f};  // a forced middle swing has so much less
    float forced_backwards = 0.099999994f;
    float header_far_hampered = 0.1f;       // headers across: less at the far end, by what hampers him
    Band header_hampered = {0.2f, 1};
    Curve turning_across = {45, 80, 120, 0.5f, 0.45f, 0.4f, 0.5f};  // the headers of IsTurningHeader, to the one side
    float turning_backwards = 0.5f;
    Band height = {kBall, 0.869487464f};    // of the ball at the top of its next hop
    float meeting_from = 15, meeting_to = 20, less_for_height = 5;
    struct Height {
      float middle, high;                   // a ball of band 4 or 7, and of 6 or 9
    };
    Height by_height[4] = {{0.95f, 0.8f}, {0.85f, 0.7f}, {0.8f, 0.6f}, {1, 0.95f}};
    Band foot_bands = {4, 6}, head_bands = {7, 9};
    float runs_from = 11, runs_sprinting = 17;
    float slow_until = 18, sprinting_from = 22, while_running = 0.98f, while_sprinting = 0.8f;
    float awkward = 0.9f;                   // at full stretch or beside him
  } placing;

  // ---- Miskicks

  struct TooFast {                          // the ball comes too fast for him
    struct Speeds {                         // from here on he may miss it, and here he does; of a man without skill and of the best
      float from, from_skilled, to, to_skilled;
    };
    Speeds of[4] = {{39, 51, 62, 70}, {36, 48, 56, 64}, {22, 38, 44, 52}, {62, 70, 82, 90}};
    Speeds forced_less = {13, 8, 11, 10};
    float header_on_the_run = -5, header_from_hampered = 23, header_to_hampered = 20;
    BySwing chance = {{0.85f, 0.9f, 0.95f, 0.68f}}, less_for_skill = {{0.2f, 0.2f, 0.2f, 0.08f}};
    float with_skill = 0.8f;
  } too_fast;
  float sure = 0.8f;                        // INF: what hampers him takes so much of his control

  struct Twisted {                          // he runs while his body is turned away from the ball's way
    float runs_from = 16, runs_to = 24, runs_to_less = 3;
    Band turned = {45, 90};
    float less_for_skill = 0.5f;
    float turned_from = 45, turned_from_less = 22.5f;
    BySwing turned_to = {{135, 135, 90, 135}}, turned_to_less = {{25, 50, 30, 25}};
    struct Chance {
      float least, most;
    };
    Chance of[4] = {{0, 0.4f}, {0, 0.8f}, {0.7f, 0.9f}, {0.3f, 0.6f}};
    Chance lofted[4] = {{0.4f, 0.7f}, {0.6f, 0.9f}, {0.8f, 1}, {0.3f, 0.6f}};
    float falling = 0.4f, stretched = 0.8f;
    BySwing skill_helps = {{1, 0.8f, 0.5f, 0.8f}}, skill_helps_lofted = {{0.8f, 0.5f, 0.3f, 0.8f}};
  } twisted;

  struct Backwards {                        // he plays it behind himself
    struct Chance {
      float unskilled, skilled;
    };
    Chance of[4] = {{0.3f, 0.05f}, {0.4f, 0.1f}, {0.9f, 0.6f}, {0.2f, 0}};
    Chance on_the_run[4] = {{0.5f, 0.2f}, {0.6f, 0.3f}, {0.95f, 0.75f}, {0.4f, 0.05f}};
    float forced = 0.4f, forced_on_the_run = 0.3f;  // more for a forced middle swing
  } backwards;
};

inline constexpr Numbers kPes;

}  // namespace pes::kick_error
