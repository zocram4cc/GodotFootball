// Between PES's match and restart_motion.hpp (0x140A6D120). The tables of motions are read where the program holds them.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "restart_motion.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A3C8F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;
constexpr uint64_t kMotionFlags = 0x1426484F0, kRestartMotions = 0x1426488A0, kSpecialMotions = 0x1426488E8;  // tables in the image
constexpr uint32_t kIsAKick = 0x30000;
constexpr uint64_t kState = 0x116C, kRestart = 0x1554, kMan11C8 = 0x11C8, kMan11CC = 0x11CC, kMan173C = 0x173C, kMan1740 = 0x1740,
                   kByte1775 = 0x1775, kMoveByte = 1;

class Match {
 public:
  Match(PesState& s, uint32_t man) : s_(s), man_(man) {}

  bool IsAKick(int32_t motion) const { return (At<uint32_t>(kMotionFlags + int64_t(motion) * 4) & kIsAKick) != 0; }
  void LooksAtTheTaker() {
    record_ = Call<uint64_t>(s_, pes_fn_140A48910, Main(), man_);
    match_ = At<uint64_t>(Main() + kMainMatch);
  }
  int32_t State() const { return At<int32_t>(match_ + kState); }
  int32_t Restart() const { return At<int32_t>(match_ + kRestart); }
  bool IsTheManAt11C8() const { return At<uint32_t>(match_ + kMan11C8) == man_; }
  bool IsTheManAt11CC() const { return At<uint32_t>(match_ + kMan11CC) == man_; }
  bool IsTheManAt173C() const { return At<uint32_t>(match_ + kMan173C) == man_; }
  bool IsTheManAt1740() const { return At<uint32_t>(match_ + kMan1740) == man_; }
  uint8_t TakersMove() const { return At<uint8_t>(record_ + kMoveByte); }
  bool IsByte1775NoneOr7() const { return At<uint8_t>(match_ + kByte1775) == 0 || At<uint8_t>(match_ + kByte1775) == 7; }
  bool MayHeHaveTheRestartsMotion() { return Call<bool>(s_, pes_fn_140A3C8F0, match_, man_); }
  int32_t SpecialMotion(int which) const { return At<int32_t>(kSpecialMotions + 4 * which); }
  int32_t RestartMotion(int32_t restart, int which) const { return At<int32_t>(kRestartMotions + (int64_t(restart - 1) * 3 + which) * 4); }

 private:
  PesState& s_;
  const uint32_t man_;
  uint64_t record_ = 0, match_ = 0;
};

// (-, the man, the motion, which may be replaced)
void MotionForTheRestart(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint64_t at = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Match match(s, man);
  const int32_t before = At<int32_t>(at);
  int32_t motion = before;
  const bool kick = pes::restart_motion::ForTheRestart(match, motion);
  s.gpr[RSP] = entry;
  if (motion != before) s.wr(at, uint32_t(motion), 4);
  s.gpr[RAX] = kick;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6D120, MotionForTheRestart, 1, {s.gpr[R8], 4})
