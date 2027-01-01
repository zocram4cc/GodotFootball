// PES 0x140A53F90 (think asks it before the keeper's throw; INF name): the man the last such event points to is not set apart by his
// team, and the man asked about is he (or nobody is asked about): then the ball's byte +0x2917 answers.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_may_throw {

template <class Ask>
uint8_t MayThrow(Ask& ask) {
  if (!ask.FindsTheEvent()) return 0;
  const uint32_t pointed = ask.PointedMan();
  if (pointed > uint32_t(kNumbers.last_man)) return 0;
  if (ask.IsSetApart(pointed)) return 0;
  const uint32_t asked = ask.AskedAbout();
  if (asked <= uint32_t(kNumbers.last_man) && asked != pointed) return 0;
  return ask.BallsByte();
}

}  // namespace pes::keeper_may_throw
