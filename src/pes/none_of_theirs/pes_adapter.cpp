// 0x14063DC10 as PES calls it: (context, man, a, b, and on the stack c, d, e), all handed on to 0x14063CD90 with the other side's number.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "none.hpp"

void pes_fn_14063CD90(PesState& s);

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
namespace none = pes::none_of_theirs;
enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

class Search final : public none::Search {
 public:
  explicit Search(PesState& s)
      : s_(s),
        ctx_(s.gpr[RCX]),
        a_(s.gpr[R8]),
        man_(int(uint32_t(s.gpr[RDX]))),
        b_(uint8_t(s.gpr[R9])),
        c_(At<uint32_t>(s.gpr[RSP] + 0x28)),
        d_(At<uint8_t>(s.gpr[RSP] + 0x30)),
        e_(At<uint32_t>(s.gpr[RSP] + 0x38)) {}

  void Fill(none::List& list) override {
    const int side = man_ >= 11 && man_ < 22;
    const int other = uint32_t(side) < 2 ? side ^ 1 : 0;
    CallFromPesFrame(s_, pes_fn_14063CD90, AddressOf(list), ctx_, man_, other, a_, b_, c_, d_, e_);
  }

 private:
  PesState& s_;
  const uint64_t ctx_, a_;
  const int man_;
  const uint8_t b_;
  const uint32_t c_;
  const uint8_t d_;
  const uint32_t e_;
};

void NoneOfTheirs(PesState& s) {
  Search search(s);  // reads the arguments on the stack
  const pes::StackRoom room(s, 0xd8);
  const none::Numbers numbers;
  s.gpr[RAX] = none::FindsNone(search, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(14063DC10, NoneOfTheirs, 1)
