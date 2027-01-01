// Which turns of 0x142110370 are handled.
#pragma once

namespace pes::slot_refresh {

// With both switches every turn; with the first alone the even ones; with the second alone the odd ones. Each is asked as often as PES asks it.
template <typename First, typename Second>
bool Handles(int turn, First&& first, Second&& second) {
  if (first() && second()) return true;
  if (first() && !(turn & 1)) return true;
  return second() && (turn & 1);
}

}  // namespace pes::slot_refresh
