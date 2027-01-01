// The place of number `which` (0x140A6A660, asked by 0x1409269C0), from a record PES fetches by name. UNPROVEN.
// The record is held in an object on PES's stack, so the locals here stand where PES's do.
#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../translated/pes_dispatch.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(141B55730) X(141B55850) X(140A6B1F0) X(140A6A200)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAsker = 0x142608810, kAskerEnded = 0x1426087D0;  // the two tables of the asking object
constexpr uint64_t kEmpty = 0x142543E35;
constexpr uint64_t kOnFound = 0x140421F40, kOnThree = 0x140A59700, kOnTwo = 0x14048B6A0, kOnOne = 0x141863350;  // handed to 0x141B55730

uint64_t Length(uint64_t text) {
  uint64_t n = 0;
  while (At<uint8_t>(text + n) != 0) ++n;
  return n;
}

bool Place(PesState& s, uint64_t frame, uint64_t teams, uint64_t out, int32_t which) {
  const pes::stoppage_place::Numbers n;
  const uint64_t asker = frame + 0x1F, ready = frame + 0x27, record = frame + 0x2F, place = frame + 0x37;
  const uint64_t name_of_one = frame - 1, name_of_two = frame + 0xF;
  At<uint8_t>(ready) = 0;
  At<uint64_t>(record) = 0;
  At<uint64_t>(place) = 0;
  At<uint64_t>(frame + 0x3F) = 0;
  At<uint64_t>(frame - 9) = uint64_t(-2);
  At<uint64_t>(asker) = kAsker;
  const uint64_t one = pes::CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(kAsker + 0x10)).fn, asker);
  const uint64_t two = pes::CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(asker) + 8)).fn, asker);
  if (At<uint8_t>(ready) == 0) {
    At<uint64_t>(name_of_one) = one ? one : kEmpty;
    At<uint64_t>(name_of_one + 8) = one ? Length(one) : 0;
    At<uint64_t>(name_of_two) = two ? two : kEmpty;
    At<uint64_t>(name_of_two + 8) = two ? Length(two) : 0;
    pes::CallFromPesFrame(s, pes_fn_141B55730, name_of_two, name_of_one, record, kOnFound, uint32_t(1), kOnThree, kOnTwo, kOnOne);
  }
  At<uint8_t>(ready) = 1;
  uint64_t held = At<uint64_t>(record);
  uint64_t values = At<uint64_t>(place);
  if (values == 0) {
    values = At<uint64_t>(held + 0x10) + 4;
    At<uint64_t>(place) = values;
  }
  bool found = false;
  if (values != 0) {
    const auto clear = [&] {
      At<uint64_t>(out) = 0;
      At<uint32_t>(out + 8) = 0;
    };
    if (which == 22) {
      clear();
      At<float>(out) = (At<float>(values + 0x18) + n.beyond_x_m) * -1.0f;
      At<float>(out + 8) = At<float>(values + 0x1C) - n.short_z_m;
    } else if (which == 23) {
      clear();
      At<uint32_t>(out) = At<uint32_t>(values) ^ 0x80000000u;
      At<uint32_t>(out + 8) = At<uint32_t>(values + 0x14) ^ 0x80000000u;
    } else if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6B1F0, teams, which)) {
      clear();
      At<float>(out) = n.inset_m - At<float>(values);
      At<float>(out + 8) = -(At<float>(values + 0x1C) + n.inset_m);
    } else if (which != 0 && which != 11 && which != pes::CallFromPesFrame<int32_t>(s, pes_fn_140A6A200, teams)) {
      At<uint64_t>(out) = 0;
      const float half = At<float>(values + 0x44);
      At<float>(out + 8) = (half + half) * float(which) / n.row_places - half;
    }
    held = At<uint64_t>(record);
    found = true;
    At<uint64_t>(place) = 0;
  }
  At<uint64_t>(asker) = kAskerEnded;
  if (At<uint8_t>(ready) != 0 && held != 0) {
    pes::CallFromPesFrame(s, pes_fn_141B55850, record, held, 0);
    held = 0;
    At<uint64_t>(record) = 0;
  }
  At<uint8_t>(ready) = 0;
  if (held != 0) pes::CallFromPesFrame(s, pes_fn_141B55850, record, held, 0);
  return found;
}

// (teams, out, which) -> whether the record was there
void StoppagePlace(PesState& s) {
  constexpr uint64_t kBelow = 0xA8, kFrameBelow = 0x5F;  // three registers and 0x90 bytes; PES's rbp
  const uint64_t teams = s.gpr[RCX], out = s.gpr[RDX];
  const int32_t which = int32_t(s.gpr[R8]);
  const uint64_t frame = s.gpr[RSP] - kFrameBelow;
  s.gpr[RSP] -= kBelow;
  const bool found = Place(s, frame, teams, out, which);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6A660, StoppagePlace, 1, {s.gpr[RDX], 12})
