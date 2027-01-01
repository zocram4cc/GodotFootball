// Between PES's match and rule.hpp: (what is to be taken: its side at +8) -> the taker's number in the team, 255: none
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140A489D0) X(140A3AE30) X(140A3AC20) X(140A3F390) X(140520E50) X(140A489F0) X(140A58550) X(140A3AF60) \
  X(140A3B520) X(140A62B30) X(141B59E20) X(1408C7580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x178;
constexpr uint64_t kRequestSide = 0x08, kRequestExcluded = 0x20, kRequestTable = 0x368;
constexpr uint64_t kPlayOnPitch = 0x1748, kTeamWords = 0x4C00, kMainControllers = 0x180;

class Side {
 public:
  Side(PesState& s, uint64_t request) : s_(s), request_(request) {}

  void LookAtTheSide() {
    play_ = At<uint64_t>(Main() + kMainMatch);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), Number());
    side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), Number());
    controllers_ = At<uint64_t>(Main() + kMainControllers);
  }
  bool IsPlaying(uint32_t number) const {
    const uint32_t man = First() + number;
    return man <= 21 && At<uint8_t>(play_ + kPlayOnPitch + man) != 0;
  }
  uint32_t TeamsWord(uint32_t number) const { return At<uint32_t>(team_ + kTeamWords + uint64_t(number) * 4); }
  bool MayTakeIt(uint32_t number) {
    if (!CallFromPesFrame<bool>(s_, pes_fn_140A3AC20, side_, number, Entry(number), controllers_)) return false;
    return !CallFromPesFrame<bool>(s_, pes_fn_140A3F390, request_ + kRequestExcluded, Entry(number));
  }
  uint8_t Rank(uint32_t number, int kind) { return CallFromPesFrame<uint8_t>(s_, pes_fn_140520E50, request_, number, kind, 0); }
  uint8_t SkillScore(uint32_t number, const pes::who_takes_it::Numbers& n) {
    const uint32_t man = At<uint32_t>(request_ + kRequestSide) * uint32_t(kTeamSize) + number;
    if (man > 21) return 0;
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man);
    const float part = float(CallFromPesFrame<uint8_t>(s_, pes_fn_140A58550, record)) / 100.f;
    const uint64_t side = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), Number());
    const uint64_t his = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AF60, side, number);
    if (!CallFromPesFrame<bool>(s_, pes_fn_140A3B520, his)) return 0;
    const uint64_t table = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62B30, At<uint64_t>(request_ + kRequestTable), man);
    const uint64_t key = CallFromPesFrame<uint64_t>(s_, pes_fn_141B59E20, his);
    const uint16_t value = CallFromPesFrame<uint16_t>(s_, pes_fn_1408C7580, key, table);
    return uint8_t(int64_t(float(value) * (part * n.share + n.base)));
  }

 private:
  uint32_t Number() const { return At<uint32_t>(request_ + kRequestSide); }
  uint32_t First() const { return Number() * uint32_t(kTeamSize); }
  uint64_t Entry(uint32_t number) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AE30, side_, number); }

  PesState& s_;
  const uint64_t request_;
  uint64_t play_ = 0, team_ = 0, side_ = 0, controllers_ = 0;
};

void WhoTakesIt(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::who_takes_it::Taker(side, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140522300, WhoTakesIt, 4)
