// Between PES's match and tests.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "tests.hpp"

#define PES_FUNCTIONS(X) X(140600620) X(1405FE670) X(140600440) X(140600BE0) X(1405FEAD0) X(1405FE700)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrame = 0x38;

class PesMatch final : public pes::kind_tests::Match {
 public:
  PesMatch(PesState& s, uint64_t self, uint8_t flag, uint64_t third, uint64_t fifth, uint64_t sixth)
      : s_(s), self_(self), flag_(flag), third_(third), fifth_(fifth), sixth_(sixth) {}

  bool Test(int kind) override {
    if (kind == 1) return CallFromPesFrame<bool>(s_, pes_fn_140600620, self_, flag_, fifth_, sixth_);
    if (kind == 2) return CallFromPesFrame<bool>(s_, pes_fn_1405FE670, self_, flag_, fifth_, sixth_);
    constexpr void (*kTests[])(PesState&) = {pes_fn_140600440, pes_fn_140600BE0, pes_fn_1405FEAD0, pes_fn_1405FE700};
    return CallFromPesFrame<bool>(s_, kTests[kind - 3], self_, flag_, third_, fifth_, sixth_);
  }
  float Value2F8() override { return At<float>(self_ + 0x2F8); }
  float Value2E4() override { return At<float>(self_ + 0x2E4); }

 private:
  PesState& s_;
  uint64_t self_;
  uint8_t flag_;
  uint64_t third_, fifth_, sixth_;
};

// (what is asked, kind, flag, third, fifth, sixth) -> al
void KindAllowed(PesState& s) {
  const uint64_t self = s.gpr[RCX], third = s.gpr[R9];
  const int kind = int32_t(s.gpr[RDX]);
  const uint8_t flag = uint8_t(s.gpr[R8]);
  const uint64_t fifth = s.rd(s.gpr[RSP] + 0x28, 8), sixth = s.rd(s.gpr[RSP] + 0x30, 8);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, self, flag, third, fifth, sixth);
  const bool allowed = pes::kind_tests::KindAllowed(match, kind);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = allowed;
}

}  // namespace

PES_REPLACE_ANSWERS(140600A80, KindAllowed, 1)
