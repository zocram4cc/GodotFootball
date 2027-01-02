// Between PES's match and allowance.hpp: 0x140A6BA90 answers a 16-bit count.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "allowance.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3C050) X(140A3F350) X(140A48A30) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::clock_allowance;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RSP = 4 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's
constexpr uint64_t kPeriod = 0x1168, kClock = 0x1170, kHeld = 0x11B0, kSidesAsk = 0x11BD, kMode = 0x1378, kRestart = 0x1554,
                   kPhase = 0x1574, kSideAsking = 0x90;
constexpr uint64_t kLimitExtra = 0x142647C64, kLimit = 0x142647C68;

class Match {
 public:
  explicit Match(PesState& s) : s_(s), at_(At<uint64_t>(Main() + kMainMatch)) {}

  int Period() const { return At<int32_t>(at_ + kPeriod); }
  bool DoesASideAsk() {
    if (!At<uint8_t>(at_ + kSidesAsk)) return false;
    const uint64_t home = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), 0);
    const uint64_t away = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), 1);
    return CallFromPesFrame<bool>(s_, pes_fn_140A3F350, home + kSideAsking) ||
           CallFromPesFrame<bool>(s_, pes_fn_140A3F350, away + kSideAsking);
  }
  float Clock() const { return At<float>(at_ + kClock); }
  float TimeLeft() { return CallFromPesFrame<float>(s_, pes_fn_140A3C050, at_ + kPeriod); }
  float Limit(bool extra) const { return At<float>(extra ? kLimitExtra : kLimit); }
  bool IsHeld19() const { return At<uint8_t>(at_ + kHeld) == kNumbers.held_19; }
  bool IsMode1() const { return At<int32_t>(at_ + kMode) == 1; }
  int Phase() const { return At<int32_t>(at_ + kPhase); }
  int Restart() const { return At<int32_t>(at_ + kRestart); }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }

 private:
  PesState& s_;
  const uint64_t at_;
};

void ClockAllowanceReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Match match(s);
  s.gpr[RSP] = entry - kFrame;
  const uint16_t allowance = Allowance(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = allowance;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6BA90, ClockAllowanceReplaced, 2)
