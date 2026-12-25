// The computer coach's numbers. All are PES's.
#pragma once
#include <cstdint>

namespace pes::computer_coach {

struct StyleNumbers {
  float clearly_stronger = 0.9f;  // in team strength

  // How often he begins with which style, out of the sum of the three.
  struct Mix {
    int attacks, defends, balanced;
  };
  Mix stronger = {7, 0, 3}, weaker = {4, 4, 2}, even = {3, 2, 5}, born_attacker = {10, 0, 0}, born_defender = {0, 10, 0};

  // The minute of the first half at which he gives that up. Later than the last means: not before half-time.
  uint32_t attacks_until_from = 10, defends_until_from = 20, until_to = 46, last_minute = 45, never = 100;

  // The minute of the second half from which only the result counts: 73 to 82 on the match's clock. A coach by nature: 45 to 64.
  uint32_t result_counts_from = 28, result_counts_over = 10, by_nature_over = 20;
};
inline constexpr StyleNumbers kStyle;

// When a tired man goes off.
struct TiredNumbers {
  // From this minute of the second half on a coach uses his changes: the late one two thirds of them, the usual one a third and then two thirds,
  // the early one two thirds and then all.
  uint32_t late_from_min = 25, usual_from_min = 15, early_from_min = 10, early_all_from_min = 20;

  // Stamina in per cent, for the three kinds of coach. The score says who goes first: the tiredest of the lowest hundreds.
  struct Limits {
    int late, usual, early, score;
  };
  Limits in_front = {25, 40, 45, 0};  // attacking midfielders, wingers, strikers
  Limits on_the_sides = {20, 30, 40, 1000};
  Limits in_the_centre = {20, 30, 40, 2000};
  Limits others = {0, 0, 15, 3000};
  int stamina_at_most = 50;

  // The man a person plays, and men in form, stay until they have half of that.
  int score_of_own_man = 500, score_of_man_in_form = 100;
  float half = 0.5f, a_little = 0.05f;
  int best_form_of_all = 7;

  int goals_counted = 3, assists_counted = 5;  // more of his side's than this are not asked for
  float good_part = 0.5f;
};
inline constexpr TiredNumbers kTired;

// Which of two reserves: so much more in overall outweighs all else but the line, and so much more all but the super sub.
struct RatingNumbers {
  int much_stronger = 15, stronger = 8;
};
inline constexpr RatingNumbers kRating;

// A better man for the score.
struct SwapNumbers {
  uint32_t second_from_min = 15, third_from_min = 25;  // of the second half: he makes the second and the third such change
  int least_position = 4;                              // only for a man from central midfield forward
  int super_sub = 6;                                   // counts as so much more in overall
  int is_on_already = 10;                              // and so does being on the pitch
  float all_stamina = 100, by_stamina = 0.2f, without_stamina = 0.8f;  // a man without stamina is worth four fifths
  int nearly_in_form = 2;
  int best_form_waits = 4, better_form_waits = 2, nearly_in_best_form = 4, not_in_worse_form = 8;
  int clearly_more = 5;
};
inline constexpr SwapNumbers kSwap;

}  // namespace pes::computer_coach
