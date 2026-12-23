// Where PES calls the ball's flight: its registers and stack made into arguments. Everything here knows PES's calling convention and
// addresses; nothing else in this directory does.
#include "../pes_replace.hpp"
#include "track.hpp"

namespace {

using namespace pes::ball_flight;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifthArgument = 0x28, kSixthArgument = 0x30;  // above the return address and four empty slots

template <typename T>
T& At(uint64_t address) {
  return *reinterpret_cast<T*>(address);
}

constexpr uint64_t kStepsPerSecond = 0x14351AE54;  // float, 54 in a match
constexpr uint64_t kMatchMain = 0x1436F3DC8;       // its +0x2C0 is the setting whose +0x1A is the stadium kind
constexpr uint16_t kStadiumWithPit = 10;
constexpr uint64_t kConstantRegistry = 0x1437F4808;  // -> array of entries; +8 of entry 4 is the constant::Ball
constexpr int kBallConstantsEntry = 4;
constexpr uint64_t kBallConstantsAt = 8;  // behind its vtable

bool PitAroundPitch() { return At<uint16_t>(At<uint64_t>(At<uint64_t>(kMatchMain) + 0x2C0) + 0x1A) == kStadiumWithPit; }
float StepSeconds() { return 1.0f / At<float>(kStepsPerSecond); }
const BallConstants& Tune() {
  const uint64_t entries = At<uint64_t>(At<uint64_t>(kConstantRegistry));
  const uint64_t entry = At<uint64_t>(entries + 8 * kBallConstantsEntry);
  return At<const BallConstants>(At<uint64_t>(entry + 8) + kBallConstantsAt);
}

// (seconds, without spin, turn, ball, constants, keep the first speed)
void StepOnce(PesState& s) {
  const StepOptions options = {.without_spin = uint8_t(s.gpr[RDX]) != 0,
                               .turn = uint8_t(s.gpr[R8]) != 0,
                               .pit = PitAroundPitch(),
                               .keep_first_speed = At<uint8_t>(s.gpr[RSP] + kSixthArgument) != 0};
  Step(At<BallState>(s.gpr[R9]), s.x_f32(0), At<const BallConstants>(At<uint64_t>(s.gpr[RSP] + kFifthArgument)), options);
}

// (ball, track)
void Predict(PesState& s) { PredictTrack(At<BallState>(s.gpr[RCX]), At<BallTrack>(s.gpr[RDX]), StepSeconds(), Tune(), PitAroundPitch()); }
void Continue(PesState& s) { ContinueTrack(At<BallState>(s.gpr[RCX]), At<BallTrack>(s.gpr[RDX]), StepSeconds(), Tune(), PitAroundPitch()); }

}  // namespace

PES_REPLACE(140876360, StepOnce, {s.gpr[R9], sizeof(BallState)})
PES_REPLACE(140876020, Predict, {s.gpr[RCX], sizeof(BallState)}, {s.gpr[RDX], sizeof(BallTrack)})
PES_REPLACE(140876200, Continue, {s.gpr[RCX], sizeof(BallState)}, {s.gpr[RDX], sizeof(BallTrack)})
