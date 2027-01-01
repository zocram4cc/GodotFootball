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
};
inline constexpr Numbers kPes{};

}  // namespace pes::cross_receiver
