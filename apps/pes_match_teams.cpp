#include "pes_match_teams.hpp"

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {

constexpr uint64_t kDatabaseSlot = 0x143705E10, kInstall = 0x48, kMatchData = 0x50, kTeams = 0x35960;
constexpr uint64_t kOwnerSlot = 0x1437F89E0, kOwnerState = 0x28, kOwnerMatch = 0x130;  // game_mode::MatchListener; its match::Match
constexpr uint8_t kOwnerIdle = 0;                             // 0x141FD5200: nothing loaded; the states after it load
constexpr uint64_t kOwnerCommand = 0x141FBFBC0, kCommandText = 0x10;  // (owner, context, message)
constexpr uint64_t kFindTeam = 0x1414BCA80;                   // (install, key): its record or 0
constexpr uint64_t kRollCondition = 0x141526F70;              // (key, 5: at random, 0, 0): the men's condition arrows, in the install's records
constexpr uint64_t kAtRandom = 5;
constexpr uint64_t kPutTeam = 0x141522C30;                    // (key, side, 0): team, formation and men from the install into the match's data
constexpr uint64_t kSetKit = 0x1414C2010, kSetKeeperKit = 0x1414C2020;  // (teams, side, kit)
constexpr int kTeamShift = 14;                                // a team's key, and a kit's: the team's number above 14 bits
constexpr uint32_t kKeeper = 1 << 7;                          // of a kit's key

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

}  // namespace

void ListTeams() {  // the table 0x1414BCA80 searches
  constexpr uint64_t kTable = 0xADF4BC, kCount = 0xD0BCEC, kStride = 0x690, kName = 4;
  const uint64_t install = At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kInstall);
  for (uint64_t i = 0, record = install + kTable; i < At<uint32_t>(install + kCount); ++i, record += kStride)
    std::printf("%u\t%s\n", At<uint32_t>(record) >> kTeamShift, reinterpret_cast<const char*>(record + kName));
}

bool NoMatchStands() {
  const uint64_t owner = At<uint64_t>(kOwnerSlot);
  return owner && At<uint8_t>(owner + kOwnerState) == kOwnerIdle && !At<uint64_t>(owner + kOwnerMatch);
}

bool PutTeams(PesCall call, uint32_t home, uint32_t away, bool roll) {
  const uint64_t database = At<uint64_t>(kDatabaseSlot), teams = At<uint64_t>(database + kMatchData) + kTeams;
  const uint64_t key[2] = {uint64_t(home) << kTeamShift, uint64_t(away) << kTeamShift};
  for (uint64_t k : key)
    if (!call(kFindTeam, {At<uint64_t>(database + kInstall), k})) return false;
  for (uint64_t side = 0; side < 2; ++side) {
    if (roll) call(kRollCondition, {key[side], kAtRandom, 0, 0});
    call(kPutTeam, {key[side], side, 0});
    // ponytail: the first kits; PES's menu chooses others when the two are alike.
    call(kSetKit, {teams, side, key[side]});
    call(kSetKeeperKit, {teams, side, key[side] | kKeeper});
  }
  return true;
}

void StartMatch(PesCall call) {
  static const struct {
    uint64_t head[2] = {};
    char text[12] = "match_start";
  } message;
  static_assert(offsetof(decltype(message), text) == kCommandText);
  call(kOwnerCommand, {At<uint64_t>(kOwnerSlot), 0, reinterpret_cast<uint64_t>(&message)});
}
