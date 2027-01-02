// Between PES's match and tally.hpp: 0x140923E90 (unused, the man, the counts).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "tally.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48910) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::coming_short_tally;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kMatchState = 0x116C, kMatchFlag = 0x1486, kMatchSide = 0x1558, kOnPitch = 0x1748, kSideSetting = 0xB6E4;
constexpr uint64_t kFirstCount = 0x560, kSecondCount = 0x564;

class Side {
 public:
  Side(PesState& s, uint32_t man, uint64_t counts)
      : s_(s), counts_(counts), side_(int32_t(man) >= kTeamSize && int32_t(man) < kPlayers),
        match_(At<uint64_t>(Main() + kMainMatch)) {}

  bool MayBeCounted() const {
    return At<int32_t>(match_ + kMatchState) == kNumbers.match_state && side_ != At<uint32_t>(match_ + kMatchSide) &&
           At<uint8_t>(match_ + kMatchFlag) != 0;
  }
  int LookUpTheSetting() { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kSideSetting); }
  bool IsOnThePitch(int k) const {
    const uint32_t man = side_ * kTeamSize + k;
    return man <= 21 && At<uint8_t>(match_ + kOnPitch + man) != 0;
  }
  bool IsActive(int k) {
    clip_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), side_ * kTeamSize + uint32_t(k));
    return At<uint8_t>(clip_ + 8) & 1;
  }
  int Motion() const { return At<int8_t>(clip_ + 1); }
  void CountFirst() { ++At<int32_t>(counts_ + kFirstCount); }
  void CountSecond() { ++At<int32_t>(counts_ + kSecondCount); }

 private:
  PesState& s_;
  const uint64_t counts_;
  const uint32_t side_;
  const uint64_t match_;
  uint64_t clip_ = 0;
};

void TallyReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, uint32_t(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Tally(side);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140923E90, TallyReplaced, {s.gpr[R8] + kFirstCount, 8})
