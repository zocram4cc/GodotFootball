// How a man falls into a run, as PES 2021 does it: from which point of the stride, and how quickly the motion before gives way.
#pragma once

namespace pes::footwork {

struct Range {
  float from, to;
};

// Metres, seconds and degrees; pace as in ../running/numbers.hpp.
struct StartNumbers {
  Range speed_kmh = {5, 28};       // a run is no slower and no faster
  float of_highest_pace = 0.95f;   // the last bit of his top pace comes only while he runs
  float stays_s = 0.1f;            // so long he does nothing else
  float blend_s = 0.3f;            // from the motion before
  float blend_ready_s = 0.16666667f;  // if he already stands as a runner does:
  float ready_turn = 45;           // his body turns less than this,
  float ready_crouch = 0.4f;       // his head is no lower than this below his height,
  Range ready_left = {-0.1f, 0.35f}, ready_right = {-0.35f, 0.1f};  // and his feet are under him, to the side
};
inline constexpr StartNumbers kStart;

// The step he comes from ends on one of four points of the stride.
struct Stride {
  bool mirrored;   // PES has each motion once and mirrors it for the other foot
  bool on_the_way; // the foot is in the air, INF
};
Stride StrideOf(int foot);
float PhaseOf(const Stride& stride);  // where in the stride the run begins, 0 to 1

struct Posture {
  float body_turn;              // still to come
  float height, body;           // his height, and his size beside PES's normal one
  float head_height;            // now
  float left_foot, right_foot;  // to the side of his middle; to the left is positive, INF
};
bool IsReadyToRun(const Posture& posture, const StartNumbers& = kStart);

}  // namespace pes::footwork
