// 0x140631B60: when a man gets a new one of two partners, he counts down before it takes: the lower PES's figure between the two
// (0x140A62140, OPEN what it measures), the longer.
#pragma once
#include <cstdint>

namespace pes::partner_wait {

struct Numbers {
  float full_up_to = 10.0f;  // the figure: the whole wait up to here,
  float none_from = 50.0f;   // none from here
};

inline constexpr Numbers kPes{};
inline constexpr uint32_t kNobody = 255;

struct Asked {
  uint32_t man;  // his number in the team
  uint32_t unknown_4[4];
  uint32_t partner[2];
};

struct Memory {
  uint32_t partner[2];
  uint32_t man;
  uint32_t wait[2];
};

inline float Share(const Numbers& n, float figure) {
  if (!(n.full_up_to < figure)) return 1.0f;
  return figure < n.none_from ? (figure - n.none_from) / (n.full_up_to - n.none_from) : 0.0f;
}

// figure(partner) -> PES's figure between him and the man; `longest` in ticks.
template <class Figure>
void Count(const Numbers& n, const Asked& asked, Memory& memory, Figure figure, const float& longest) {
  for (int k = 0; k < 2; ++k) {
    if (asked.man != memory.man) {
      memory.partner[k] = kNobody;
      memory.wait[k] = 0;
    }
    const uint32_t partner = asked.partner[k];
    if (memory.partner[k] != partner && partner != kNobody) {
      const float share = Share(n, float(figure(partner)));
      memory.wait[k] = uint8_t(uint64_t(share * longest));
    } else if (memory.wait[k] != 0) {
      --memory.wait[k];
    }
    memory.partner[k] = partner;
  }
  memory.man = asked.man;
}

}  // namespace pes::partner_wait
