// Every number of 0x140587A60: can the keeper take the ball in the box before their first man.
#pragma once

namespace pes::keeper_takes_it {

struct Numbers {
  float since_event_s = 0.4f;    // more than this since the last ball event...
  float soon_divisor = 3.f;      // ...and their first man within a second / this: only one motion will do
  int only_motion = 1511;
  int holder_divisor = 6;        // he must not strike within a second / this of now
  int asked_motion = 60;         // to 0x1406B4580
  int barred_answer = 2;         // of the answer's word at +0x1C
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::keeper_takes_it
