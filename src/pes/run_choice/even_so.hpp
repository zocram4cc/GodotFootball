// May a man be given a run although a combination of his is under way (0x140601D80's rules). No address of PES's in the rules. x runs along the
// pitch, `onward` is a place along the side's attacking direction.
#pragma once

namespace pes::run_choice {

struct EvenSo {
  static constexpr float kBehindHim = 8.0f;                     // metres
  static constexpr float kDeepAll = 22.0f, kDeepServe = 15.0f, kDeepBall = 17.0f, kDeepSide = 2.0f, kDeepHim = 10.0f;  // short of the box's depth
  static constexpr float kServeLength = 90.0f, kServeWidth = 12.0f;
  static constexpr float kNearSquared = 225.0f, kWithinBoxSquared = 484.0f, kFarSquared = 676.0f;
  static constexpr float kMargin = -5.5f;                       // onside by this much
};

}  // namespace pes::run_choice
