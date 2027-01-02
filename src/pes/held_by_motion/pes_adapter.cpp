// Between PES's match and held.hpp: 0x140529D30, (his motion's record) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "held.hpp"

void pes_fn_140A6E050(PesState& s);
void pes_fn_141E532D0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x48, kKind = 0x01, kAt = 0x1A, kContact = 0x1C, kEnd = 0x22;

class Motion {
 public:
  Motion(PesState& s) : s_(s), record_(s.gpr[RCX]) {}
  int MotionKind() const { return At<int8_t>(record_ + kKind); }
  bool Strikes(int kind) { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A6E050, uint32_t(kind)) != 0; }
  uint16_t Frame() const { return At<uint16_t>(record_ + kAt); }
  uint16_t ContactFrame() const { return At<uint16_t>(record_ + kContact); }
  uint16_t EndFrame() const { return At<uint16_t>(record_ + kEnd); }
  float TicksPerSecondAsNumber() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }

 private:
  PesState& s_;
  const uint64_t record_;
};

void HeldByHisMotion(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Motion he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool held = pes::held_by_motion::IsHeldByHisMotion(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = held;
}

}  // namespace

PES_REPLACE_ANSWERS(140529D30, HeldByHisMotion, 1)
