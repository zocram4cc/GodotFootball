// 0x1406E7A60 as PES calls it: (the object) -> float.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "forward.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::Main;
namespace side = pes::side_forward;
enum { RCX = 1 };
constexpr uint64_t kPart = 0xAB8, kTeamForward = 0x254;

class Ask final : public side::Asks {
 public:
  Ask(PesState& s, uint64_t self) : s_(s), part_(self + kPart) {}
  int Man() override { return Method(8); }
  void FirstMethod() override { Method(0); }
  const signed char* ForwardOfTeam(int number) override {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), number);
    return team ? &At<signed char>(team + kTeamForward) : nullptr;
  }

 private:
  int Method(uint64_t slot) { return CallFromPesFrame<int>(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(part_) + slot)).fn, part_); }

  PesState& s_;
  const uint64_t part_;
};

void ForwardOfSide(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  Ask ask(s, s.gpr[RCX]);
  const side::Numbers numbers;
  s.set_x_f32(0, side::Forward(ask, numbers));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1406E7A60, ForwardOfSide)
