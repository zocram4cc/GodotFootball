// The five short ones where PES asks them.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "lists.hpp"

#define PES_FUNCTIONS(X) X(14063DC10) X(140A489D0) X(140A3AF90) X(141B59E20) X(141E53540)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::lane_style_lists;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kStylesWord = 0x54, kSortedCount = 4, kSortedEntries = 8, kEntryBytes = 8;
constexpr uint64_t kOrderOne = 0x142132000, kOrderTwo = 0x14063EA50;

// (two of PES's, from, the bearing, length, angle, width, a flag, frames, a byte, a man) -> the lane is blocked
void AskALane(PesState& s) {
  const uint64_t sp = s.gpr[RSP];
  Lane lane{};
  lane.from = At<Vec3>(s.gpr[R8]);
  lane.bearing = At<float>(s.gpr[R9]);
  lane.length = At<float>(sp + 0x28), lane.angle = At<float>(sp + 0x30), lane.width = At<float>(sp + 0x38);
  const uint8_t flag = At<uint8_t>(sp + 0x40), byte = At<uint8_t>(sp + 0x50);
  const uint32_t frames = At<uint32_t>(sp + 0x48), man = At<uint32_t>(sp + 0x58);
  const pes::StackRoom room(s, 0x68);
  s.gpr[RAX] = Call<bool>(s, pes_fn_14063DC10, s.gpr[RCX], s.gpr[RDX], AddressOf(lane), flag, frames, byte, man);
}

// (unused, the man, a bit) -> he has that COM playing style
void HasComStyle(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const uint32_t player = uint32_t(s.gpr[RDX]), bit = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = 0;
  if (player >= 22) return;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A489D0, Main(), uint32_t(player >= 11));
  const uint64_t man = Call<uint64_t>(s, pes_fn_140A3AF90, team, player);
  const uint64_t record = Call<uint64_t>(s, pes_fn_141B59E20, man);
  s.gpr[RAX] = (At<uint32_t>(record + kStylesWord) >> (bit & 31)) & 1;
}

// (the list, the entry) -> added
void AddToList(PesState& s) { s.gpr[RAX] = Add(*reinterpret_cast<List*>(s.gpr[RCX]), reinterpret_cast<const void*>(s.gpr[RDX])); }

// (a list with its count at +4): sorted by PES's sort, by one of two orders
void Sort(PesState& s, uint64_t order) {
  const uint64_t list = s.gpr[RCX];
  pes::StackRoom(s, 0).JumpTo(pes_fn_141E53540, list + kSortedEntries, uint64_t{At<uint32_t>(list + kSortedCount)}, kEntryBytes, order);  // PES leaves by a jump
}
void SortByOne(PesState& s) { Sort(s, kOrderOne); }
void SortByTwo(PesState& s) { Sort(s, kOrderTwo); }

}  // namespace

PES_REPLACE_ANSWERS(14063DE20, AskALane, 1)
PES_REPLACE_ANSWERS(14063E830, HasComStyle, 1)
PES_REPLACE_ANSWERS(14063E9D0, AddToList, 1, {s.gpr[RCX], sizeof(List)})
PES_REPLACE(14063E9F0, SortByOne, {s.gpr[RCX] + kSortedEntries, At<uint32_t>(s.gpr[RCX] + kSortedCount) * kEntryBytes})
PES_REPLACE(14063EA10, SortByTwo, {s.gpr[RCX] + kSortedEntries, At<uint32_t>(s.gpr[RCX] + kSortedCount) * kEntryBytes})
