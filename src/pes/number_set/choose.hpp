// 0x14059BA60's nine numbers for a man: two sets lie side by side in one record of PES's settings (record 195), one keen, one usual.
#pragma once
#include <cstdint>

namespace pes::number_set {

inline constexpr int kNumbersInASet = 9;

// Where each of the nine lies in the record, in the order they are handed out. What each is for: OPEN.
inline constexpr uint32_t kKeen[kNumbersInASet] = {0xDC, 0x68, 0x80, 0x70, 0xC8, 0x88, 0xB8, 0xA8, 0x58};
inline constexpr uint32_t kUsual[kNumbersInASet] = {0xD8, 0x64, 0x7C, 0x6C, 0xBC, 0x84, 0xB4, 0x9C, 0x54};

class Match {
 public:
  virtual bool TeamSetToTwo(int side) = 0;        // team +0xA508 is 2, OPEN
  virtual bool ManHasThirty(uint32_t man) = 0;    // 0x1405C0F00 with 30, OPEN
  virtual bool ManSaysSo(uint32_t man) = 0;       // 0x1405A0A70, OPEN
};

inline const uint32_t* ChooseSet(Match& match, uint32_t man) {
  const int side = man >= 11 && man < 22;
  return match.TeamSetToTwo(side) || match.ManHasThirty(man) || match.ManSaysSo(man) ? kKeen : kUsual;
}

}  // namespace pes::number_set
