// Between PES's match and rule.hpp: (the carrier, the teams and side, the team, the marker's number) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A41160(PesState& s);
void pes_fn_14043B8B0(PesState& s);
void pes_fn_140A4DB20(PesState& s);
void pes_fn_140439FE0(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x88;
constexpr uint64_t kWhoSide = 0x10, kTeamsAnalysis = 0x18, kTeamEnd = 0x254;
constexpr uint64_t kBearings = 0x23F7C;  // of the analysis, float[22] a man

class Marker {
 public:
  Marker(PesState& s, uint64_t carrier, uint64_t who, uint64_t team, uint32_t number)
      : s_(s), carrier_at_(carrier), who_(who), team_(team), number_(number),
        me_(At<uint32_t>(who + kWhoSide) * uint32_t(kTeamSize) + number) {}

  bool HasAMark() {
    mark_ = CallFromPesFrame<uint32_t>(s_, pes_fn_140A41160, team_, number_);
    return mark_ <= 21;
  }
  bool HasACarrier() {
    carrier_ = At<uint32_t>(carrier_at_);
    if (carrier_ > 21) return false;
    analysis_ = At<uint64_t>(At<uint64_t>(who_) + kTeamsAnalysis);
    return true;
  }
  float DistanceToTheCarrier() { return CallFromPesFrame<float>(s_, pes_fn_14043B8B0, analysis_, me_, carrier_); }
  float GoalwardBearing() {
    float bearing[2] = {};
    CallFromPesFrame(s_, pes_fn_140A4DB20, AddressOf(bearing), uint32_t(At<uint8_t>(team_ + kTeamEnd)));
    return bearing[0];
  }
  float TabledBearingToTheMark() const {
    const int64_t row = int32_t(carrier_) < kPlayers ? int64_t(int32_t(carrier_)) * kPlayers : 0;
    return At<float>(analysis_ + kBearings + (row + int64_t(int32_t(mark_))) * 4);
  }
  float CarrierToTheMark() { return CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, carrier_, mark_); }
  float CarrierToMe() { return CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, carrier_, me_); }

 private:
  PesState& s_;
  const uint64_t carrier_at_, who_, team_;
  const uint32_t number_, me_;
  uint64_t analysis_ = 0;
  uint32_t mark_ = 255, carrier_ = 255;
};

void MayHeLeaveHisMan(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Marker he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], uint32_t(s.gpr[R9]));
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::may_leave_his_man::May(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140633710, MayHeLeaveHisMan, 1)
