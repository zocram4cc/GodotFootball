// A man throws himself down: simulation, or was he brought down after all? PES 2021's referee looks at the nearest opponent's challenge.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::dive {

enum class Challenge { kNone, kStandingTackle, kSlide, kKeeperSaves };
struct NearestOpponent {
  Challenge challenge = Challenge::kNone;
  float from_diver_m = 0, foot_from_diver_m = 0;  // the man; the point of his body that tackles
  unsigned clip = 0, clip_contact = 0;            // logic frames: how far his motion is, and when it touches
  unsigned ticks_per_second = 0;
};
bool WasBroughtDown(const NearestOpponent& opponent);

}  // namespace pes::dive
