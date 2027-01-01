// A gate the press asks (0x140632780, by 0x140634470). No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::press_gate {

class Match {
 public:
  virtual float BallHeight() = 0;
  virtual uint32_t TeamsManForTheBall() = 0;        // the team block's +0x78 (OPEN)
  virtual bool TeamSaysYes() = 0;                   // +0xA53C (OPEN)
  virtual bool AskedOfTheSide(int what) = 0;        // 0x140A63950 for nobody
  virtual int TeamsCount() = 0;                     // +0xB8A4 (OPEN)
  virtual bool AnotherTest(uint32_t player) = 0;    // 0x140632C70 (OPEN)
  virtual float OffOurAttack(uint32_t player) = 0;  // 0x140481B00: his facing against our attack, degrees
};

bool Passes(Match& m, uint32_t player, int kind, const Numbers& n);

}  // namespace pes::press_gate
