// 0x1405BC000 as PES calls it: (point out, lengths at +0x28 and +0x2C, what the heading is read from, frame of reference: a point, then +0x14).
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "offset.hpp"

#define PES_FUNCTIONS(X) X(1404BEF30) X(140A92C80) X(140591A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
namespace offset_of = pes::offset_by_heading;
enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

class Ask final : public offset_of::Asks {
 public:
  Ask(PesState& s, uint64_t source, uint64_t frame) : s_(s), source_(source), frame_(frame) {}
  float Heading_deg() override {
    float out[4] = {};
    CallFromPesFrame(s_, pes_fn_1404BEF30, source_, AddressOf(out), frame_ + 0x14);
    return out[0];
  }
  float Part(float angle, float length) override { return CallFromPesFrame<float>(s_, pes_fn_140A92C80, angle, length); }
  void Adjust(offset_of::Point& offset) override { CallFromPesFrame(s_, pes_fn_140591A10, AddressOf(offset), frame_ + 0x14); }

 private:
  PesState& s_;
  const uint64_t source_, frame_;
};

void OffsetPoint(PesState& s) {
  const pes::StackRoom room(s, 0x38);
  const uint64_t out = s.gpr[RCX], lengths = s.gpr[RDX], frame = s.gpr[R9];
  Ask ask(s, s.gpr[R8], frame);
  const offset_of::Numbers numbers;
  At<offset_of::Point>(out) = offset_of::PlaceOffset(ask, At<float>(lengths + 0x28), At<float>(lengths + 0x2C), At<offset_of::Point>(frame), numbers);
}

}  // namespace

PES_REPLACE(1405BC000, OffsetPoint, {s.gpr[RCX], 12})
