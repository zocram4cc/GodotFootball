// The place in PES's memory: stands for the translated 0x140A597D0. PES gets the table by name through an object it builds on its stack.
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "spread_place.hpp"

void pes_fn_141B55730(PesState& s);
void pes_fn_141B55850(PesState& s);

namespace {

using namespace pes;
using namespace pes::spread_place;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kAsker = 0x142608810, kAskerDone = 0x1426087D0, kEmptyText = 0x142543E35;
constexpr uint64_t kMake = 0x140421F40, kStep = 0x140A59700, kDrop = 0x14048B6A0, kLast = 0x141863350;  // handed to PES's finder
constexpr uint64_t kFrame = 3 * 8 + 144, kBase = 0x5F;

struct Text {
  uint64_t bytes, length;
};

// (room for the place, which of the row); answers whether there was a table
void PlaceOfTheRow(PesState& s) {
  const uint64_t out = s.gpr[RCX], entry = s.gpr[RSP], bp = entry - kBase;
  const int which = int(uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const uint64_t asker = bp + 0x1F, handle = bp + 0x2F;
  At<uint8_t>(bp + 0x27) = 0;
  At<uint64_t>(handle) = At<uint64_t>(handle + 8) = At<uint64_t>(handle + 16) = 0;
  At<uint64_t>(asker) = kAsker;
  const auto ask = [&](uint64_t slot) {
    return CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(asker) + slot)).fn, asker);
  };
  const uint64_t first = ask(0x10), second = ask(8);
  const auto text = [](uint64_t bytes) {
    if (bytes == 0) return Text{kEmptyText, 0};
    return Text{bytes, std::strlen(reinterpret_cast<const char*>(bytes))};
  };
  At<Text>(bp - 1) = text(first);
  At<Text>(bp + 0xF) = text(second);
  CallFromPesFrame(s, pes_fn_141B55730, bp + 0xF, bp - 1, handle, kMake, 1, kStep, kDrop, kLast);
  At<uint8_t>(bp + 0x27) = 1;

  bool found = false;
  uint64_t table = At<uint64_t>(handle + 8);
  if (table == 0) table = At<uint64_t>(handle + 8) = At<uint64_t>(At<uint64_t>(handle) + 0x10) + 4;
  if (table != 0) {
    At<carrier::Vec3>(out) = PlaceInTheRow(Numbers{}, reinterpret_cast<const float*>(table), which);
    found = true;
    At<uint64_t>(handle + 8) = 0;
  }
  At<uint64_t>(asker) = kAskerDone;
  if (At<uint64_t>(handle) != 0) {
    CallFromPesFrame(s, pes_fn_141B55850, handle, At<uint64_t>(handle), 0);
    At<uint64_t>(handle) = 0;
  }
  At<uint8_t>(bp + 0x27) = 0;
  s.gpr[RSP] = entry;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140A597D0, PlaceOfTheRow, 1, {s.gpr[RCX], 12})
