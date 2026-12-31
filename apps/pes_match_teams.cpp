#include "pes_match_teams.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

#include "pes/better_play.hpp"
#include "pes/officials/draw.hpp"
#include "pes_match_memory.hpp"
#include "pes_match_qsort.hpp"

using namespace pes_records;

namespace {

constexpr uint64_t kMatchData = 0x50, kTeams = 0x35960;
constexpr uint64_t kOwnerSlot = 0x1437F89E0, kOwnerState = 0x28, kOwnerMatch = 0x130;  // game_mode::MatchListener; its match::Match
constexpr uint8_t kOwnerIdle = 0;                             // 0x141FD5200: nothing loaded; the states after it load
constexpr uint64_t kOwnerCommand = 0x141FBFBC0, kCommandText = 0x10;  // (owner, context, message)
constexpr uint64_t kRollCondition = 0x141526F70;              // (key, 5: at random, 0, 0): the men's condition arrows, in the install's records
constexpr uint64_t kAtRandom = 5;
constexpr uint64_t kPutTeam = 0x141522C30;                    // (key, side, 0): team, formation and men from the install into the match's data
constexpr uint64_t kSetKit = 0x1414C2010, kSetKeeperKit = 0x1414C2020;  // (teams, side, kit)
constexpr uint32_t kKeeper = 1 << 7;                          // of a kit's key
constexpr uint64_t kTeam = 0x138, kKitColours = 0x5D8;        // of the teams: ten entries of 8 bytes, the kit's number above 4 bits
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
constexpr uint64_t kOfficials = 0x58;  // of the teams: five numbers, u32 each: the referee, his two assistants, two more for the scenes
// Where those setters leave them, and what the stadium menu's was left at (0x140C4F840; the environment above is made of it).
constexpr uint64_t kLevel = 0x18, kMinutes = 0x1C, kExtraTime = 0x2C, kShootOut = 0x2F, kSubstitutions = 0x31, kExtraSubstitutions = 0x32;
constexpr uint64_t kChosenStadium = 0x34, kChosenNight = 0x38, kChosenWeather = 0x3C, kChosenSeason = 0x44, kChosenGrass = 0x48, kChosenPitch = 0x4C;
// The owner makes the ball's number good in its state 8 (0x141FBA4FD): the default ball's for one the menu left open.
constexpr uint64_t kOwnerBall = 0x18EB8;
constexpr uint32_t kNoBall = 0xFFFF, kNoBallChosen = 0xFF00;
constexpr uint64_t kKits = 10;

// A kit of the team's by number, or its first.
uint64_t Kit(uint64_t teams, uint64_t side, uint64_t key, uint32_t number) {
  const uint64_t entries = teams + kTeam + kTeamStride * side + kKitColours;
  for (uint64_t i = 0; i < kKits; ++i)
    if (At<uint8_t>(entries + 8 * i) == number << 4 && !(At<uint8_t>(entries + 8 * i + 1) & 1)) return key | number;
  return key;
}

// Who plays with which pad, as PES's screen for choosing the sides leaves it: without that screen no pad has a side, and then nobody can press "on", for which
// the match waits after a goal before its scene (0x1404294C0). Pad 0 for home and pad 1 for away, as in the match these fields were read from.
// Whoever has a side keeps it. The table is copied into the match by 0x141FB9040.
void GivePads(uint64_t match_data) {
  constexpr uint64_t kPads = 0x3F308, kSides = 0x2C, kSide = 0x2D, kDevice = 0x45, kPlayer = 0x180, kFirst = 0x1B4;
  constexpr int kPadCount = 24;
  auto* pads = reinterpret_cast<uint8_t*>(match_data + kPads);
  for (int i = 0; i < kPadCount; ++i)
    if (pads[kSide + i]) return;
  pads[kSides] = 2;
  for (uint8_t i = 0; i < 2; ++i) pads[kSide + i] = i + 1, pads[kDevice + i] = i, pads[kPlayer + i] = i, pads[kFirst + i] = i;
}

}  // namespace

// The record of `id` in one of PES's tables, which are sorted by id and end with a zero one; 0 when it has none.
// ponytail: a linear walk, once a man; PES's own search when the men change every frame.
uint64_t Record(uint64_t table, uint64_t stride, uint32_t id) {
  for (uint64_t at = table;; at += stride)
    if (const uint32_t here = At<uint32_t>(at); here == id) return at;
    else if (here == 0 || here > id) return 0;
}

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

void ListTeams() {
  const uint64_t install = At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kInstall);
  for (uint64_t i = 0, record = install + kTable; i < At<uint32_t>(install + kCount); ++i, record += kTeamStride)
    std::printf("%u\t%s\n", At<uint32_t>(record) >> kTeamShift, reinterpret_cast<const char*>(record + kName));
}

namespace {

// FW, MF, DF of a team as the menus show them, 0 to 100 (0x141513CC0, 0x1415089E0): of its best men of a class, and of its keepers in the defence.
int Strength(PesCall call, uint64_t install, uint64_t team, uint32_t kind) {
  constexpr uint64_t kFindPlayer = 0x1414BB2A0, kPosition = 0x1414C66C0, kRating = 0x1414E2120;  // (install, key); (player, 0, out u32); (player, u32*, 2): u8
  constexpr uint64_t kBestOf = 0x14297FB78;                                                         // two rows of a byte a kind: how many of its best count
  constexpr uint64_t kSquadCount = 0x426, kSquadKeys = 0x14C, kDefence = 0;
  constexpr uint64_t kNobody = 0x14259BE2C, kLess = 0x142572348, kHalf = 0x142565600, kQuarter = 0x142592228;  // floats
  constexpr uint64_t kLeast = 0x14259BE34, kMost = 0x14253EE30, kFrom = 0x14259BE1C, kStretch = 0x142980D20;
  static const uint32_t overall = 13;
  std::vector<uint32_t> own, keepers;
  for (uint64_t i = 0; i < (At<uint16_t>(team + kSquadCount) & 0x7Fu); ++i) {
    const uint64_t man = call(kFindPlayer, {install, At<uint64_t>(team + kSquadKeys + 8 * i)});
    uint32_t position = 12;
    call(kPosition, {man, 0, reinterpret_cast<uint64_t>(&position)});
    const uint32_t of = position == 0 || position > 12 ? 3 : position < 4 ? 0 : position < 9 ? 1 : 2;  // 0x141513880
    if (of != kind && (of != 3 || kind != kDefence)) continue;
    (of == kind ? own : keepers).push_back(uint8_t(call(kRating, {man, reinterpret_cast<uint64_t>(&overall), 2})));
  }
  std::sort(own.rbegin(), own.rend());
  std::sort(keepers.rbegin(), keepers.rend());
  // The mean of the best n; for a man who is missing the last value again, less.
  const auto mean = [](const std::vector<uint32_t>& best, size_t n) {
    float sum = 0, last = 0;
    for (size_t i = 0; i < n; ++i) sum += last = i < best.size() ? float(best[i]) : last == 0 ? At<float>(kNobody) : last * At<float>(kLess);
    return sum / float(n);
  };
  const auto first = [](const std::vector<uint32_t>& best) { return best.empty() ? 0.f : float(best[0]); };
  const float several = mean(own, size_t(At<uint8_t>(kBestOf + kind)) + At<uint8_t>(kBestOf + 4 + kind));
  const float all = kind == kDefence ? (first(keepers) + mean(keepers, 2) + several + first(own)) * At<float>(kQuarter) : (first(own) + several) * At<float>(kHalf);
  const float shown = std::clamp(all, At<float>(kLeast), At<float>(kMost)) - At<float>(kFrom);
  return std::min(100, int(shown * At<float>(kStretch) + At<float>(kHalf)));
}

// Its stars, in halves (0x141519780, 0x140EA1A10).
int HalfStars(PesCall call, uint32_t key) {
  constexpr uint64_t kTeamRating = 0x141519780, kSteps = 0x1427D2C30, kStepCount = 8;
  const uint32_t of_all = 6;
  uint32_t unused = 0;
  const uint8_t rating = uint8_t(call(kTeamRating, {reinterpret_cast<uint64_t>(&key), reinterpret_cast<uint64_t>(&of_all), reinterpret_cast<uint64_t>(&unused)}));
  uint64_t step = 0;
  while (step < kStepCount && rating >= At<uint8_t>(kSteps + step)) ++step;
  return int(std::min<uint64_t>(10, step + 2));
}

}  // namespace

namespace {

// The install's tables the menus' lists are read from, and their fields.
constexpr uint64_t kOwnStadium = 0x294, kStadiumNumber = 4;
constexpr uint64_t kPlayers = 0x30, kPlayerName = 0x8, kPlayerHeight = 0x14D;  // the players 0x1414BC9A0 searches; cm over 100
constexpr uint64_t kDatabaseLooks = 0x60, kLooksTable = 0x50910;
constexpr uint64_t kPositions = 0x40, kCaptain = 0x251, kEleven = 11;          // the game plan's +0x1E4 and +0x215 (0x140AA9960)
constexpr uint64_t kStadiums = 0x18378A0, kStadiumCount = 0x183AB68, kStadiumStride = 0xC8;           // the stadiums 0x1414BB3C0 searches
constexpr uint64_t kRain = 0xC1, kSnow = 0xC2;                                                        // 0x14151D8C0, 0x14151D900

// "team NUMBER NAME KITS OWN_STADIUM FW,MF,DF,HALF_STARS"; a kit is NUMBER:COLOUR:COLOUR.
void ListTeamLines(PesCall call, uint64_t install) {
  for (uint64_t i = 0, record = install + kTable; i < At<uint32_t>(install + kCount); ++i, record += kTeamStride) {
    std::printf("team\t%u\t%s\t", At<uint32_t>(record) >> kTeamShift, reinterpret_cast<const char*>(record + kName));
    const char* between = "";
    for (uint64_t k = 0; k < kKits; ++k) {
      const uint64_t kit = record + kKitColours + 8 * k;
      if (At<uint8_t>(kit) & 0xF || At<uint8_t>(kit + 1) & 1) continue;  // an empty entry, or the keeper's
      std::printf("%s%u", between, At<uint8_t>(kit) >> 4);
      for (uint64_t colour = kit + 2; colour < kit + 8; colour += 3) std::printf(":%02x%02x%02x", At<uint8_t>(colour), At<uint8_t>(colour + 1), At<uint8_t>(colour + 2));
      between = ",";
    }
    std::printf("\t%u\t%d,%d,%d,%d\n", At<uint16_t>(record + kOwnStadium), Strength(call, install, record, 2), Strength(call, install, record, 1),
                Strength(call, install, record, 0), HalfStars(call, At<uint32_t>(record)));
  }
}

// "men TEAM CAPTAIN" and for each of the eleven "PLAYER SHIRT HEIGHT_cm LOOK NAME".
void ListLineUps(uint64_t database, uint64_t install) {
  const uint64_t looks = At<uint64_t>(database + kDatabaseLooks) + kLooksTable;
  std::unordered_map<uint32_t, uint64_t> formations;
  for (uint64_t i = 0, record = install + kFormations; i < At<uint32_t>(install + kFormationCount); ++i, record += kFormationStride)
    formations.emplace(At<uint32_t>(record + kFormationTeam), record);
  for (uint64_t i = 0, record = install + kTable; i < At<uint32_t>(install + kCount); ++i, record += kTeamStride) {
    const auto formation = formations.find(At<uint32_t>(record) >> kTeamShift);
    if (formation == formations.end()) continue;
    // By position, as PES's match menu lists them (0x140AA9960): ucrtbase's qsort over the eleven places, comparing their positions (0x140AA5FD0).
    std::array<uint8_t, kEleven> places;
    std::iota(places.begin(), places.end(), uint8_t(0));
    const auto position = [&](int64_t i) { return int(At<uint8_t>(formation->second + kPositions + places[size_t(i)])); };
    ucrt::Qsort(
        kEleven, [&](int64_t a, int64_t b) { return position(a) - position(b); }, [&](int64_t a, int64_t b) { std::swap(places[size_t(a)], places[size_t(b)]); });
    const auto in_squad = [&](uint8_t place) { return At<uint8_t>(formation->second + kLineUp + place); };
    const auto captain = std::find_if(places.begin(), places.end(), [&](uint8_t place) { return in_squad(place) == At<uint8_t>(formation->second + kCaptain); });
    std::printf("men\t%u\t%d", formation->first, captain == places.end() ? 255 : int(captain - places.begin()));
    for (const uint8_t place : places) {
      const uint32_t man = At<uint32_t>(record + kSquad + 8 * uint64_t(in_squad(place)) + 4);
      const uint64_t look = Record(looks, pes::kLookBytes, man), player = Record(install + kPlayers, kPlayerStride, man);
      std::printf("\t%u %u %u ", man, At<uint16_t>(record + kShirts + 2 * uint64_t(in_squad(place))), player ? 100u + At<uint8_t>(player + kPlayerHeight) : 180u);
      for (uint64_t byte = 0; look && byte < pes::kLookBytes; ++byte) std::printf("%02x", At<uint8_t>(look + byte));
      std::printf("%s %s", look ? "" : "-", player ? reinterpret_cast<const char*>(player + kPlayerName) : "");
    }
    std::printf("\n");
  }
}

// "stadium NUMBER HAS_RAIN HAS_SNOW"
void ListStadiums(uint64_t install) {
  for (uint64_t i = 0, record = install + kStadiums; i < At<uint32_t>(install + kStadiumCount); ++i, record += kStadiumStride)
    std::printf("stadium\t%u\t%d\t%d\n", At<uint16_t>(record + kStadiumNumber), At<uint8_t>(record + kRain) != 0, At<uint8_t>(record + kSnow) != 0);
}

// "setting NAME VALUE": what PES's menus were left at.
void ListLeftSettings(uint64_t teams) {
  const std::pair<const char*, uint32_t> left_at[] = {
      {"level", At<uint32_t>(teams + kLevel)}, {"minutes", At<uint8_t>(teams + kMinutes)}, {"injuries", At<uint8_t>(teams + kInjuries)},
      {"extra-time", At<uint8_t>(teams + kExtraTime)}, {"shoot-out", At<uint8_t>(teams + kShootOut)}, {"substitutions", At<uint8_t>(teams + kSubstitutions)},
      {"extra-substitutions", At<uint8_t>(teams + kExtraSubstitutions)}, {"home-condition", At<uint32_t>(teams + kCondition)},
      {"away-condition", At<uint32_t>(teams + kCondition + 4)}, {"stadium", At<uint16_t>(teams + kChosenStadium)}, {"ball", At<uint16_t>(teams + kBall)},
      {"night", At<uint32_t>(teams + kChosenNight)}, {"weather", At<uint32_t>(teams + kChosenWeather)}, {"season", At<uint32_t>(teams + kChosenSeason)},
      {"grass", At<uint32_t>(teams + kChosenGrass)}, {"pitch", At<uint32_t>(teams + kChosenPitch)}};
  for (const auto& [name, value] : left_at) std::printf("setting\t%s\t%u\n", name, value);
}

}  // namespace

void ListForMenus(PesCall call) {
  const uint64_t database = At<uint64_t>(kDatabaseSlot), install = At<uint64_t>(database + kInstall), teams = At<uint64_t>(database + kMatchData) + kTeams;
  ListTeamLines(call, install);
  ListLineUps(database, install);
  ListStadiums(install);
  ListLeftSettings(teams);
}

bool NoMatchStands() {
  const uint64_t owner = At<uint64_t>(kOwnerSlot);
  return owner && At<uint8_t>(owner + kOwnerState) == kOwnerIdle && !At<uint64_t>(owner + kOwnerMatch);
}

// PES's game plan of the match, made anew from the teams just put. Loading fills it only when there is none (0x141FE3A31), and PES's own start leaves the
// one of the menu's first two teams; PES's menu fills it again itself once the teams are chosen (0x140AA52F4).
void RefillPlan(PesCall call) {
  constexpr uint64_t kPlan = 0x1436F38A0, kFill = 0x1408E3ED0, kMode = 0x8, kChanged = 0xC;
  constexpr uint32_t kBeforeAMatch = 2;
  const uint64_t plan = At<uint64_t>(kPlan);
  if (!plan) return;
  Store(plan + kMode, kBeforeAMatch);
  Store(plan + kChanged, uint8_t(0));
  call(kFill, {plan});
}

namespace {

// One side of the next match: its men's condition, team, formation, men and kits.
void PutSide(PesCall call, uint64_t teams, uint64_t side, uint64_t key, const MatchSettings& settings, bool roll) {
  const uint32_t condition = (side ? settings.away_condition : settings.home_condition).value_or(kAtRandom);
  if (roll) call(kRollCondition, {key, condition, 0, 0});
  Store(teams + kCondition + 4 * side, condition);
  call(kPutTeam, {key, side, 0});
  // ponytail: the first kits unless asked; PES's menu chooses others when the two are alike.
  call(kSetKit, {teams, side, Kit(teams, side, key, (side ? settings.away_kit : settings.home_kit).value_or(0))});
  call(kSetKeeperKit, {teams, side, key | kKeeper});
}

bool g_all_styles = false, g_freehand = false;

// What was asked of the match itself; what was not stays as PES left it.
void ApplySettings(PesCall call, uint64_t teams, const MatchSettings& settings) {
  const auto set = [&](uint64_t setter, const std::optional<uint32_t>& value) {
    if (value) call(setter, {teams, *value});
  };
  const auto store = [&](uint64_t at, const std::optional<uint32_t>& value) {
    if (value) Store(teams + at, *value);
  };
  set(kSetMinutes, settings.minutes);
  set(kSetExtraTime, settings.extra_time);
  set(kSetShootOut, settings.shoot_out);
  store(kEnvironment + kStadium, settings.stadium);
  store(kEnvironment + kNight, settings.night);
  store(kEnvironment + kWeather, settings.weather);
  store(kEnvironment + kSeason, settings.season);
  store(kEnvironment + kGrass, settings.grass);
  store(kEnvironment + kPitch, settings.pitch);
  set(kSetLevel, settings.level);
  set(kSetSubstitutions, settings.substitutions);
  set(kSetExtraSubstitutions, settings.extra_substitutions);
  if (settings.ball) Store(teams + kBall, uint16_t(*settings.ball));
  if (settings.injuries) Store(teams + kInjuries, uint8_t(*settings.injuries));
  g_all_styles = settings.all_styles.value_or(0) != 0;
  SetFreehand(settings.freehand.value_or(0) != 0);
  pes::better_play::g_steps = settings.better_play.value_or(0);
}

}  // namespace

bool AllStylesCount() { return g_all_styles; }
bool Freehand() { return g_freehand; }
void SetFreehand(bool on) { g_freehand = on; }

void SeedProgram(uint64_t seed) {
  constexpr uint64_t kSlot = 0x1437066A8;
  const uint32_t start[] = {uint32_t(seed), 362436069, 521288629, 88675123};  // the other three words of an xorshift128
  if (const uint64_t generator = At<uint64_t>(kSlot)) std::memcpy(reinterpret_cast<void*>(generator), start, sizeof start);
}

namespace {
uint64_t Teams() { return At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kMatchData) + kTeams; }
}  // namespace

uint32_t MatchLevel() { return At<uint32_t>(Teams() + kLevel); }

MatchSettings SettingsInUse(const MatchSettings& asked) {
  const uint64_t teams = Teams(), environment = teams + kEnvironment;
  MatchSettings used = asked;
  used.minutes = At<uint8_t>(teams + kMinutes);
  used.extra_time = At<uint8_t>(teams + kExtraTime);
  used.shoot_out = At<uint8_t>(teams + kShootOut);
  used.stadium = At<uint32_t>(environment + kStadium);
  used.night = At<uint32_t>(environment + kNight);
  used.weather = At<uint32_t>(environment + kWeather);
  used.season = At<uint32_t>(environment + kSeason);
  used.grass = At<uint32_t>(environment + kGrass);
  used.pitch = At<uint32_t>(environment + kPitch);
  used.level = At<uint32_t>(teams + kLevel);
  used.substitutions = At<uint8_t>(teams + kSubstitutions);
  used.extra_substitutions = At<uint8_t>(teams + kExtraSubstitutions);
  // PES's marks for "no ball chosen" are the top numbers (0xFFFD in its own start): then none is named, and PES chooses as it did.
  if (const uint16_t ball = At<uint16_t>(teams + kBall); ball < kNoBallChosen) used.ball = ball;
  used.injuries = At<uint8_t>(teams + kInjuries);
  used.all_styles = AllStylesCount();
  used.freehand = Freehand();
  used.better_play = pes::better_play::g_steps;
  used.home_condition = At<uint32_t>(teams + kCondition);
  used.away_condition = At<uint32_t>(teams + kCondition + 4);
  used.home_kit = asked.home_kit.value_or(0);
  used.away_kit = asked.away_kit.value_or(0);
  return used;
}

std::array<uint32_t, 3> Officials() { return At<std::array<uint32_t, 3>>(Teams() + kOfficials); }
void SetOfficials(const std::array<uint32_t, 3>& officials) { Store(Teams() + kOfficials, officials); }
void AppointOfficials(const MatchSettings& settings, uint64_t seed) {
  const auto asked = [](std::optional<uint32_t> id) { return id && *id <= pes::kOfficialCount ? *id : pes::kRandomOfficial; };
  Store(Teams() + kOfficials, pes::ChooseOfficials(seed, {asked(settings.referee), asked(settings.assistant_1), asked(settings.assistant_2)}));
}

bool PutTeams(PesCall call, uint32_t home, uint32_t away, const MatchSettings& settings, bool roll) {
  if (settings.condition_seed) SeedProgram(*settings.condition_seed), roll = true;
  const uint64_t database = At<uint64_t>(kDatabaseSlot), teams = At<uint64_t>(database + kMatchData) + kTeams;
  const uint64_t key[2] = {uint64_t(home) << kTeamShift, uint64_t(away) << kTeamShift};
  for (uint64_t k : key)
    if (!call(kFindTeam, {At<uint64_t>(database + kInstall), k})) return false;
  for (uint64_t side = 0; side < 2; ++side) PutSide(call, teams, side, key[side], settings, roll);
  RefillPlan(call);
  GivePads(At<uint64_t>(database + kMatchData));
  ApplySettings(call, teams, settings);
  return true;
}

// In the menus the owner takes no match until "match_enable" has set its byte 0xD5; after a match it still stands.
void StartMatch(PesCall call) {
  struct {
    uint64_t head[2] = {};
    char text[16] = {};
  } message;
  static_assert(offsetof(decltype(message), text) == kCommandText);
  for (const char* command : {"match_enable", "match_start"}) {
    std::strcpy(message.text, command);
    call(kOwnerCommand, {At<uint64_t>(kOwnerSlot), 0, reinterpret_cast<uint64_t>(&message)});
  }
}
