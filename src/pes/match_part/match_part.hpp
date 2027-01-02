// Which part of its half a minute of the match lies in (INF: the number from 0x140A74E60 is the minute).
#pragma once

namespace pes::match_part {

// 0 to 45: 0; to 75: 1; to 90: 2; in extra time, to 105: 1, later: 2.
inline int PartOfTheMinute(int minute) {
  if (minute <= 45) return 0;
  if (minute <= 75) return 1;
  if (minute <= 90) return 2;
  return minute > 105 ? 2 : 1;
}

}  // namespace pes::match_part
