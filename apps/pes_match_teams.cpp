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
constexpr uint64_t kTeam = 0x138, kTeamStride = 0x690, kKitColours = 0x5D8;  // of the teams: ten entries of 8 bytes, the kit's number above 4 bits
// The setters PES's menu of match settings calls (0x140AD6270), all (teams, value): 0x141FC35B0 makes the running match's settings of these.
constexpr uint64_t kSetMinutes = 0x1414C1D00, kSetExtraTime = 0x140A59F80, kSetShootOut = 0x1414C1E30;
// The match's environment, a part of the teams' record; the owner copies it in its state 6 (0x1414C07B0). Stadium, night and rain in this order go
// into the names of the stadium's files (0x141ED2F60).
constexpr uint64_t kEnvironment = 0x70, kStadium = 0x00, kNight = 0x04, kWeather = 0x08;
// Its season, grass and pitch, as PES's stadium menu leaves them there (0x140C4F0F0).
constexpr uint64_t kSeason = 0x0C, kGrass = 0x74, kPitch = 0x78;
// The rest of what the menu of match settings writes (0x140AD6270). Ball and injuries by address: their setters run Denuvo's code (0x1414C1BA0, 0x1414C1CA0),
// the getters are plain (0x1414C0AB0, 0x1414C1980).
constexpr uint64_t kSetLevel = 0x1421B29B0, kSetSubstitutions = 0x140E29980, kSetExtraSubstitutions = 0x1414C1D20;
constexpr uint64_t kBall = 0x36, kInjuries = 0x1D, kCondition = 0x130;  // u16; u8; u32 a side
// The owner makes the ball's number good in its state 8 (0x141FBA4FD): the default ball's for one the menu left open.
constexpr uint64_t kOwnerBall = 0x18EB8;
constexpr uint32_t kNoBall = 0xFFFF;

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

template <class T>
void PutAs(uint64_t va, uint32_t v) {
  const T narrow = T(v);
  std::memcpy(reinterpret_cast<void*>(va), &narrow, sizeof narrow);
}

void Put(uint64_t va, uint32_t v) { PutAs<uint32_t>(va, v); }

// A kit of the team's by number, or its first.
uint64_t Kit(uint64_t teams, uint64_t side, uint64_t key, uint32_t number) {
  const uint64_t entries = teams + kTeam + kTeamStride * side + kKitColours;
  for (uint64_t i = 0; i < 10; ++i)
    if (At<uint8_t>(entries + 8 * i) == number << 4 && !(At<uint8_t>(entries + 8 * i + 1) & 1)) return key | number;
  return key;
}

}  // namespace

std::optional<uint32_t>* Setting(MatchSettings& settings, std::string_view name) {
  for (const SettingName& s : kSettingNames)
    if (name == s.name) return &(settings.*s.value);
  return nullptr;
}

void Update(MatchSettings& settings, const MatchSettings& with) {
  for (const SettingName& s : kSettingNames)
    if (with.*s.value) settings.*s.value = with.*s.value;
}

void ReadSurroundings(pes::MatchFrame& frame) {
  const uint64_t owner = At<uint64_t>(kOwnerSlot), environment = At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kMatchData) + kTeams + kEnvironment;
  frame.ball_id = owner && At<uint64_t>(owner + kOwnerMatch) ? At<uint16_t>(owner + kOwnerBall) : kNoBall;
  frame.night = At<uint32_t>(environment + kNight), frame.weather = At<uint32_t>(environment + kWeather), frame.season = At<uint32_t>(environment + kSeason);
}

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

bool PutTeams(PesCall call, uint32_t home, uint32_t away, const MatchSettings& settings, bool roll) {
  const uint64_t database = At<uint64_t>(kDatabaseSlot), teams = At<uint64_t>(database + kMatchData) + kTeams;
  const uint64_t key[2] = {uint64_t(home) << kTeamShift, uint64_t(away) << kTeamShift};
  for (uint64_t k : key)
    if (!call(kFindTeam, {At<uint64_t>(database + kInstall), k})) return false;
  for (uint64_t side = 0; side < 2; ++side) {
    const uint32_t condition = (side ? settings.away_condition : settings.home_condition).value_or(kAtRandom);
    if (roll) call(kRollCondition, {key[side], condition, 0, 0});
    Put(teams + kCondition + 4 * side, condition);
    call(kPutTeam, {key[side], side, 0});
    // ponytail: the first kits unless asked; PES's menu chooses others when the two are alike.
    call(kSetKit, {teams, side, Kit(teams, side, key[side], (side ? settings.away_kit : settings.home_kit).value_or(0))});
    call(kSetKeeperKit, {teams, side, key[side] | kKeeper});
  }
  if (settings.minutes) call(kSetMinutes, {teams, *settings.minutes});
  if (settings.extra_time) call(kSetExtraTime, {teams, *settings.extra_time});
  if (settings.shoot_out) call(kSetShootOut, {teams, *settings.shoot_out});
  if (settings.stadium) Put(teams + kEnvironment + kStadium, *settings.stadium);
  if (settings.night) Put(teams + kEnvironment + kNight, *settings.night);
  if (settings.weather) Put(teams + kEnvironment + kWeather, *settings.weather);
  if (settings.season) Put(teams + kEnvironment + kSeason, *settings.season);
  if (settings.grass) Put(teams + kEnvironment + kGrass, *settings.grass);
  if (settings.pitch) Put(teams + kEnvironment + kPitch, *settings.pitch);
  if (settings.level) call(kSetLevel, {teams, *settings.level});
  if (settings.substitutions) call(kSetSubstitutions, {teams, *settings.substitutions});
  if (settings.extra_substitutions) call(kSetExtraSubstitutions, {teams, *settings.extra_substitutions});
  if (settings.ball) PutAs<uint16_t>(teams + kBall, *settings.ball);
  if (settings.injuries) PutAs<uint8_t>(teams + kInjuries, *settings.injuries);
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
