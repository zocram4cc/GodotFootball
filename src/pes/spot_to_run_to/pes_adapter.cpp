// Between PES's match and rule.hpp: (the teams, player, spot, a byte) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) \
  X(140A4C9A0) X(140A48A10) X(140A48A30) X(140A4F1E0) X(140439EF0) X(14043A0A0) X(140A50250) X(140A4C720) X(140A714E0) X(140456EA0) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::kick::kNearLists;
using pes::kick::NearTo;
using pes::spot_to_run_to::Spot;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xC8;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamAttackBearing = 0x250, kTeamEnd = 0x254, kMotionAt = 0x55C;
constexpr uint64_t kFieldLine = 0x20;                                        // INF
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisLines = 0x44, kAnalysisLineBytes = 20;
constexpr uint64_t kRanks = 0xB2;                                            // in what 0x140A714E0 gives, a byte each man

class Man {
 public:
  Man(PesState& s, uint64_t teams, uint32_t me)
      : s_(s), teams_(teams), me_(me), side_(int32_t(me) >= kTeamSize && int32_t(me) < kPlayers), analysis_slot_(teams + kTeamsAnalysis) {}

  bool MayRunAtAll(float metres) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, teams_, me_, metres); }
  const Spot& Place() {
    if (at_ == 0) at_ = Motion(me_) + kMotionAt;
    return At<Spot>(at_);
  }
  void LookAtHisSide() {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    end_ = At<uint8_t>(team + kTeamEnd);
  }
  bool IsRuledOutWhereHeIs() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A4F1E0, at_, uint32_t(end_)) != 0; }
  int End() const { return int8_t(end_); }
  float FieldLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldLine); }
  float AttackBearing() {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamAttackBearing);
  }
  float Bearing(const Spot& from, const Spot& to) { return CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  float Apart(float from, float to) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to)); }
  const Spot& Ball() const { return At<Spot>(Analysis() + kAnalysisBall); }
  float TheirLine() const {
    const uint32_t other = side_ <= 1 ? uint32_t(side_ == 0) : 0;
    return At<float>(Analysis() + other * kAnalysisLineBytes + kAnalysisLines);
  }
  int Count(int kind) { return CallFromPesFrame<int>(s_, pes_fn_140A50250, teams_, side_, kind); }
  bool LineAllows(float line, float ball_x, float slack) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, ball_x, end_, slack); }
  uint8_t Rank() {
    const uint64_t list = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, Analysis(), uint32_t(end_));
    return me_ <= 21 ? At<uint8_t>(list + me_ + kRanks) : 0;
  }
  void LookAtTheOpponents() {
    near_ = Analysis() + kNearLists + (int32_t(me_) < kPlayers ? int64_t(int32_t(me_)) * int64_t(sizeof(NearTo)) : 0);
    int32_t side = int32_t(side_);
    other_ = CallFromPesFrame<int32_t>(s_, pes_fn_140456EA0, AddressOf(side));
  }
  uint32_t NearOpponent(int i) const {
    const uint64_t entry = other_ < 2 && uint32_t(i) < kTeamSize ? near_ + uint64_t(int64_t(other_) * kTeamSize + i) * 8 : near_;
    return At<uint32_t>(entry);
  }
  const Spot& Where(uint32_t man) { return At<Spot>(Motion(man) + kMotionAt); }
  bool SomethingIsInTheWay(float bearing, const pes::spot_to_run_to::Numbers& n) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, teams_, me_, bearing, n.way_deg, n.way_m, uint8_t(0), uint8_t(0), 0.f);
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(analysis_slot_); }
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_, side_;
  const uint64_t analysis_slot_;
  uint64_t at_ = 0, near_ = 0;
  uint8_t end_ = 0;
  int32_t other_ = 0;
};

void IsItASpotToRunTo(PesState& s) {
  const pes::spot_to_run_to::Numbers n;
  const uint64_t entry = s.gpr[RSP];
  const Spot& spot = At<Spot>(s.gpr[R8]);
  const uint8_t asked = uint8_t(s.gpr[R9]);
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  bool yes = false;
  if (asked < n.asked_below) {
    s.gpr[RSP] = entry - kFrame;
    yes = pes::spot_to_run_to::Is(he, n, spot);
    s.gpr[RSP] = entry;
  }
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A60F0, IsItASpotToRunTo, 1)
