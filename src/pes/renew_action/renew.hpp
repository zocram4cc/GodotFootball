// Whether a man may take up his action anew (0x140928440).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::renew_action {

struct Questions {
  virtual float HeadingFromBall() = 0;  // degrees, 0 where he is on it
  virtual float HeadingMoving() = 0;    // degrees, 0 where he stands
  virtual int32_t StateKind() = 0;      // +0x878
  virtual float OffTeamHeading(float heading) = 0;
  virtual float OffFacing(float heading) = 0;  // from where he faces (+0x554)
  virtual int32_t Action() = 0;         // +0x874
  virtual int32_t Other() = 0;          // +0x1978
  virtual int32_t TeamAction() = 0;     // what the team has him doing, 0 where he has no place
  virtual uint32_t RunFor() = 0;        // frames of it so far
  virtual uint32_t Frames(float seconds) = 0;
};

bool MayRenew(Questions& q, const Numbers& n);

}  // namespace pes::renew_action
