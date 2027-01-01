// The numbers of "which man takes an offered place", to read and to tune. PES's own. Lengths are metres, angles degrees. A man's score is
// his metres from the place, with these added; the lowest wins.
// INF: what the number is for is read from how it is used, not known.
#pragma once
#include <cstdint>

namespace pes::place_taker {

struct Numbers {
  int settings = 187;                       // of 0x141E5D4C0
  int instruction = 15;                     // OPEN: a man under it takes no place
  float worst = 200;                        // no score from here up is taken
  int held_line = 2;                        // OPEN: a man staying in it takes none
  int motion = 50;                          // OPEN: in it the room past his line is `past_line_in_motion`
  float past_line = 5, past_line_in_motion = 7;
  float facing = 90, facing_of_the_holder = 5;  // degrees off straight the place may lie from his spot
  float spot_ball_margin = 10;              // the man in the team's 0x4B48: the ball no further than this beyond his spot
  float holder_bonus = -0.7f;               // who had the place keeps it
  float ahead_bonus = -1.5f;
  float other_penalty = 5;                  // 0x140630780 says so
  float busy_penalty = 15;                  // his motion is none of 2, 3 and 13
  float turned_near_squared = 1.44f, turned_from = 130, turned_penalty = 8;
  float clearly_better = 3;                 // scores closer than this: the man whose spot is nearer the place,
  float spot_slack = 2.5f;                  // unless it is no more than this further

  float wider_than_goal_area = 6;           // m, of 0x140630880: a place further out than this is nobody's from another line

  // 0x140630E60: when a man who does not stay back is refused a place (it answers that he may not be refused by saying no).
  float holder_room = 1.5f, holder_angle = 4;  // for the man who had it
  float too_near = 12;                      // m from the place
  float past_deep_line = 6;                 // m, of 0x140A4C720, and from his spot along the pitch
  float spot_angle = 65;                    // degrees off straight ahead that his spot lies
  float across_from_place = 8, spot_from_place = 10;  // m
};

inline constexpr Numbers kPes{};

}  // namespace pes::place_taker
