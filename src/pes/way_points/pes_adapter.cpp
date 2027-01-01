// 0x140597E90 as PES calls it: (list, metres, point, index of the next way point). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "step.hpp"

#define PES_FUNCTIONS(X) X(140A6E6B0) X(140A76210) X(140A92D40) X(140A8F7C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::shape::AddressOf;
namespace way = pes::way_points;
enum { RCX = 1, R8 = 8, R9 = 9 };

class Ask final : public way::Asks {
 public:
  Ask(PesState& s, uint64_t list) : s_(s), list_(list) {}
  uint8_t Count() override { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A6E6B0, list_); }
  const way::Point& At(uint8_t index) override { return pes::At<way::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76210, list_, index)); }
  float BearingTo_deg(const way::Point& from, const way::Point& to) override {
    if (to.z == from.z && to.x == from.x) return 0.0f;
    float turn = CallFromPesFrame<float>(s_, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > turn) turn += 6.2831854820251465f;
    turn *= 57.2957763671875f;
    if (!(0.0f <= turn)) return turn + 360.0f;
    return turn >= 360.0f ? turn - 360.0f : turn;
  }
  void Move(way::Point& point, float bearing, float metres) override {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(bearing), metres);
  }

 private:
  PesState& s_;
  const uint64_t list_;
};

void StepAlong(PesState& s) {
  const pes::StackRoom room(s, 0x48);
  const uint64_t list = s.gpr[RCX], point = s.gpr[R8], next = s.gpr[R9];
  const float metres = s.x_f32(1);
  Ask ask(s, list);
  const way::Numbers numbers;
  way::Step(ask, pes::At<way::Point>(point), pes::At<uint8_t>(next), metres, numbers);
}

}  // namespace

PES_REPLACE(140597E90, StepAlong, {s.gpr[R8], 12}, {s.gpr[R9], 1})
