// 0x1405B8C50 as PES calls it: (the record) -> the record.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "empty.hpp"

void pes_fn_14159EFF8(PesState& s);

namespace {

using pes::CallFromPesFrame;
using pes::At;
enum { RAX = 0, RCX = 1 };
// The element's constructor and destructor the array builder is handed.
constexpr uint64_t kElementBuild = 0x141587AA0, kElementEnd = 0x141794410;

class Ask final : public pes::emptied_record::Asks {
 public:
  Ask(PesState& s, uint64_t self) : s_(s), self_(self) {}
  void Zero(uint64_t at, int bytes) override { std::memset(&At<uint8_t>(self_ + at), 0, bytes); }
  void BuildArray(uint64_t at) override { CallFromPesFrame(s_, pes_fn_14159EFF8, self_ + at, 4, 2, kElementBuild, kElementEnd); }

 private:
  PesState& s_;
  const uint64_t self_;
};

void Build(PesState& s) {
  const pes::StackRoom room(s, 0x48);
  const uint64_t self = s.gpr[RCX];
  Ask ask(s, self);
  const pes::emptied_record::Numbers numbers;
  pes::emptied_record::Empty(ask, numbers);
  s.gpr[RAX] = self;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B8C50, Build, 8, {s.gpr[RCX] + 0x10, 0xA4})
