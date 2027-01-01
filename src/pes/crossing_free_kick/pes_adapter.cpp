// Between PES's match and place.hpp: 0x140510B50 (the teams) answers a byte.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X) \
  X(140510C40) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::crossing_free_kick;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kMatchState = 0x116C, kMatchRestart = 0x1554, kMatchSide = 0x1558, kMatchSpotX = 0x155C, kMatchSpotZ = 0x1564;
constexpr uint64_t kSideDirection = 0x254, kFieldDeep = 0x18, kFieldWide = 0x1C;

class Kick {
 public:
  Kick(PesState& s, uint64_t teams) : s_(s), teams_(teams), match_(At<uint64_t>(Main() + kMainMatch)) {}

  bool IsMatchAtOne() const { return At<int32_t>(match_ + kMatchState) == kNumbers.match_at_one; }
  bool IsAFreeKick() const { return At<int32_t>(match_ + kMatchRestart) == kNumbers.free_kick; }
  void LookUpTheTakers() {
    side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(match_ + kMatchSide));
  }
  float UpTheField() const { return float(At<int8_t>(side_ + kSideDirection)) * At<float>(match_ + kMatchSpotX); }
  bool IsInsideTheWidth() const { return !(std::fabs(At<float>(match_ + kMatchSpotZ)) >= Field(kFieldWide)); }
  bool IsDeep(float up) const { return up >= Field(kFieldDeep); }
  bool IsTheOtherKind() { return CallFromPesFrame<bool>(s_, pes_fn_140510C40, teams_); }

 private:
  static float Field(uint64_t at) { return At<float>(At<uint64_t>(Main() + kMainField) + at); }
  PesState& s_;
  const uint64_t teams_, match_;
  uint64_t side_ = 0;
};

void CrossingFreeKickReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Kick kick(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const bool is_one = IsOne(kick);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is_one;
}

}  // namespace

PES_REPLACE_ANSWERS(140510B50, CrossingFreeKickReplaced, 1)
