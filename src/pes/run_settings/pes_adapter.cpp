// Between PES's match and choose.hpp (0x140612660).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "choose.hpp"

void pes_fn_141E5D4C0(PesState& s);
void pes_fn_1405C0F00(PesState& s);
void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8;
constexpr uint64_t kAskerMatch = 0x00, kAskerTeam = 0x08, kAskerSettings = 0x10, kAskerSide = 0x18, kMatchAnalysis = 0x18;
constexpr uint64_t kTeamState = 0xA508, kTeamSwitch = 0xB6E0, kTeamDirection = 0x254, kAnalysisAim = 0x2482C;
constexpr uint64_t kAnswerBytes = 0x1E;

// One number of the answer: where it goes, its two columns in the record and its size.
struct Entry {
  uint8_t to, careful, bold, bytes;
};
constexpr Entry kEntries[] = {{0x00, 0x34, 0x38, 4}, {0x04, 0xCC, 0xD0, 4}, {0x08, 0x4C, 0x50, 4}, {0x0C, 0x10, 0x14, 4},
                              {0x10, 0xAC, 0xB0, 1}, {0x11, 0x2C, 0x30, 1}, {0x14, 0x8C, 0x98, 4}, {0x18, 0x24, 0x28, 4},
                              {0x1C, 0x5C, 0x60, 1}, {0x1D, 0xE0, 0xE4, 1}};

class Asker {
 public:
  Asker(PesState& s, uint64_t asker, uint32_t man) : s_(s), asker_(asker), man_(man) {}

  uint32_t TeamState() const { return At<uint32_t>(At<uint64_t>(asker_ + kAskerTeam) + kTeamState); }
  bool HasInstruction(uint32_t instruction) {
    return CallFromPesFrame<bool>(s_, pes_fn_1405C0F00, At<uint64_t>(asker_ + kAskerMatch), man_, instruction);
  }
  bool TeamSwitch() {
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), At<uint32_t>(asker_ + kAskerSide));
    return At<uint8_t>(team_ + kTeamSwitch) != 0;
  }
  float AimForward() const {
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(asker_ + kAskerMatch) + kMatchAnalysis);
    return float(At<int8_t>(team_ + kTeamDirection)) * At<float>(analysis + kAnalysisAim);
  }

 private:
  PesState& s_;
  const uint64_t asker_;
  const uint32_t man_;
  uint64_t team_ = 0;
};

// (where to answer, the asker, the man)
void ChooseTheColumn(PesState& s) {
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX], asker = s.gpr[RDX];
  Asker he(s, asker, uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  const pes::run_settings::Numbers n;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(asker + kAskerSettings), n.record);
  const bool bold = pes::run_settings::IsBold(he, n);
  s.gpr[RSP] = entry;
  uint64_t last = 0;
  for (const Entry& e : kEntries) {
    const uint64_t from = record + (bold ? e.bold : e.careful);
    if (e.bytes == 4) At<uint32_t>(out + e.to) = At<uint32_t>(from);
    else At<uint8_t>(out + e.to) = At<uint8_t>(from);
    last = At<uint8_t>(from);
  }
  s.gpr[RAX] = last;
}

}  // namespace

PES_REPLACE(140612660, ChooseTheColumn, {s.gpr[RCX], kAnswerBytes})
