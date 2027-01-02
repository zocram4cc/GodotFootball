// 0x140661550, asked by 0x140664EE0: a veto on one kind of run.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// (object: the side at 0, a figure at +0x1C; unused; man): yes, but for a man of kind 38 running kind 7, only while the figure is under 50.
bool Answer(PesState& s, uint64_t object, uint32_t man) {
  const uint32_t number = man > 21 ? 0 : man % 11;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(object));
  if (int32_t(number) >= 11 || At<int32_t>(team + int64_t(int32_t(number)) * 4 + 0xA2A0) != 38) return true;
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(object));
  if (At<uint8_t>(again + (uint64_t(number) << 6) + 0x288) != 7) return true;
  return 50.0f > At<float>(object + 0x1C);
}

void Ask(PesState& s) {
  const uint64_t object = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x28;
  const bool yes = Answer(s, object, man);
  s.gpr[RSP] += 0x28;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140661550, Ask, 1)
