// The errors of the kick PES's match is about to play.
#pragma once
#include "error.hpp"

namespace pes::kick_error {

struct Drawn {
  Errors errors;
  Failure failure;
};
// `velocity`: of the ball as it is meant to go, metres a step.
Drawn DrawErrors(PesState& s, uint64_t kicker, const kick::Vec3& velocity);

}  // namespace pes::kick_error
