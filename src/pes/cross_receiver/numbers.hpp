// The numbers PES 2021 decides with who gets on the end of a cross (asked by centering_get_choose). Metres. Change one here and they move
// differently: README.md says what each does.
#pragma once

namespace pes::cross_receiver {

struct Numbers {
  // Is another man already there (0x14061B830).
  struct Covered {
    float level_with = 7.5f;  // across the pitch: this near to me counts as taking my place
    int far_post_job = 0x26;  // the job, in the team's list, of the others looked at (name INF)
  } covered;

  // One more man is sent towards the far side (0x14061BC50).
  struct Sent {
    float too_wide_beyond = 3;     // m outside the box's side line: no cross from there
    float back_from_box = 18;      // m: the ball at most so far before the box
    int job = 0x26, order = 7;     // what he is given (names INF)
    int least_role = 4;            // of the team's roles, INF: forwards
    float crowded = 50;            // 0x14044E020's answer above this leaves a man in job 0x1E alone (OPEN)
    float look_side = -0.4f;       // handed to 0x140A4C9A0 (OPEN)
    float spot_near = 7;           // m across: job 0x1E's spot this near the middle must be on the ball's side
    float back_of_box = 10;        // m before the box: from here on he may go
  } sent;

  // The team pushes on and one more joins (0x14061CB00).
  struct Joins {
    int least_attack = 2;    // the team's attacking level, -1 to 4
    float before_box = 7;    // m: the ball at least this far up
    int job = 0x26, order = 5, least_role = 4;
  } joins;
};
inline constexpr Numbers kPes{};

}  // namespace pes::cross_receiver
