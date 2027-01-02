// 0x140588B60: may the goalkeeper still block late (0x140588CA0)? Looked at once a frame; asked again in the same frame, he gets the same answer,
// place and the three words about it. (rcx frames until, rdx his memory, r8 passed on, r9 place, then three bytes handed back and a byte passed on.)
// UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140588CA0(PesState& s);

namespace {

using pes::At;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMainMatch = 0x270, kMatchFrame = 0x1198;
// What his memory keeps of the answer.
constexpr uint64_t kAskedFrame = 0x133C, kKeptFrames = 0x1340, kKeptAnswer = 0x1344, kKeptPlace = 0x1348, kKeptHow = 0x1354, kKeptEnd = 0x1357;
constexpr uint64_t kStack = 0x58;

void BlockLate(PesState& s) {
  const uint64_t frames = s.gpr[RCX], memory = s.gpr[RDX], man = s.gpr[R8], place = s.gpr[R9], entry = s.gpr[RSP];
  const uint64_t how[3] = {At<uint64_t>(entry + 0x28), At<uint64_t>(entry + 0x30), At<uint64_t>(entry + 0x38)};
  const uint8_t unsure = At<uint8_t>(entry + 0x40);
  s.gpr[RSP] = entry - kStack;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(memory + kAskedFrame) != At<int32_t>(match + kMatchFrame)) {
    const bool answer = pes::CallFromPesFrame<bool>(s, pes_fn_140588CA0, frames, man, place, how[0], how[1], how[2], unsure);
    At<uint8_t>(memory + kKeptAnswer) = answer;
    At<int32_t>(memory + kAskedFrame) = At<int32_t>(match + kMatchFrame);
    At<int32_t>(memory + kKeptFrames) = At<int32_t>(frames);
    At<Vec3>(memory + kKeptPlace) = At<Vec3>(place);
    for (int k = 0; k < 3; ++k) At<uint8_t>(memory + kKeptHow + k) = At<uint8_t>(how[k]);
  }
  At<int32_t>(frames) = At<int32_t>(memory + kKeptFrames);
  At<Vec3>(place) = At<Vec3>(memory + kKeptPlace);
  for (int k = 0; k < 3; ++k) At<uint8_t>(how[k]) = At<uint8_t>(memory + kKeptHow + k);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = At<uint8_t>(memory + kKeptAnswer);
}

}  // namespace

PES_REPLACE_ANSWERS(140588B60, BlockLate, 1, {s.gpr[RDX] + kAskedFrame, kKeptEnd - kAskedFrame}, {s.gpr[RCX], 4}, {s.gpr[R9], 12}, {At<uint64_t>(s.gpr[RSP] + 0x28), 1},
                    {At<uint64_t>(s.gpr[RSP] + 0x30), 1}, {At<uint64_t>(s.gpr[RSP] + 0x38), 1})
