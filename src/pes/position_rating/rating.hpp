// 0x140522970: how much at home a man is in a position (0 GK, 1 to 3 defence, 4 to 8 midfield, 9 to 12 attack), and on which other lines. The rule;
// what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

namespace pes::position_rating {

inline constexpr uint32_t kPositions = 13;

struct Rating {
  uint32_t man, unknown_04_from_8;  // see below: PES writes 255 over the first eight bytes, then these
  uint32_t unknown_08, level;
};

class Match {
 public:
  virtual float Level(uint32_t position) = 0;    // 0x1408C7580 of his record, OPEN
  virtual bool FullAt(uint32_t position) = 0;    // 0x1408CB190
  virtual bool PartAt(uint32_t position) = 0;    // 0x1408CB0E0
  virtual uint8_t Has8CAFA0(uint32_t position) = 0;  // 0x1408CAFA0, OPEN; kept as it comes
  virtual bool Flag26() = 0;                     // bit 26 of the record's +0x40, OPEN
  virtual int MatchKind1168() = 0;               // the match's +0x1168, OPEN

 protected:
  ~Match() = default;
};

// What is written into the caller's record; `lines` are +6 and +7 of it.
struct Answer {
  uint8_t& full;       // +4
  uint8_t& other;      // +5
  uint8_t& full_line;  // +6: 3 his own line ... , 4 a goalkeeper asked about as one
  uint8_t& part_line;  // +7
  uint8_t& late;       // +8
  float& level;        // +0xC
};

void Rate(Match& m, uint32_t position, const Answer& out);

}  // namespace pes::position_rating
