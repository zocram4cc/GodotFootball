// Who the men are and how they are dressed: numbers, names, appearances, kits (docs/ports/pes-port-MatchPeople.md).
#include <cstdio>
#include <cstring>

#include "pes_match_frame.hpp"
#include "pes_match_process.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_teams.hpp"

namespace {

// How the men are dressed (docs/ports/pes-port-MatchPeople.md).
constexpr uint64_t kUniformSlot = 0x1437F5C08, kUniformImpl = 0x8;           // draw::util::Uniform*, its Impl*
constexpr uint64_t kUniformKits = 0x10, kUniformCompetitions = 0x20;         // Impl: four kit ids; the two teams' competition codes
constexpr uint64_t kOfficialColours = 0x1437F4868, kColoursOwner = 0x8, kColoursMap = 0x28;  // RefereeColor.bin as std::map<category, colours>
constexpr uint64_t kNodeKey = 0x1C, kNodeValue = 0x20;                                            // in a node of that map
constexpr uint64_t kOfficialKitPick = 0x14152B2C0;                           // (colours): which of them stands out best from both teams' shirts
constexpr const char* kOfficialKitPath = "common/character0/model/character/uniform/team/referee/referee";
constexpr uint64_t kDatabaseSlot = 0x143705E10;                              // the edit data: +0x48 players and teams, +0x60 appearances
constexpr uint64_t kDatabasePlayers = 0x48, kPlayersTable = 0x30, kPlayerStride = 0x17C, kPlayerPrintName = 0x45, kPrintNameMax = 61;
constexpr uint64_t kDatabaseLooks = 0x60, kLooksTable = 0x50910;
constexpr uint64_t kManNumber = 0x7C;                                        // match::Player: shirt number
// The match's copy of the teams (docs/re/pes-re-pitch-people.md 5): a record's key (team number above 14 bits) and, at +0x444,
// its two colours. The slogan sets are two of its environment's numbers, 3 and 3 in every capture read: INF, their writer
// is not traced; a match whose banners show another set would settle it.
constexpr uint64_t kDatabaseMatch = 0x50, kMatchTeams = 0x35960, kTeamRecord = 0x138, kTeamRecordStride = 0x690, kTeamColours = 0x444;
constexpr uint64_t kSlogans = 0x70 + 0x4C;
constexpr int kTeamShift = 14;

// The officials' kit category of a competition, and its tag in the config's name (0x141EA2160; tags at 0x14351E460).
struct KitCategory { uint32_t key; const char* tag; };
KitCategory CategoryOf(uint32_t competition) {
  switch (competition) {
    case 5: return {1, "_LB_"};
    case 6: case 7: return {5, "_SDA_"};
    case 8: return {4, "_ACL_"};
    case 0x21: return {7, "_EU_"};
    default: return {0, "_DEF_"};
  }
}

uint64_t ColoursOf(uint32_t category) {
  const uint64_t head = At<uint64_t>(At<uint64_t>(At<uint64_t>(kOfficialColours) + kColoursOwner) + kColoursMap);
  for (uint64_t node = At<uint64_t>(head + kNodeParent); !At<uint8_t>(node + kNodeIsNil);) {
    const uint32_t key = At<uint32_t>(node + kNodeKey);
    if (key == category) return node + kNodeValue;
    node = At<uint64_t>(node + (category < key ? kNodeLeft : kNodeRight));
  }
  return 0;
}

// The officials' kit, as 0x141EA2160 names it. PES keeps only the files it loaded, so its pick runs again here.
void ReadOfficialKit(uint64_t uniform, char (&out)[sizeof(pes::MatchPeople::official_kit)]) {
  const uint32_t home = At<uint32_t>(uniform + kUniformCompetitions), away = At<uint32_t>(uniform + kUniformCompetitions + 4);
  KitCategory category = CategoryOf(home == away ? home : ~0u);
  uint64_t colours = ColoursOf(category.key);
  if (!colours) category = CategoryOf(~0u), colours = ColoursOf(category.key);
  int pick = 0;
  if (colours) {
    Run({kOfficialKitPick, colours, 0});
    pick = int(uint32_t(g_cpu.gpr[RAX]));
  }
  std::snprintf(out, sizeof out, "%s%s%d.bin", kOfficialKitPath, category.tag, pick + 1);
}

}  // namespace

void ReadPeople(const pes::MatchFrame& frame, pes::MatchPeople& out) {
  static uint32_t known[pes::kMatchPlayers] = {};
  const uint64_t uniform = At<uint64_t>(At<uint64_t>(kUniformSlot) + kUniformImpl), database = At<uint64_t>(kDatabaseSlot);
  const auto* kits = reinterpret_cast<const void*>(uniform + kUniformKits);
  if (!out.official_kit[0] || std::memcmp(out.kit, kits, sizeof out.kit)) {  // the officials' goes by the teams' shirts: a new match, a new pick
    std::memcpy(out.kit, kits, sizeof out.kit);
    ReadOfficialKit(uniform, out.official_kit);
  }
  const uint64_t teams = At<uint64_t>(database + kDatabaseMatch) + kMatchTeams;
  for (int side = 0; side < 2; ++side) {
    const uint64_t record = teams + kTeamRecord + kTeamRecordStride * uint64_t(side);
    out.team[side] = At<uint32_t>(record) >> kTeamShift;
    std::memcpy(out.banner_colour[side], reinterpret_cast<const void*>(record + kTeamColours), sizeof out.banner_colour[side]);
    out.banner_slogans[side] = At<uint32_t>(teams + kSlogans + 4 * uint64_t(side));
  }
  for (int i = 0; i < pes::kMatchPlayers; ++i) {
    const uint32_t id = frame.men[i].id;
    if (id == known[i]) continue;
    known[i] = id;
    if (!id) continue;  // nobody there: a match being loaded sets its men up one after the other
    out.number[i] = At<uint32_t>(At<uint64_t>(kMenSlots + 8 * uint64_t(i)) + kManNumber);
    for (const pes::CoachMan& man : frame.coach[i / pes::kOnPitch].man)  // a man who comes on is in a scene before he is in the match
      if (man.id == id) out.number[i] = man.shirt;
    std::memset(out.name[i], 0, sizeof out.name[i]);
    std::memset(out.look[i], 0, sizeof out.look[i]);
    if (const uint64_t player = Record(At<uint64_t>(database + kDatabasePlayers) + kPlayersTable, kPlayerStride, id))
      std::strncpy(out.name[i], Text(player + kPlayerPrintName), kPrintNameMax);
    if (const uint64_t look = Record(At<uint64_t>(database + kDatabaseLooks) + kLooksTable, sizeof out.look[i], id))
      std::memcpy(out.look[i], reinterpret_cast<const void*>(look), sizeof out.look[i]);
  }
}
