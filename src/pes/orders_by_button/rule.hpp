// What a person asks of one of his men by a button (0x14092F390): noted, kept a while, then taken back.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::orders_by_button {

struct Order {
  uint8_t unknown_00[4];
  uint8_t given, unknown_05[3];
  int32_t which;
  uint32_t bits, frame;
};
static_assert(sizeof(Order) == 0x14);

// `He` answers about the man, his team and the pad.
template <class He>
void Note(He& he, const Numbers& n, Order& order) {
  he.Look();
  const uint32_t lasts = uint32_t(uint64_t(int64_t(he.FramesASecond() * n.lasts_s + 0.5f)));
  const bool old = lasts <= he.Frame() - order.frame;
  const bool over = he.SceneSaysOver() || old;
  if (!he.TeamFlag() || over) he.TakeBack();

  const int pad = he.PadShows();  // -1: nothing
  if (pad <= 0) return;
  for (const auto& says : n.says) {
    if (pad != says[0]) continue;
    order.given = 1;
    order.which = says[1];
    if (pad == n.with_flag && he.SecondReading() == n.flag_when) order.bits |= 1u;
    order.frame = he.Frame();
  }
}

}  // namespace pes::orders_by_button
