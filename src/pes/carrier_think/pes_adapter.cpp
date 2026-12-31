// Between PES's match and think.hpp and plan_step.hpp: a think of the man at the ball (0x142110D30) and the step of it that makes his plan
// (0x14211D710). Both lay their local records where PES lays them on the stack: what they call may keep an address.
#include <cstdint>
#include <cstring>

#include "../carrier_choice/choice.hpp"
#include "../carrier_choice/thoughts.hpp"
#include "../carrier_plan/plan.hpp"
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "../think_memory.hpp"
#include "plan_step.hpp"
#include "think.hpp"

#define PES_FUNCTIONS(X)                                                                                                                        \
  X(140A6E320) X(140A6E300) X(142119DF0) X(142117370) X(142119390) X(1421197B0) X(14211D710) X(14211ED10) X(142119D20) X(140A638C0) X(1421102D0) \
  X(142117350) X(1421111B0) X(142110370) X(14210F110) X(14063C980) X(1405CE4E0) X(14211EF20) X(14210DD60) X(14210E790) X(140A85E80)            \
  X(14211D9C0) X(14211E2D0) X(14211E210) X(14211E650) X(140A8F860) X(140474C40) X(14063CD90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::think;
using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier_choice::kDribble;
using pes::carrier_choice::kNothing;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// In the brain for the man at the ball.
constexpr uint64_t kAction = 0x08, kIsOn = 0x10, kDueFlags = 0x14, kDueNow = 0x18, kHimself = 0x1C, kSenses = 0x78, kView = 0xEC, kAttack = 0x32B0, kPlans = 0x32C0,
                   kThoughts = 0x3E20, kCommand = 0x417C, kCommandAction = 0x4180, kLastChoice = 0x41E0, kChoice = 0x41E4, kAnswer = 0x41E8, kBallThen = 0x41D4,
                   kUnknown41CC = 0x41CC, kCarry = 0x4204, kKickFrame = 0x4224;
constexpr uint64_t kSensesTicks = 0x08, kSensesBall = 0x40, kInfoAskedMotion = 0x14;
constexpr uint64_t kAnswerBytes = 0x1C, kBrainBytes = 0x4260;
constexpr uint64_t kKeeperPassOfNoChoice = 19;  // INF: what he keeps ready instead of a carry when 0x140A638C0 says so
constexpr uint64_t kLogChoice = 0x142BEE810, kLogCommand = 0x142BEE830;  // PES's format strings for its log

// The brain of the man at the ball in one think, as think.hpp asks about it.
class Brain : public Match {
 public:
  Brain(PesState& s, uint64_t at, const Turn& turn, uint64_t turn_at)
      : Match(s, turn.teams, SideOf(At<pes::carrier::Himself>(at + kHimself).player)),
        at_(at), turn_(turn_at), he_(At<pes::carrier::Himself>(at + kHimself)), team_(TeamOf(side_)), info_(Think(uint32_t(he_.player))),
        motion_(MotionOf(uint32_t(he_.player))) {}

  void Prepare(pes::carrier::Thought* thought) { thought_ = thought; }

  bool HasTouchedTheBallWithAKick() { return (motion_.flags & 1) && CallFromPesFrame<bool>(s_, pes_fn_140A6E320, int(motion_.motion)); }
  void NoteTheKick() { At<int32_t>(at_ + kKickFrame) = Now(); }
  bool IsOn() const { return At<uint8_t>(at_ + kIsOn) != 0; }
  void LookAround() {
    const bool fresh = At<int32_t>(at_ + kSenses + kSensesTicks) == 0 || !CallFromPesFrame<bool>(s_, pes_fn_142119DF0, at_ + kAnswer);
    CallFromPesFrame(s_, pes_fn_142117370, at_ + kDueFlags, turn_, int(fresh));
    CallFromPesFrame(s_, pes_fn_142119390, at_ + kView, teams_, at_ + kHimself, at_ + kSenses, team_, At<uint32_t>(at_ + kDueNow));
    CallFromPesFrame(s_, pes_fn_1421197B0, at_ + kAttack, teams_, at_ + kHimself, at_ + kSenses, at_ + kView, team_);
    CallFromPesFrame(s_, pes_fn_14211D710, at_ + kPlans, teams_, at_ + kHimself, at_ + kSenses, at_ + kView, at_ + kAttack, team_, at_ + kCarry);
    CallFromPesFrame(s_, pes_fn_14211ED10, AddressOf(*thought_), turn_, at_ + kHimself, at_ + kSenses, at_ + kView, at_ + kAttack, at_ + kPlans, team_);
  }
  bool IsKicking() {
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E320, int(motion_.motion)) || CallFromPesFrame<bool>(s_, pes_fn_140A6E320, At<int32_t>(info_ + kInfoAskedMotion));
  }
  void GoThroughWithTheKick() { CallFromPesFrame(s_, pes_fn_14210DD60, at_, AddressOf(*thought_)); }

  void ForgetHisChoice() {
    At<int32_t>(at_ + kChoice) = kNothing;
    CallFromPesFrame(s_, pes_fn_142119D20, at_ + kAnswer);
  }
  bool IsSteeredByHuman() const { return At<int32_t>(at_ + kSenses) != 0; }
  void KeepACarryReady() {
    const int kind = CallFromPesFrame<bool>(s_, pes_fn_140A638C0, teams_, uint32_t(he_.player)) ? int(kKeeperPassOfNoChoice) : int(kDribble);
    CallFromPesFrame(s_, pes_fn_1421102D0, at_, kind, AddressOf(*thought_), at_ + kCarry);
    std::memcpy(reinterpret_cast<void*>(at_ + kAnswer), reinterpret_cast<const void*>(at_ + kCarry), kAnswerBytes);
    At<int32_t>(at_ + kChoice) = kDribble;
  }
  bool HasKickedWithin(float seconds) {
    const uint32_t ago = uint32_t(Now() - At<int32_t>(at_ + kKickFrame));
    return ago <= uint32_t(int64_t(FpsAsFloat() * seconds + 0.5f));
  }
  bool IsDue(int part) { return CallFromPesFrame<bool>(s_, pes_fn_142117350, at_ + kDueFlags, part); }
  void PutHisThoughtsInOrder() { CallFromPesFrame(s_, pes_fn_1421111B0, at_, AddressOf(*thought_)); }
  void ThinkHisThoughts() { CallFromPesFrame(s_, pes_fn_142110370, at_, AddressOf(*thought_)); }
  bool IsToChoose() const { return (At<uint8_t>(at_ + kDueNow) & 0x10) != 0; }
  void Choose() {
    const int kind = CallFromPesFrame<int>(s_, pes_fn_14210F110, at_, AddressOf(*thought_));
    const uint64_t name = CallFromPesFrame<uint64_t>(s_, pes_fn_14063C980, kind);
    CallFromPesFrame(s_, pes_fn_1405CE4E0, uint32_t(he_.player), kLogChoice, name);
    if (kind == kNothing) return;
    At<int32_t>(at_ + kChoice) = kind;
    const uint64_t answer = CallFromPesFrame<uint64_t>(s_, pes_fn_14211EF20, at_ + kThoughts, kind);
    std::memcpy(reinterpret_cast<void*>(at_ + kAnswer), reinterpret_cast<const void*>(answer), kAnswerBytes);
  }

  // PES writes these and no byte between them.
  void ClearTheCommand() {
    const uint64_t c = at_ + kCommand;
    At<uint8_t>(c) = 0;
    At<uint64_t>(c + 0x04) = 0;
    At<uint64_t>(c + 0x0C) = 0;
    At<uint32_t>(c + 0x14) = 0;
    At<float>(c + 0x18) = -1;
    At<uint32_t>(c + 0x1C) = kNobody;
    At<uint16_t>(c + 0x20) = 0;
    At<uint64_t>(c + 0x24) = 0;
    At<uint32_t>(c + 0x2C) = 0;
    At<uint64_t>(c + 0x30) = 2;  // OPEN
    At<uint32_t>(c + 0x38) = 0;
    At<uint8_t>(c + 0x3C) = 0;
    At<uint64_t>(c + 0x40) = 0x97;  // OPEN
    At<uint16_t>(c + 0x48) = 0;
    At<uint32_t>(c + 0x4C) = kNobody;
    At<float>(c + 0x50) = -1;
    At<uint16_t>(c + 0x54) = 0;
    At<uint8_t>(c + 0x56) = 0;
    At<uint8_t>(c) = 1;
  }
  bool HasChosen() const { return At<int32_t>(at_ + kChoice) != kNothing; }
  void GiveTheCommand() {
    CallFromPesFrame(s_, pes_fn_14210E790, at_ + kCommand, at_ + kAnswer, AddressOf(*thought_));
    At<int32_t>(at_ + kLastChoice) = At<int32_t>(at_ + kChoice);
    std::memcpy(reinterpret_cast<void*>(at_ + kBallThen), reinterpret_cast<const void*>(at_ + kSenses + kSensesBall), sizeof(Vec3));
    const uint64_t name = CallFromPesFrame<uint64_t>(s_, pes_fn_140A85E80, At<int32_t>(at_ + kCommandAction));
    CallFromPesFrame(s_, pes_fn_1405CE4E0, uint32_t(he_.player), kLogCommand, name);
    At<float>(at_ + kUnknown41CC) = -1;
  }
  bool HasACommand() {
    At<int32_t>(at_ + kAction) = At<int32_t>(at_ + kCommandAction);
    return At<uint8_t>(at_ + kCommand) != 0;
  }

 private:
  const uint64_t at_, turn_;
  const pes::carrier::Himself& he_;
  const uint64_t team_, info_;
  const Running& motion_;
  pes::carrier::Thought* thought_ = nullptr;
};

// PES's frame: what it pushes and its locals, under the return address.
constexpr uint64_t kThinkFrame = 0xD8, kThinkThought = 0x50;

// (the brain, his turn) -> whether he has a command
void ThinkAtTheBall(PesState& s) {
  const uint64_t entry = s.gpr[RSP], turn_at = s.gpr[RDX];
  s.gpr[RSP] = entry - kThinkFrame;
  Brain he(s, s.gpr[RCX], At<Turn>(turn_at), turn_at);
  he.Prepare(&At<pes::carrier::Thought>(s.gpr[RSP] + kThinkThought));
  const bool has = pes::carrier_think::Think(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = has;
}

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

PES_REPLACE_ANSWERS(142110D30, ThinkAtTheBall, 1, {s.gpr[RCX], kBrainBytes})
PES_REPLACE(14211D710, Plan, {s.gpr[RCX], sizeof(pes::carrier::Plans)})
