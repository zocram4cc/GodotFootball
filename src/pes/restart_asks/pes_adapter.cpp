// Does this man answer to the restart now (0x140A3A690, asked by 0x140A39A80). It only answers. UNPROVEN.
#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A48A10) X(141E53520) X(140A3A500)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kMain = 0x1436F3DC8;

// PES's sign: nought counts as above
float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

bool Answers(PesState& s, uint64_t asker) {
  const pes::restart_asks::Numbers n;
  const auto man = [&] { return At<uint32_t>(asker + 4); };
  const uint64_t game = At<uint64_t>(At<uint64_t>(kMain) + 0x270);
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMain), man());
  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), man());
  const int state = At<int8_t>(record + 1);
  if (state == n.never_state) return false;
  const auto first = [&] { return pes::CallFromPesFrame<int32_t>(s, pes_fn_141E53520, man()); };
  const auto asked = [&](bool flag) { return pes::CallFromPesFrame<bool>(s, pes_fn_140A3A500, asker, uint8_t(flag)); };

  if (state == n.waiting_state) return first() == 0 && At<int32_t>(game + 0x116C) == 3 && At<uint8_t>(game + 0x11B2) != 0;

  const int32_t mode = At<int32_t>(game + 0x116C);
  if (mode == 1) {
    if (first() == 0) return At<uint32_t>(game + 0x154C) > 0;
    if (At<uint32_t>(game + 0x1548) > 0 || At<int32_t>(game + 0x154C) != 0) return asked(At<int32_t>(game + 0x1544) == 1);
    return false;
  }
  if (mode != 2) return false;
  if (first() == 0) return true;
  const int32_t stage = At<int32_t>(game + 0x1574);
  if (stage == 4) {
    const int32_t sort = At<int32_t>(game + 0x1554);
    if (sort == 2) return Sign(At<float>(game + 0x1564)) == Sign(At<float>(body + 0x564));
    if (sort == 3 || sort == 4) return Sign(At<float>(game + 0x155C)) == Sign(At<float>(body + 0x55C));
    return false;
  }
  if (stage == 5) return asked(At<int32_t>(game + 0x1588) == 1);
  return false;
}

// (asker) -> whether he does
void RestartAnswers(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint64_t asker = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const bool answers = Answers(s, asker);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answers;
}

}  // namespace

PES_REPLACE_ANSWERS(140A3A690, RestartAnswers, 1)
