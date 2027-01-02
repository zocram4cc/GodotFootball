// Between PES's match and copy.hpp (0x140535190).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "copy.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A428C0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kStateTakesPart = 0x1748;
constexpr uint64_t kAskSide = 0x10, kTeamNoted = 0x889C;

class Marks {
 public:
  Marks(PesState& s, uint32_t side, uint64_t table) : s_(s), side_(side), table_(table) {}

  void LooksUpTheTeam() {
    state_ = At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersMatch);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side_);
  }
  bool IsInPlay(uint32_t man) const { return At<uint8_t>(state_ + kStateTakesPart + man) != 0; }
  uint32_t NotedFor(int k) const { return At<uint32_t>(team_ + kTeamNoted + k * 4); }
  void Writes(int place, uint32_t man) { CallFromPesFrame(s_, pes_fn_140A428C0, table_, uint32_t(place), man); }

 private:
  PesState& s_;
  const uint32_t side_;
  const uint64_t table_;
  uint64_t state_ = 0, team_ = 0;
};

// (the asker: its side at +0x10, the table written)
void WriteTheMarksOut(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t side = At<uint32_t>(s.gpr[RCX] + kAskSide);
  Marks marks(s, side, s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  pes::mark_copy::WriteOut(marks, int32_t(side));
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140535190, WriteTheMarksOut)
