// Between PES's match and ahead.hpp (0x140611AE0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "ahead.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A627E0(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_14043A020(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kAskedSide = 0x18, kTeamState = 0xA50C, kTeamHeading = 0x250;
constexpr uint64_t kMotionFacing = 0x554, kMotionZ = 0x564, kFieldBoxHalfWidth = 0x1C;

class Side {
 public:
  Side(PesState& s, uint64_t asker) : s_(s), asker_(asker) {}

  uint32_t TheirTeamState() {
    const uint32_t side = At<uint32_t>(asker_ + kAskedSide);
    return At<uint32_t>(Team(side == 0 ? 1u : 0u) + kTeamState);
  }
  uint32_t Holder() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, At<uint64_t>(asker_), 0u); }
  float TurnedFromOurHeading(uint32_t man) {
    const uint64_t motion = Motion(man);
    const uint64_t ours = Team(At<uint32_t>(asker_ + kAskedSide));
    return CallFromPesFrame<float>(s_, pes_fn_14043A020, At<float>(ours + kTeamHeading), motion + kMotionFacing);
  }
  float Z(uint32_t man) { return At<float>(Motion(man) + kMotionZ); }
  float BoxHalfWidth() const { return At<float>(At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersField) + kFieldBoxHalfWidth); }

 private:
  uint64_t Team(uint32_t side) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side); }
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kPlayers), man); }

  PesState& s_;
  const uint64_t asker_;
};

// (the asker: its match at +0, its side at +0x18) -> yes or no
void IsTheirHolderComingThrough(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const bool coming = pes::holder_ahead::TheirHolderComesThrough(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = coming;
}

}  // namespace

PES_REPLACE_ANSWERS(140611AE0, IsTheirHolderComingThrough, 1)
