// Counting how he came by the ball (0x14092BD60): with the ball now his, the latest event of the ball that is not of kind 7 or 13 tells; if the other side
// played it, kind 11 and kind 12 are each counted in his record.
#pragma once

namespace pes::support_place {

inline bool IsPassedOver(int kind) { return kind == 13 || kind == 7; }
inline constexpr int kCountedAt65C = 11, kCountedAt650 = 12, kEventsLookedAt = 250;

}  // namespace pes::support_place
