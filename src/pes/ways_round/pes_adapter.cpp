// Between PES's match and rule.hpp: (context, the plan's record, the request, a fourth thing, a byte)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A90430(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140439E50(PesState& s);
void pes_fn_1405BBE60(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x78, kMotionAt = 0x55C;
constexpr uint64_t kPlanRadius = 0x28, kPlanOff = 0x4C, kPlanCentre = 0x64, kPlanSpots = 0x7C, kPlanFromCentre = 0x94, kPlanFromStart = 0x9C;
constexpr uint64_t kRequestPlayer = 0x04, kRequestStart = 0x08, kSpotBytes = 12;

class Plan {
 public:
  Plan(PesState& s, uint64_t context, uint64_t plan, uint64_t request, uint64_t fourth)
      : s_(s), context_(context), plan_(plan), request_(request), fourth_(fourth) {}

  bool IsSwitchedOff() const { return At<uint8_t>(plan_ + kPlanOff) != 0; }
  bool FindTheSpots() {
    return CallFromPesFrame<bool>(s_, pes_fn_140A90430, plan_ + kPlanSpots, plan_ + kPlanCentre, plan_ + kPlanRadius);
  }
  void LookAtHim() {
    at_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), At<uint32_t>(request_ + kRequestPlayer)) + kMotionAt;
  }
  void NoteTheBearingFromTheCentre(int i) { Note(plan_ + kPlanCentre, i, kPlanFromCentre); }
  void NoteTheBearingFromTheStart(int i) { Note(request_ + kRequestStart, i, kPlanFromStart); }
  bool Holds() { return CallFromPesFrame<bool>(s_, pes_fn_1405BBE60, context_, plan_, request_, fourth_, at_); }

 private:
  void Note(uint64_t from, int i, uint64_t into) {
    float room[2];
    const uint64_t bearing = CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, AddressOf(room), from, plan_ + kPlanSpots + uint64_t(i) * kSpotBytes);
    At<uint32_t>(plan_ + into + uint64_t(i) * 4) = At<uint32_t>(bearing);
  }

  PesState& s_;
  const uint64_t context_, plan_, request_, fourth_;
  uint64_t at_ = 0;
};

void FindTheWaysRound(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const bool none = At<uint8_t>(entry + 0x28) != 0;
  Plan plan(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::ways_round::Found(plan, {}, none);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1405BBC20, FindTheWaysRound, 1, {s.gpr[RDX] + kPlanSpots, 0x30})
