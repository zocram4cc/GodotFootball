#include "pes_match_teams.hpp"

#include <cstring>

namespace {

constexpr uint64_t kDatabaseSlot = 0x143705E10, kInstall = 0x48, kMatchData = 0x50, kTeams = 0x35960;
constexpr uint64_t kTeamRecords = 0x138, kTeamStride = 0x690;  // of the match's data; a record begins with the team's key in this match
constexpr uint64_t kOwnerSlot = 0x1437F89E0, kSetup = 0x140;  // game_mode::MatchListener; what it hands the match about teams and men
constexpr uint64_t kOwnerInfo = 0x1ADD0, kInfoState = 0x1168, kInfoStateBytes = 0x28;  // its hold on the match info; period, restart, their clocks
constexpr uint64_t kPlanSlot = 0x1436F38A0, kPlanState = 0x08, kPlanFlag = 0x0C;       // the game plan: line-up, places and tactics of now
constexpr uint32_t kPlanFromTeams = 2;
constexpr uint64_t kMatchSlot = 0x1436F3F78, kMatchStep = 0x08;
constexpr uint64_t kInfoHolds = 0x6C0, kInfoHoldStride = 0x28, kHeld = 0x10, kTeamInfo[2] = {0x08, 0x2F08};  // match: its TeamInfo per side, two buffers
constexpr uint64_t kKeepersCounted = 0x2EEC;                  // TeamInfo: 0x140A3B3A0 adds to it, its constructor sets 0
constexpr uint32_t kMatchRuns = 29, kLoadMenAgain = 31;       // match::Match, 0x14041AAE0
constexpr uint64_t kFindTeam = 0x1414BCA80;                   // (install, key): its record or 0
constexpr uint64_t kRollCondition = 0x141526F70;              // (key, 5: at random, 0, 0): the men's condition arrows, in the install's records
constexpr uint64_t kAtRandom = 5;
constexpr uint64_t kPutTeam = 0x141522C30;                    // (key, side, 0): team, formation and men from the install into the match's data
constexpr uint64_t kSetKit = 0x1414C2010, kSetKeeperKit = 0x1414C2020;  // (teams, side, kit)
constexpr uint64_t kFillPlan = 0x1408E3ED0;                   // (plan)
constexpr uint64_t kOwnerTakesTeam = 0x141FB5120;             // (owner, side, key, 0): keys, shirt numbers, colours
constexpr uint64_t kWriteSetup = 0x141FE3830, kPlanToMatch = 0x141FBAC10;  // (owner)
constexpr uint64_t kSetupToMatch = 0x14041C3D0;               // (match, setup)
constexpr uint64_t kInfoToWrite = 0x140422F20, kInfoWritten = 0x14042D400;  // (hold): the match info the next frame will read
constexpr int kTeamShift = 14;                                // a team's key, and a kit's: the team's number above 14 bits
constexpr uint32_t kKeeper = 1 << 7;                          // of a kit's key

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

template <class T>
void Put(uint64_t va, T v) {
  std::memcpy(reinterpret_cast<void*>(va), &v, sizeof v);
}

// The menus' part: what stands in the match's data when the owner of the match starts.
void ChooseTeams(PesCall call, uint64_t teams, const uint64_t (&key)[2]) {
  for (uint64_t side = 0; side < 2; ++side) {
    call(kPutTeam, {key[side], side, 0});
    // ponytail: the first kits; PES's menu chooses others when the two are alike.
    call(kSetKit, {teams, side, key[side]});
    call(kSetKeeperKit, {teams, side, key[side] | kKeeper});
  }
}

// The owner's part (0x141FE20A0, steps 2 and 7), for a match that runs and goes on.
void TellMatch(PesCall call, uint64_t teams) {
  const uint64_t owner = At<uint64_t>(kOwnerSlot), match = At<uint64_t>(kMatchSlot), plan = At<uint64_t>(kPlanSlot);
  const uint32_t plan_state = At<uint32_t>(plan + kPlanState);
  const uint8_t plan_flag = At<uint8_t>(plan + kPlanFlag);
  Put(plan + kPlanState, kPlanFromTeams), Put(plan + kPlanFlag, uint8_t(0));
  call(kFillPlan, {plan});
  Put(plan + kPlanState, plan_state), Put(plan + kPlanFlag, plan_flag);
  for (uint64_t side = 0; side < 2; ++side)
    call(kOwnerTakesTeam, {owner, side, At<uint32_t>(teams + kTeamRecords + kTeamStride * side), 0});  // the key kPutTeam gave it

  // kWriteSetup also puts the match info back to before the kick-off.
  uint8_t state[kInfoStateBytes];
  std::memcpy(state, reinterpret_cast<const void*>(call(kInfoToWrite, {owner + kOwnerInfo}) + kInfoState), sizeof state);
  call(kWriteSetup, {owner});
  std::memcpy(reinterpret_cast<void*>(call(kInfoToWrite, {owner + kOwnerInfo}) + kInfoState), state, sizeof state);
  call(kInfoWritten, {owner + kOwnerInfo});

  for (uint64_t side = 0; side < 2; ++side)
    for (uint64_t buffer : kTeamInfo) Put(At<uint64_t>(At<uint64_t>(match + kInfoHolds + kInfoHoldStride * side) + kHeld) + buffer + kKeepersCounted, uint32_t(0));
  call(kSetupToMatch, {match, owner + kSetup});
  call(kPlanToMatch, {owner});
  Put(match + kMatchStep, kLoadMenAgain);
}

}  // namespace

bool PutTeams(PesCall call, uint32_t home, uint32_t away, bool roll) {
  const uint64_t database = At<uint64_t>(kDatabaseSlot), teams = At<uint64_t>(database + kMatchData) + kTeams;
  const uint64_t key[2] = {uint64_t(home) << kTeamShift, uint64_t(away) << kTeamShift};
  if (At<uint32_t>(At<uint64_t>(kMatchSlot) + kMatchStep) != kMatchRuns) return false;
  for (uint64_t k : key)
    if (!call(kFindTeam, {At<uint64_t>(database + kInstall), k})) return false;
  if (roll)
    for (uint64_t k : key) call(kRollCondition, {k, kAtRandom, 0, 0});
  ChooseTeams(call, teams, key);
  TellMatch(call, teams);
  return true;
}
