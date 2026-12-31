// Between PES's match and plan_step.hpp: the step of a think of the man at the ball that makes his plan (0x14211D710). It lays its local records
// where PES lays them on the stack: what it calls may keep an address.
#include <cstdint>

#include "../carrier_plan/plan.hpp"
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "plan_step.hpp"

#define PES_FUNCTIONS(X) \
  X(14211D9C0) X(14211E2D0) X(14211E210) X(14211E650) X(140A6E300) X(140A8F860) X(140474C40) X(14063CD90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::kMotionPosition;
using pes::defence::Match;
using pes::defence::Running;
using pes::defence::SideOf;
using pes::defence::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPlanPlace = 0xB4, kPlanOpponentsAhead = 0xDC;  // in his plans
// PES's frame: what it pushes and its locals, under the return address.
constexpr uint64_t kPlanFrame = 0x168, kPlanCone = 0x50, kPlanThoughtAt = 0x70, kPlanFound = 0xB0;

// The man at the ball as his plan is made.
class Planner : public Match {
 public:
  Planner(PesState& s, uint64_t plans, uint64_t teams, uint64_t himself, uint64_t senses, uint64_t view, uint64_t attack, uint64_t team, uint64_t carry)
      : Match(s, teams, SideOf(At<pes::carrier::Himself>(himself).player)),
        plans_(plans), himself_(himself), senses_(senses), view_(view), attack_(attack), team_(team), carry_(carry) {}

  bool IsSteeredByHuman() const { return At<int32_t>(senses_) != 0; }
  void PreparePlans() { CallFromPesFrame(s_, pes_fn_14211D9C0, plans_, teams_, himself_, senses_, view_, attack_, team_, carry_); }
  void ChooseThePlan() {
    At<pes::carrier::PlanThought>(Scratch(kPlanThoughtAt)) = {teams_, &At<pes::carrier::Himself>(himself_), &At<pes::carrier::Senses>(senses_), view_, attack_,
                                                             &At<pes::carrier::TeamPlan>(team_)};
    CallFromPesFrame(s_, pes_fn_14211E2D0, plans_, Scratch(kPlanThoughtAt));
  }
  void FollowThePlan() {
    CallFromPesFrame(s_, pes_fn_14211E210, plans_, Scratch(kPlanThoughtAt));
    CallFromPesFrame(s_, pes_fn_14211E650, plans_, Scratch(kPlanThoughtAt));
  }
  uint32_t OpponentsInTheCone(const pes::carrier_think::Cone& cone) {
    const uint32_t n = uint32_t(At<pes::carrier::Himself>(himself_).player);
    const uint64_t body = Body(n);
    motion_ = &MotionOf(n);
    struct Look {
      Vec3 from;
      float way, reach, angle, unknown;
    };
    Look& look = At<Look>(Scratch(kPlanCone));
    const float to_the_place = CallFromPesFrame<float>(s_, pes_fn_140A8F860, body + kMotionPosition, plans_ + kPlanPlace);
    look.reach = pes::carrier_think::ReachOfTheCone(to_the_place, cone);
    float way;
    look.way = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, body + kMotionPosition, AddressOf(way), plans_ + kPlanPlace));
    look.from = PositionOf(body);
    look.angle = cone.angle_deg;
    look.unknown = cone.unknown;
    auto& found = At<pes::carrier::Found>(Scratch(kPlanFound));
    found = pes::carrier::Found{};
    const int side = At<pes::carrier::Himself>(himself_).side;
    const int other = side >= 0 && side <= 1 ? side == 0 : 0;
    CallFromPesFrame(s_, pes_fn_14063CD90, AddressOf(found), teams_, n, other, AddressOf(look), uint8_t{0}, 0, uint8_t{0}, 0xFFFFFFFFu);
    At<uint32_t>(plans_ + kPlanOpponentsAhead) = found.count;
    return found.count;
  }
  uint32_t OpponentsOnHim() const { return pes::carrier::PressureOnTheCarrier(view_).within[0]; }
  bool IsJostled() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int(motion_->motion)); }
  bool HasTheMiddleShotPlan() const { return At<pes::carrier::Plans>(plans_).chosen == pes::carrier_plan::kMiddleShot; }
  bool IsPlacedForTheShot() const { return pes::carrier::GoalOf(view_).IsInRange() && pes::carrier::GoalOf(view_).IsInFront(); }
  void SetWayOpen(bool open) { At<uint8_t>(plans_ + offsetof(pes::carrier::Plans, holds_target)) = open; }

 private:
  uint64_t Scratch(uint64_t at) const { return s_.gpr[RSP] + at; }
  const uint64_t plans_, himself_, senses_, view_, attack_, team_, carry_;
  const Running* motion_ = nullptr;
};

// (his plans, teams, himself, his senses, and on the stack: his view, the attack, his team, the carry he keeps)
void Plan(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  constexpr uint64_t kFifth = 0x28, kSlot = 8;
  Planner he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9], At<uint64_t>(entry + kFifth), At<uint64_t>(entry + kFifth + kSlot),
             At<uint64_t>(entry + kFifth + 2 * kSlot), At<uint64_t>(entry + kFifth + 3 * kSlot));
  s.gpr[RSP] = entry - kPlanFrame;
  pes::carrier_think::MakeHisPlan(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14211D710, Plan, {s.gpr[RCX], sizeof(pes::carrier::Plans)})
