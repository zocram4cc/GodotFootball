// Between PES's match and outlet.hpp. 0x140611EE0: (context, man) -> whether.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "outlet.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48A10) X(1404AB8E0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::nearest_outlet::Vec3;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kBelow = 0xA8;  // two registers and 0x98 bytes
constexpr uint64_t kWordAt = 0xB8;  // in the caller's home slots, as PES has it
constexpr uint64_t kTeams = 0x0, kTeam = 0x8, kSide = 0x18, kAnalysisOfMatchAi = 0x18, kTeamRoles = 0x4C00, kList = 142924,
                   kListBytes = 200, kRanks = 0xB2, kAngles = 141524, kAngleRow = 88, kAngleColumn = 0x16A8, kBody = 0x55C;

class Match final : public pes::nearest_outlet::Match {
 public:
  Match(PesState& s, uint64_t context, int32_t carrier, float heading)
      : s_(s), context_(context), carrier_(carrier), heading_(heading),
        analysis_(At<uint64_t>(At<uint64_t>(context + kTeams) + kAnalysisOfMatchAi)),
        list_(analysis_ + (carrier < 22 ? int64_t(carrier) * kListBytes + kList : kList)) {}
  uint32_t Listed(int i) override {
    const int32_t side = At<int32_t>(context_ + kSide);
    return At<uint32_t>(side < 2 && i < 11 ? list_ + (int64_t(side) * 11 + i) * 8 : list_);
  }
  int32_t Role(uint32_t man) override { return At<int32_t>(At<uint64_t>(context_ + kTeam) + kTeamRoles + 4 * (man % 11)); }
  float MeasureOf(uint32_t man) override {
    const uint64_t rank = At<uint8_t>(list_ + man + kRanks);
    return At<float>(list_ + ((man >= 11 ? 11 : 0) + rank) * 8 + 4);
  }
  float OffHeading(uint32_t man) override {
    const uint64_t row = analysis_ + kAngles + (carrier_ < 22 ? int64_t(carrier_) * kAngleRow : 0);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading_, At<float>(row + kAngleColumn + 4 * uint64_t(man)));
  }
  Vec3 Position(uint32_t man) override { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBody); }

 private:
  PesState& s_;
  const uint64_t context_;
  const int32_t carrier_;
  const float heading_;
  const uint64_t analysis_, list_;
};

void IsTheOne(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint32_t k = man <= 21 ? man % 11 : 0;
  bool one = false;
  if (pes::nearest_outlet::OfTheRoles(At<int32_t>(At<uint64_t>(context + kTeam) + kTeamRoles + 4 * k))) {
    s.gpr[RSP] -= kBelow;
    const int32_t carrier = CallFromPesFrame<int32_t>(s, pes_fn_140A627E0, At<uint64_t>(context + kTeams), 0);
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
    const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
    const uint64_t word = CallFromPesFrame<uint64_t>(s, pes_fn_1404AB8E0, again, s.gpr[RSP] + kWordAt);
    Match match(s, context, carrier, At<float>(word));
    one = pes::nearest_outlet::IsTheOne(match, man, At<Vec3>(body + kBody));
    s.gpr[RSP] += kBelow;
  }
  s.gpr[RAX] = one;
}

}  // namespace

PES_REPLACE_ANSWERS(140611EE0, IsTheOne, 1)
