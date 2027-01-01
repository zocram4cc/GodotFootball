// Ask PES about a man going straight to a place: on the bearing from him to it. Rules only; pes_adapter.cpp asks.
#pragma once

namespace pes::straight_to {

// `man.BearingToThePlace()` is in degrees, 0 where he stands on it.
template <typename Man>
auto GoingStraight(Man& man) {
  return man.AskOn(man.BearingToThePlace());
}

}  // namespace pes::straight_to
