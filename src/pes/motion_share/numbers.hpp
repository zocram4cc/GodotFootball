// A share from 0 to 1 that PES 2021 gives a man's motion (0x1409F34A0, asked by 0x1409F4580; what it scales: OPEN). Degrees.
#pragma once

namespace pes::motion_share {

struct Numbers {
  int told_job = 0x3A, held_job = 0x24;  // the team's job ids (INF)
  float near_full = 50, near_none = 90;  // degrees off the analysis's way, turned round
  float job_part = 0.3f, job_base = 0.5f;
  float counted = 0.15f, otherwise = 0.3f;
  float ahead = 22.5f, answers_below = 16;
};
inline constexpr Numbers kPes{};

}  // namespace pes::motion_share
