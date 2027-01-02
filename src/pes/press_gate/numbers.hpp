// The numbers of the gate asked by the press (0x140634470). PES's own values.
#pragma once

namespace pes::press_gate {

struct Numbers {
  float ball_high = 1.5f;       // metres
  int asked = 0x0D;             // handed to 0x140A63950 (OPEN)
  int many = 3;                 // the team block's +0xB8A4 from this on (OPEN)
  int always_kind = 5;          // the caller's fifth argument (OPEN)
  float facing_off = 60;        // degrees off our attack
};

}  // namespace pes::press_gate
