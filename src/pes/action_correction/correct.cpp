// UNPROVEN: not built, not compared.
#include "correct.hpp"

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A3E190(PesState& s);
void pes_fn_140A48910(PesState& s);
void pes_fn_140A48A30(PesState& s);

namespace pes::action_correction {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kAskerMan = 0x04, kAskerTeams = 0x38, kTeamsEvents = 0xE0;
constexpr uint64_t kTeamPlanSet = 0x6E5, kTeamPlan = 0x6D4;  // of PES's record of a side (OPEN what they are)
constexpr int kEventEight = 8;          // 0x140A3E190's answer (OPEN)
constexpr int kMotionLeftAlone = 0x44;  // the motion kind that keeps its action

}  // namespace

uint32_t Correct(PesState& s, uint32_t action, uint64_t asker) {
  const uint64_t events = At<uint64_t>(At<uint64_t>(asker + kAskerTeams) + kTeamsEvents);
  if (events == 0) return 0;

  if (At<int32_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0)) == kEventEight &&
      At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(asker + kAskerMan)) + 1) != kMotionLeftAlone) {
    if (action == 0x12 || action == 0x15)
      action = 0x40;
    else if (action == 0x16)
      action = 0x41;
    else if (action == 0x18)
      action = 0x42;
  }

  const uint8_t kind = At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchKind);
  if ((kind == 3 || kind == 0x10) && action == 0x40) return 0x41;

  if ((action & ~uint32_t(2)) != 0) return action;  // only 0 and 2 are left
  const int32_t man = At<int32_t>(asker + kAskerMan);
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), int(man >= 11 && man < 22));
  if (At<uint8_t>(team + kTeamPlanSet) != 0) {
    const uint32_t plan = At<uint32_t>(team + kTeamPlan);
    if (plan != 0 && plan != 0xC) action = 0x54;
  }
  return action;
}

}  // namespace pes::action_correction
