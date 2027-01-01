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

  // The man who gets on the end of it (0x14061C120).
  struct Receiver {
    float before_box = 2;        // m: the ball at most so far before the box
    float line_beyond_box = 3;   // m: their offside line at least so far from the box line
    float carrier_off = 65;      // degrees off the team's way: turned so far away from it
    float carrier_kmh = 22.5f;   // and faster than this, no cross
    float ball_low = 0.8f;       // m
    float back_of_box = 15;      // m before the box a man may stand
    float look_side = 2;         // handed to 0x140A4C9A0 (OPEN)
    float towards_within = 60;   // degrees: his run points the team's way
    float room_wide = 90, room_far = 20;      // degrees either side, metres
    float room_narrow = 160, room_near = 2.4f;
    float near_end = 5, room_at_end = 4;      // m before field[0x20]; handed to 0x140A4E250 (OPEN)
    int job = 0x26, order = 6, waiting_job = 0x30;  // names INF
  } receiver;
};
inline constexpr Numbers kPes{};

}  // namespace pes::cross_receiver
