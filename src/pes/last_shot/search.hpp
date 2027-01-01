// 0x140A3E3B0: of eight records, newest first, the first that is a shot.
#pragma once
#include <cstdint>

namespace pes::last_shot {

inline constexpr int kRecords = 8;
inline constexpr int kShot = 5;  // the kind of a shot

// `Events`: KindOf(at), TickOf(at), Record(n). The address found, or 0. With `not_older`, only a shot from `since` on.
template <class Events>
uint64_t Find(Events& events, bool not_older, uint32_t since) {
  for (int n = 0; n < kRecords; ++n) {
    const uint64_t at = events.Record(n);
    if (events.KindOf(at) == kShot && (!not_older || events.TickOf(at) >= since)) return at;
  }
  return 0;
}

}  // namespace pes::last_shot
