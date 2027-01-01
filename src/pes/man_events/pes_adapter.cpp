// Between PES's match and since.hpp (0x140A4E120).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "since.hpp"

void pes_fn_141E532D0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A401C0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kStateFrame = 0x1198;
constexpr uint64_t kTeamLatestKinds = 0xA2A0, kTeamEvents = 41676, kEventsBytes = 52, kEventFrame = 0x08;

class Man {
 public:
  Man(PesState& s, int man) : s_(s), man_(man) {}

  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  void LooksUpHisTeam() {
    const uint32_t side = man_ >= 11 && man_ < 22 ? 1 : 0;
    place_ = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side);
    now_ = At<uint32_t>(At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersMatch) + kStateFrame);
  }
  // PES reads the newest kind from a list of its own.
  uint32_t Kind(int k) { return k == 0 ? At<uint32_t>(team_ + kTeamLatestKinds + place_ * 4) : At<uint32_t>(Event(k)); }
  uint32_t Frame(int k) { return At<uint32_t>(Event(k) + kEventFrame); }
  uint32_t Now() const { return now_; }

 private:
  uint64_t Event(int k) {
    return CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0, team_ + kTeamEvents + place_ * kEventsBytes, uint32_t(k));
  }

  PesState& s_;
  const int man_;
  int place_ = 0;
  uint64_t team_ = 0;
  uint32_t now_ = 0;
};

// (not read, his number, the kind) -> ticks
void TicksSinceHeDid(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, int16_t(s.gpr[RDX]));
  const uint32_t kind = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t ticks = pes::man_events::TicksSince(he, kind);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = ticks;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4E120, TicksSinceHeDid, 4)
