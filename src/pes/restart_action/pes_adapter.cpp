// Between PES's match and action.hpp (0x1409F5360).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "action.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A3C8F0) X(140A63F80) X(140A6E5E0) X(140A6E3F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kAskMan = 0x04, kAskMatch = 0x38;
constexpr uint64_t kStatePlay = 0x116C, kStateFirstMan = 0x11C8, kStateSecondMan = 0x11CC, kStateStep = 0x11D4, kStateRestart = 0x1554;

class Turn {
 public:
  Turn(PesState& s, uint64_t ask) : s_(s), ask_(ask) {}

  void LooksUp() {
    const uint64_t players = At<uint64_t>(kPlayers);
    state_ = At<uint64_t>(players + kPlayersMatch);
    clip_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, players, Man());
  }
  uint32_t Play() const { return At<uint32_t>(state_ + kStatePlay); }
  uint32_t Restart() const { return At<uint32_t>(state_ + kStateRestart); }
  uint32_t SetPieceStep() const { return At<uint32_t>(state_ + kStateStep); }
  bool IsFirstMan() const { return At<uint32_t>(state_ + kStateFirstMan) == Man(); }
  bool IsSecondMan() const { return At<uint32_t>(state_ + kStateSecondMan) == Man(); }
  bool IsTheTaker() { return CallFromPesFrame<bool>(s_, pes_fn_140A3C8F0, state_, Man()); }
  uint32_t ClipMotion() const { return At<uint8_t>(clip_ + 1); }
  uint32_t ClipWord() const { return At<uint32_t>(clip_); }
  bool IsTouchClip() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E5E0, Kind()); }
  bool IsOtherClip() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E3F0, Kind()); }
  bool IsAsked63F80() { return CallFromPesFrame<bool>(s_, pes_fn_140A63F80, At<uint64_t>(ask_ + kAskMatch), Man(), 0u); }

 private:
  uint32_t Man() const { return At<uint32_t>(ask_ + kAskMan); }
  int Kind() const { return At<int8_t>(clip_ + 1); }

  PesState& s_;
  const uint64_t ask_;
  uint64_t state_ = 0, clip_ = 0;
};

// (the asked action, who asks: his number at +4, the match at +0x38) -> the action
void WhichActionNow(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t asked = uint32_t(s.gpr[RCX]);
  Turn he(s, s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  he.LooksUp();
  const uint32_t action = pes::restart_action::ActionNow(he, asked);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = action;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F5360, WhichActionNow, 4)
