// Between PES's match and near.hpp (0x14052F370).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "near.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kAskerSide = 0x10, kTeamLatestKinds = 0xA2A0;
constexpr uint64_t kStatePlay = 0x116C, kStateRestart = 0x1554, kStateSpotX = 0x155C, kStateSpotZ = 0x1564;
constexpr uint64_t kMotionX = 0x55C, kMotionZ = 0x564;

class Man {
 public:
  Man(PesState& s, uint64_t asker) : s_(s), asker_(asker), state_(At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersMatch)) {}

  uint32_t Play() const { return At<uint32_t>(state_ + kStatePlay); }
  uint32_t Restart() const { return At<uint32_t>(state_ + kStateRestart); }
  uint32_t TheirNewestKind(int place) {
    const uint32_t side = At<uint32_t>(asker_ + kAskerSide) == 0 ? 1 : 0;
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side);
    return At<uint32_t>(team + kTeamLatestKinds + place * 4);
  }
  void LooksAtHim(int man) { motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kPlayers), uint32_t(man)); }
  float HisX() const { return At<float>(motion_ + kMotionX); }
  float HisZ() const { return At<float>(motion_ + kMotionZ); }
  float SpotX() const { return At<float>(state_ + kStateSpotX); }
  float SpotZ() const { return At<float>(state_ + kStateSpotZ); }

 private:
  PesState& s_;
  const uint64_t asker_, state_;
  uint64_t motion_ = 0;
};

// (the asker: its side at +0x10, the man) -> yes or no
void IsHeInOnTheRestart(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX]);
  const int man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const bool in = pes::near_restart::IsInOnIt(he, man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = in;
}

}  // namespace

PES_REPLACE_ANSWERS(14052F370, IsHeInOnTheRestart, 1)
