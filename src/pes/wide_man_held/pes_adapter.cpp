// Between PES's match and held.hpp: 0x1405A9820 (match AI, the man) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "held.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A10) X(140A48A30) X(140A4E250) X(140A4E720) X(140A62180) X(140A63950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::wide_man_held;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x58;  // PES's stack below its caller's

class Man {
 public:
  Man(PesState& s, uint64_t ai, uint32_t man) : s_(s), ai_(ai), man_(man) {}

  bool MayBeAsked() {
    const uint32_t first = Ask<uint32_t>(pes_fn_140A62180, ai_, Side(), 2);
    const bool second = Ask<bool>(pes_fn_140A63950, ai_, Side(), 1, 255);
    return first == 0 || second;
  }
  float FieldWide() const { return At<float>(At<uint64_t>(Main() + kMainField) + 0x1C); }
  float HisZ() {
    return At<float>(Ask<uint64_t>(pes_fn_140A48A10, Main(), man_) + kMotionPosition + 8);
  }
  bool IsAnOpponentWithin(float within) { return Ask<bool>(pes_fn_140A4E250, ai_, man_, within, 0); }
  bool SeesRoom(float half, float far) {
    const float heading = At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), Side()) + 0x250);
    return Ask<bool>(pes_fn_140A4E720, ai_, man_, heading, half, far, 0, 1, 0.f);
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint32_t Side() const { return man_ >= kTeamSize && man_ < kPlayers; }
  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
};

void WideManHeldReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const bool held = IsHeld(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = held;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A9820, WideManHeldReplaced, 1)
