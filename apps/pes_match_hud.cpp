// What PES's HUD would show: the scoreboard, the two sides' radar, plates and name tags (docs/ports/pes-port-MatchHud.md).
#include <cstring>

#include "pes_match_addresses.hpp"
#include "pes_match_frame.hpp"
#include "pes_match_process.hpp"

namespace {

constexpr uint64_t kMenuSlot = 0x1436F9B38, kMenuShortNames = 0x90, kMenuNameStride = 0x20, kMenuScreens = 0x58;  // the menu system's object
constexpr uint64_t kScreenRecord = 0x1818, kScreenPlates = 0x11A8;  // match2D::Screen::Manager: the record its screens read; the two NamePlates
constexpr uint64_t kRadarShown = 0x00, kPlateState = 0x4F0, kPlateStride = 0x3C, kPlateCard = 0x18, kPlateBlocks = 0x858, kPlateBlockStride = 0x44;
constexpr uint64_t kAttackLevel = 0x57C, kAttackStride = 0x10, kTactics = 0x598, kTacticsStride = 0x128, kTacticStride = 0x48;
constexpr uint64_t kScoreShown = 0x9C, kScore = 0x9E, kClock = 0xA0, kIsOver = 0xA4, kCards = 0xB0, kAddedShown = 0x114, kAdded = 0x118, kOver = 0x11C,
                   kLongExtraTime = 0x2DA8;
constexpr uint64_t kPlateStamina = 0x19, kPalette = 0x1434C08D0;  // 0x1420E1610: which of PES's colours the gauge has, 4 bytes each
constexpr uint32_t kStaminaLow = 0x10, kColourLow = 0x3B, kColourHigh = 0x3E;
// The name over the man in control (0x1420DD3E0, 0x1420DC6A0): model2D::ModelCursorName and its node for each side.
// ModelCursorName's nodes (0x1420DC530): at +0xA0 one for each of the men 0 to 11 and at +0x100 one for each side's cursor; a node
// with a name up has its byte +0x18 set. Its places are window pixels: the record's +0xCF4 is how many of those one pixel of
// PES's 1920 x 1080 stage is (0x1420DC6A0).
constexpr uint64_t kScreenCursorName = 0x1248, kManNameNodes = 0xA0, kCursorNameNodes = 0x100, kNodeMiddle = 0x2C, kNodeUp = 0x18;
constexpr uint64_t kControlShown = 0x4B0, kControlStride = 0x20, kManCursors = 0x1B0, kManCursorStride = 0x20, kManCursorSide = 4;
constexpr uint64_t kStageScale = 0xCF4, kScreenCursors = 0x1228;
constexpr uint64_t kPooledMen = 12;
constexpr uint64_t kInfoSceneStands = 0x177F, kInfoNoNames = 0x1777, kNamesOff = 0x13016;
constexpr uint64_t kPlateTeam = 0x50, kPlateNumber = 0xB0, kPlateName = 0xB8;  // match2D::NamePlate: what it shows; the name is a std::string
constexpr uint64_t kLicence = 0x1437F965C, kPesOwnScoreboard = 0x1437F968A;
constexpr uint64_t kTeamsKits = 0x120, kTeamsFirst = 0x138, kTeamStride = 0x690, kTeamKitColours = 0x5D8;
constexpr uint64_t kRadarChoice = 0x1300E, kRadarColours = 0x1437065E0;  // the user's colour for each side; PES's ten colours, 4 floats each
constexpr int kColourChoices = 10;

// The shown colours of a team's kit, as 0x1414C3A80 picks them: the entry of the team's ten that carries the chosen kit's three numbers.
void ReadKitColours(uint64_t teams, int side, uint8_t (&colour)[2][3]) {
  const uint32_t kit = At<uint32_t>(teams + kTeamsKits + 4 * uint64_t(side));
  const uint64_t entries = teams + kTeamsFirst + kTeamStride * uint64_t(side) + kTeamKitColours;
  uint64_t found = entries;
  for (uint64_t i = 0; i < 10; ++i) {
    const uint8_t kind = At<uint8_t>(entries + 8 * i), half = At<uint8_t>(entries + 8 * i + 1);
    if ((kind & 0xFu) == ((kit >> 9) & 0x1F) && (half & 1u) == ((kit >> 7) & 3) && uint32_t(kind >> 4) == (kit & 0x7F)) {
      found = entries + 8 * i;
      break;
    }
  }
  std::memcpy(colour, reinterpret_cast<const void*>(found + 2), sizeof colour);
}
constexpr uint64_t kTacticSlots = 4;

void ReadScoreboard(uint64_t record, uint64_t info, pes::MatchHud& out) {
  out.licence = At<uint8_t>(kPesOwnScoreboard) ? 0 : At<uint32_t>(kLicence);
  out.period = At<uint32_t>(info + kInfoPeriod);
  out.clock = At<float>(record + kClock);
  out.over = At<float>(record + kOver);
  out.added = At<float>(record + kAdded);
  out.is_over = At<uint8_t>(record + kIsOver);
  out.added_shown = At<uint8_t>(record + kAddedShown);
  out.long_extra_time = At<uint8_t>(record + kLongExtraTime);
  out.score_shown = At<uint8_t>(record + kScoreShown);
  out.radar_shown = At<uint8_t>(record + kRadarShown);
}

// The radar's colour of a side: the user's choice of PES's ten, else the kit's.
void ReadRadarColour(uint64_t data, int side, pes::MatchHud& out) {
  const int choice = At<uint8_t>(data + kRadarChoice + uint64_t(side));
  if (choice > 0 && choice < kColourChoices)
    std::memcpy(out.radar_colour[side], reinterpret_cast<const void*>(kRadarColours + 16 * uint64_t(choice)), sizeof out.radar_colour[side]);
  else  // ponytail: PES's 0x1415146D0 may choose another of the kit's colours when the two teams' are alike
    for (int c = 0; c < 4; ++c) out.radar_colour[side][c] = c < 3 ? float(out.team_colour[side][0][c]) / 255.0f : 1.0f;
}

// The plate of the man a side controls: whether it is up, his card and stamina, the side's attack level and tactics.
void ReadPlate(uint64_t record, int side, pes::MatchHud& out) {
  const uint64_t s = uint64_t(side);
  const uint64_t state = record + kPlateState + kPlateStride * s,
                 blocks = record + kPlateBlocks + kPlateBlockStride * s;
  out.plate_shown[side] = At<uint8_t>(state) == 1 && !At<uint8_t>(blocks) && !At<uint8_t>(blocks + 1);  // 0x1420E7F10
  out.plate_card[side] = At<uint8_t>(state + kPlateCard);
  out.attack_level[side] = At<uint8_t>(record + kAttackLevel + kAttackStride * s);
  for (uint64_t t = 0; t < kTacticSlots; ++t) out.tactics[side] |= uint8_t((At<uint8_t>(record + kTactics + kTacticsStride * s + kTacticStride * t) != 0) << t);
  out.stamina[side] = At<uint8_t>(state + kPlateStamina);
  std::memcpy(out.stamina_colour[side], reinterpret_cast<const void*>(kPalette + 4 * (out.stamina[side] > kStaminaLow ? kColourHigh : kColourLow)), 4);
}

// The name over the man in control, on PES's stage. It is up on the side's own node, or else on the node of that man.
void ReadNameTag(uint64_t record, uint64_t tags, int side, pes::MatchHud& out) {
  const uint64_t s = uint64_t(side);
  if (!tags || !At<uint8_t>(record + kControlShown + kControlStride * s)) return;
  const auto up = [](uint64_t node) { return node && At<uint8_t>(node + kNodeUp); };
  uint64_t node = At<uint64_t>(tags + kCursorNameNodes + 8 * s);
  for (uint64_t man = 0; !up(node) && man < kPooledMen; ++man)
    if (At<uint32_t>(record + kManCursors + kManCursorStride * man + kManCursorSide) == s) node = At<uint64_t>(tags + kManNameNodes + 8 * man);
  const float scale = At<float>(record + kStageScale);
  if (!up(node) || !(scale > 0)) return;
  out.tag_shown[side] = 1;
  for (int axis = 0; axis < 2; ++axis) out.tag_place[side][axis] = At<float>(node + kNodeMiddle + 4 * uint64_t(axis)) / scale;
}

// The triangles over the men in control: ModelCursor (+0x1228) has a node a man at +0x98, the ones up as the names' are; a
// node's colour is four bytes at +0x44, its place as a name's.
void ReadMarkers(uint64_t record, uint64_t cursors, pes::MatchHud& out) {
  constexpr uint64_t kMarkerNodes = 0x98, kNodeColour = 0x44, kNodes = 22;
  const float scale = At<float>(record + kStageScale);
  if (!cursors || !(scale > 0)) return;
  for (uint64_t i = 0; i < kNodes && out.markers < 2; ++i) {
    const uint64_t node = At<uint64_t>(cursors + kMarkerNodes + 8 * i);
    if (!node || !At<uint8_t>(node + kNodeUp)) continue;
    for (int axis = 0; axis < 2; ++axis) out.marker_place[out.markers][axis] = At<float>(node + kNodeMiddle + 4 * uint64_t(axis)) / scale;
    std::memcpy(out.marker_colour[out.markers], reinterpret_cast<const void*>(node + kNodeColour), sizeof out.marker_colour[0]);
    ++out.markers;
  }
}

// The two plates themselves, which go by their place on the screen: whose each is, and the number and name on it.
void ReadNamePlates(uint64_t screens, pes::MatchHud& out) {
  for (uint64_t p = 0; p < 2; ++p) {  // the plates themselves go by their place on the screen
    const uint64_t plate = At<uint64_t>(screens + kScreenPlates + 8 * p);
    if (!plate) continue;
    const uint32_t team = At<uint32_t>(plate + kPlateTeam) & 1;
    out.plate_team[p] = uint8_t(team);
    out.plate_number[team] = At<int32_t>(plate + kPlateNumber);
    CopyText(plate + kPlateName, out.plate_name[team], sizeof out.plate_name[team]);
  }
}

}  // namespace

void ReadHud(pes::MatchHud& out) {
  out = {};
  const uint64_t menu = At<uint64_t>(kMenuSlot), screens = menu ? At<uint64_t>(menu + kMenuScreens) : 0;
  if (!screens) return;
  const uint64_t record = screens + kScreenRecord;
  const uint64_t info = At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameMatchInfo) + kInfoBlock) + kBlockHeader;
  ReadScoreboard(record, info, out);
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams), teams = data + kTeams;
  const uint64_t tags = At<uint64_t>(screens + kScreenCursorName);
  const bool names = tags && !At<uint8_t>(info + kInfoSceneStands) && !At<uint8_t>(info + kInfoNoNames) && At<uint8_t>(data + kNamesOff) != 1;
  for (int side = 0; side < 2; ++side) {
    const uint64_t s = uint64_t(side);
    out.score[side] = At<uint8_t>(record + kScore + s);
    out.cards[side] = At<uint8_t>(record + kCards + s);
    ReadKitColours(teams, side, out.team_colour[side]);
    CopyText(menu + kMenuShortNames + kMenuNameStride * s, out.team_name[side], sizeof out.team_name[side]);
    ReadRadarColour(data, side, out);
    ReadPlate(record, side, out);
    ReadNameTag(record, names ? tags : 0, side, out);
  }
  ReadNamePlates(screens, out);
  ReadMarkers(record, At<uint64_t>(screens + kScreenCursors), out);
}
