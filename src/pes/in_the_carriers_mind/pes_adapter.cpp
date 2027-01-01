// Between PES's match and rule.hpp: (the teams, player, plan) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A627E0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A489F0(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;
constexpr uint64_t kTeamNext = 0x78;  // of a team's record: the man about to get the ball (INF)
constexpr uint64_t kRecordInMind = 0x1490, kRecordMindPlan = 0x1494;

class Man {
 public:
  Man(PesState& s, uint64_t teams, uint32_t me) : s_(s), teams_(teams), me_(me) {}

  uint32_t Me() const { return me_; }
  // The ball's man; his own side's next man when the other side or nobody has it.
  uint32_t Carrier() {
    const uint32_t side = int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers;
    const uint32_t owner = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0);
    if (owner <= 21 && uint32_t(owner >= uint32_t(kTeamSize)) == side) return owner;
    const uint32_t none = owner > 21 ? owner : 255;
    const uint32_t next = At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamNext);
    return next <= 21 ? next : none;
  }
  uint32_t WhomHeHasInMind(uint32_t carrier) { return At<uint32_t>(Record(carrier) + kRecordInMind); }
  int WhatHeHasInMind(uint32_t carrier) { return At<int32_t>(Record(carrier) + kRecordMindPlan); }

 private:
  uint64_t Record(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_;
};

void HasHimInMind(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  const int plan = int32_t(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::in_the_carriers_mind::Is(he, {}, plan);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A54130, HasHimInMind, 1)
