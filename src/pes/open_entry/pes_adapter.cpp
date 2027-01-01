// The question in PES's memory: stands for the translated 0x140A63360.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "open_entry.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A489F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::open_entry;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kTeams = 0x18, kEntryKinds = 0x25CF8, kEntryTakers = 0x25D38, kPlaying = 0x1748, kPlaceFlags = 0x8C2A;
constexpr uint64_t kSideValue = 0x8CE8, kRoles = 0x8D28, kRecordValue = 0x12B8, kFieldLine = 0x1C, kFrame = 8 + 48;

class Reader {
 public:
  Reader(PesState& s, uint64_t owner) : s_(s), teams_(At<uint64_t>(owner + kTeams)) {}
  int EntryKind(int side, int k) const { return At<int32_t>(teams_ + kEntryKinds + 4 * (side * 4 + k)); }
  uint32_t EntryTaker(int side, int k) const { return At<uint32_t>(teams_ + kEntryTakers + 4 * (side * 4 + k)); }
  void LookUpTheSide(int side) { side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), side); }
  bool Playing(int man) const { return At<uint8_t>(At<uint64_t>(carrier::Main() + carrier::kMainMatch) + man + kPlaying) != 0; }
  bool PlaceFlag(int place) const { return At<uint8_t>(side_ + place + kPlaceFlags) != 0; }
  int SideValue() const { return At<uint16_t>(side_ + kSideValue); }
  int Role(int place) const { return At<uint16_t>(side_ + kRoles + 2 * place); }
  float HisValue(int man) {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, carrier::Main(), man) + kRecordValue);
  }
  float FieldLine() const { return carrier::FieldAt(kFieldLine); }

 private:
  PesState& s_;
  uint64_t teams_, side_ = 0;
};

// (what holds the teams, a man, whether only his place counts)
void AskHowHeCounts(PesState& s) {
  const uint64_t owner = s.gpr[RCX], entry = s.gpr[RSP];
  const int man = int(uint32_t(s.gpr[RDX]));
  const bool only_by_place = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrame;
  Reader he(s, owner);
  const int counts = HowHeCountsForTheOpenEntry(he, Numbers{}, man, only_by_place);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint64_t(counts);
}

}  // namespace

PES_REPLACE_ANSWERS(140A63360, AskHowHeCounts, 1, {s.gpr[RCX], 1})
