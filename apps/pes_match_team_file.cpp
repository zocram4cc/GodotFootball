#include "pes_match_team_file.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "pes/editsave.hpp"
#include "pes_match_abilities.hpp"
#include "pes_match_memory.hpp"

using namespace pes_records;

namespace {

// PES's own functions, as it fills its tables from an EDIT save (0x141EF7C60).
constexpr uint64_t kBlankPlayer = 0x140A9FD00, kBlankTeam = 0x1414C59F0, kBlankFormation = 0x1414C5FF0;  // (record)
constexpr uint64_t kPutPlayer = 0x1414BC3C0, kPutFormation = 0x1414BC270;  // (install, record): in place of the one with its key, or into its place
constexpr uint64_t kLoadPlayer = 0x141EF8660;  // (-, save entry, 0): the entry into the player of its number, his looks into the looks table

constexpr uint64_t kPlayerKey = 0x2C;   // of a player: 8 bytes, the number the upper 4
constexpr uint64_t kShortName = 0x4A;   // of a team: three letters and a 0 (0x141F11EA7)
constexpr uint64_t kNameRoom = 0x46, kShortRoom = 4;
constexpr uint64_t kSquadSize = 0x426;  // of a team: 7 bits
constexpr size_t kSquadRoom = 40;
// PES's room for teams, from the loop that writes them out (0x141EF65C0).
constexpr uint32_t kTeamRoom = 750;
// The formation record from +0x40 on is a save's tactics record from +4 on (docs/re/pes-re-formation-record.md).
constexpr uint64_t kTactics = 0x40, kPreset = 0xA0, kLineUpOfTactics = kLineUp - kTactics;

uint64_t Key(uint32_t player) { return uint64_t(player) << 32; }

uint64_t Install() { return At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kInstall); }

// A man of the file: a blank record of his number, then PES's loader of a save's player, so that nothing stays of the
// man who had the number before. PES leaves a value beyond its limits as the blank record has it.
void PutPlayer(PesCall call, uint64_t install, const pes::saves::Player& player) {
  alignas(16) uint8_t record[kPlayerStride] = {};
  const uint64_t at = reinterpret_cast<uint64_t>(record);
  call(kBlankPlayer, {at});
  Store(at + kPlayerKey, Key(player.id));
  call(kPutPlayer, {install, at});
  auto entry = pes::saves::Pes21PlayerEntry(player);
  call(kLoadPlayer, {0, reinterpret_cast<uint64_t>(entry.data()), 0});
}

// The record of a team the install lacks, made where its number belongs. PES itself never adds one (0x141EF89C0 leaves
// out a team it does not have), so the table is opened here.
uint64_t NewTeam(PesCall call, uint64_t install, uint32_t number) {
  const uint32_t teams = At<uint32_t>(install + kCount);
  if (teams >= kTeamRoom) return 0;
  const uint32_t key = number << kTeamShift;
  uint32_t place = 0;
  while (place < teams && At<uint32_t>(install + kTable + kTeamStride * place) < key) ++place;
  const uint64_t record = install + kTable + kTeamStride * place;
  std::memmove(reinterpret_cast<void*>(record + kTeamStride), reinterpret_cast<const void*>(record), kTeamStride * (teams - place));
  call(kBlankTeam, {record});
  Store(record, key);
  Store(install + kCount, teams + 1);
  return record;
}

// The squad slot of each man of the file. PES names men by their slot, and the file's order is only the line-up's: a man the
// team's record already has keeps his, so that a save's own team goes back as it was; the others fill what is free, in order.
std::vector<uint8_t> Slots(uint64_t record, const pes::saves::Team& team) {
  const size_t men = std::min(team.players.size(), kSquadRoom), before = At<uint8_t>(record + kSquadSize) & 0x7F;
  std::vector<uint8_t> slots(men, pes::saves::kNobody);
  std::vector<bool> taken(men);
  for (size_t slot = 0; slot < std::min(before, men); ++slot)
    for (size_t i = 0; i < men; ++i)
      if (slots[i] == pes::saves::kNobody && At<uint64_t>(record + kSquad + 8 * slot) >> 32 == team.players[i].id) {
        slots[i] = uint8_t(slot), taken[slot] = true;
        break;
      }
  size_t free = 0;
  for (uint8_t& slot : slots) {
    if (slot != pes::saves::kNobody) continue;
    while (taken[free]) ++free;
    slot = uint8_t(free), taken[free] = true;
  }
  return slots;
}

void PutSquad(uint64_t record, const pes::saves::Team& team, const std::vector<uint8_t>& slots) {
  std::strncpy(reinterpret_cast<char*>(record + kName), team.name.c_str(), kNameRoom - 1);
  std::strncpy(reinterpret_cast<char*>(record + kShortName), team.short_name.c_str(), kShortRoom - 1);
  const size_t men = slots.size(), before = At<uint8_t>(record + kSquadSize) & 0x7F;
  for (size_t i = men; i < before; ++i) Store(record + kSquad + 8 * i, uint64_t(0)), Store(record + kShirts + 2 * i, uint16_t(0));
  for (size_t i = 0; i < men; ++i) {
    Store(record + kSquad + 8 * slots[i], Key(team.players[i].id));
    Store(record + kShirts + 2 * slots[i], team.players[i].shirt);
  }
  Store(record + kSquadSize, uint8_t((At<uint8_t>(record + kSquadSize) & 0x80) | men));
}

// The file's tactics as a save holds them, every man of the squad named by his slot.
std::array<uint8_t, kFormationStride - kTactics> Tactics(const pes::saves::Team& team, const std::vector<uint8_t>& slots) {
  pes::saves::Tactics tactics = team.tactics;
  const auto to_slot = [&](uint8_t& man) {
    if (man < slots.size()) man = slots[man];
  };
  for (uint8_t* man : {&tactics.captain, &tactics.free_kick_long, &tactics.free_kick_short, &tactics.free_kick_second, &tactics.corner_left,
                       &tactics.corner_right, &tactics.penalty})
    to_slot(*man);
  for (uint8_t& man : tactics.join_attack) to_slot(man);
  for (pes::saves::Preset& preset : tactics.presets)
    for (auto* side : {&preset.attack, &preset.defence})
      for (pes::saves::Instruction& instruction : *side)
        if (pes::saves::PicksOwnMan(instruction.what)) to_slot(instruction.player);
  auto bytes = pes::saves::Pes21TacticsBytes(tactics);
  std::copy(slots.begin(), slots.end(), bytes.begin() + kLineUpOfTactics);
  return bytes;
}

// As PES copies a save's tactics over the record (0x141F14F70, a preset by 0x1408E0DB0). The line-up's places beyond the
// squad's men name nobody, so they stay as the record has them.
void CopyTactics(uint64_t formation, const std::array<uint8_t, kFormationStride - kTactics>& tactics, size_t men) {
  const auto copy = [&](uint64_t from, uint64_t to) {
    std::memcpy(reinterpret_cast<void*>(formation + kTactics + from), tactics.data() + from, to - from);
  };
  for (uint64_t preset = 0; preset < 3 * kPreset; preset += kPreset) copy(preset, preset + 0x6A), copy(preset + 0x6C, preset + 0x9D);
  copy(kLineUpOfTactics, kLineUpOfTactics + men);
  copy(kLineUpOfTactics + kSquadRoom, tactics.size());
}

bool PutFormation(PesCall call, uint64_t install, const pes::saves::Team& team, const std::vector<uint8_t>& slots, std::string* error) {
  const auto tactics = Tactics(team, slots);
  const uint32_t formations = At<uint32_t>(install + kFormationCount);
  for (uint64_t i = 0, record = install + kFormations; i < formations; ++i, record += kFormationStride)
    if (At<uint32_t>(record + kFormationTeam) == team.number) return CopyTactics(record, tactics, slots.size()), true;
  alignas(16) uint8_t record[kFormationStride] = {};
  const uint64_t at = reinterpret_cast<uint64_t>(record);
  call(kBlankFormation, {at});
  Store(at, uint16_t(0));
  Store(at + kFormationTeam, team.number);
  CopyTactics(at, tactics, slots.size());
  call(kPutFormation, {install, at});
  if (At<uint32_t>(install + kFormationCount) == formations) return *error = "PES has no room for another team's tactics", false;
  return true;
}

// PES_TEAM_FILE_DIFF: each byte of the team's records the file changed, on the error output. Putting a save's own team
// over the install's shows what a team file does not hold.
class Changes {
 public:
  explicit Changes(const pes::saves::Team& team) : team_(team), wanted_(std::getenv("PES_TEAM_FILE_DIFF") != nullptr) {
    if (wanted_) before_ = Read();
  }
  ~Changes() {
    if (!wanted_) return;
    for (const auto& [what, now] : Read())
      for (const auto& [was_what, was] : before_)
        for (size_t i = 0; was_what == what && i < now.size(); ++i)
          if (now[i] != was[i]) std::fprintf(stderr, "team %u, %s +%#zx: %02x was %02x\n", team_.number, what.c_str(), i, now[i], was[i]);
  }

 private:
  using Records = std::vector<std::pair<std::string, std::vector<uint8_t>>>;
  Records Read() const {
    Records records;
    const uint64_t install = Install();
    const auto add = [&](std::string what, uint64_t at, uint64_t size) {
      const auto* bytes = reinterpret_cast<const uint8_t*>(at);
      records.emplace_back(std::move(what), std::vector<uint8_t>(bytes, bytes + size));
    };
    for (uint64_t i = 0, record = install + kTable; i < At<uint32_t>(install + kCount); ++i, record += kTeamStride)
      if (At<uint32_t>(record) >> kTeamShift == team_.number) add("team", record, kTeamStride);
    for (uint64_t i = 0, record = install + kFormations; i < At<uint32_t>(install + kFormationCount); ++i, record += kFormationStride)
      if (At<uint32_t>(record + kFormationTeam) == team_.number) add("formation", record, kFormationStride);
    for (const pes::saves::Player& player : team_.players)
      if (const uint64_t id = Record(install + kPlayerKey + 4, kPlayerStride, player.id)) add("player " + std::to_string(player.id), id - 4 - kPlayerKey, kPlayerStride);
    return records;
  }

  const pes::saves::Team& team_;
  const bool wanted_;
  Records before_;
};

constexpr uint64_t kBuildRow = 0x141FE9B00;  // (-, row, player record, 0): the 0x50 bytes the match plays him by
constexpr uint64_t kCommentaryId = 0x34, kPrintedName = 0x38, kShirtName = 0x75;  // of a player's record; the names are 61 bytes each
constexpr size_t kNameBytes = 61;
// Where those stand in a PES 21 player entry (pes/saves/save.cpp).
constexpr size_t kEntryCommentaryId = 4, kEntryName = 54, kEntryShirtName = 115, kEntryAppearance = 0xF0;

// A player's record as a PES 21 save would hold him: what the match reads of him, by PES's own row of him.
std::array<uint8_t, 0x138> PlayerEntry(PesCall call, uint64_t install, uint32_t id) {
  std::array<uint8_t, 0x138> entry{};
  const uint64_t found = Record(install + kPlayerKey + 4, kPlayerStride, id);
  if (!found) return entry;
  const uint64_t record = found - 4 - kPlayerKey;
  alignas(16) std::array<uint8_t, pes::kRosterRowBytes> row{};
  call(kBuildRow, {0, reinterpret_cast<uint64_t>(row.data()), record, 0});
  entry = pes::RecordOfRow(row);
  std::memcpy(entry.data(), &id, sizeof id);
  std::memcpy(entry.data() + kEntryCommentaryId, reinterpret_cast<const void*>(record + kCommentaryId), sizeof id);
  std::memcpy(entry.data() + kEntryName, reinterpret_cast<const void*>(record + kPrintedName), kNameBytes);
  std::memcpy(entry.data() + kEntryShirtName, reinterpret_cast<const void*>(record + kShirtName), kNameBytes);
  const uint64_t looks = At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kDatabaseLooks) + kLooksTable;
  if (const uint64_t look = Record(looks, pes::kAppearanceRecordBytes, id))
    std::memcpy(entry.data() + kEntryAppearance, reinterpret_cast<const void*>(look), pes::kAppearanceRecordBytes);
  return entry;
}

}  // namespace

pes::saves::Team ReadTeamRecords(PesCall call, uint32_t number) {
  const uint64_t install = Install();
  const uint64_t record = call(kFindTeam, {install, uint64_t(number) << kTeamShift});
  if (!record) return {};
  std::array<uint32_t, kSquadRoom> ids{};
  std::array<uint16_t, kSquadRoom> shirts{};
  for (size_t slot = 0; slot < kSquadRoom; ++slot) {
    ids[slot] = uint32_t(At<uint64_t>(record + kSquad + 8 * slot) >> 32);
    shirts[slot] = At<uint16_t>(record + kShirts + 2 * slot);
  }
  std::array<uint8_t, kFormationStride - kTactics> tactics{};
  for (uint64_t i = 0, formation = install + kFormations; i < At<uint32_t>(install + kFormationCount); ++i, formation += kFormationStride)
    if (At<uint32_t>(formation + kFormationTeam) == number) {
      std::memcpy(tactics.data(), reinterpret_cast<const void*>(formation + kTactics), tactics.size());
      break;
    }
  const auto text = [&](uint64_t at, size_t room) {
    const char* const from = reinterpret_cast<const char*>(record + at);
    return std::string(from, strnlen(from, room));
  };
  pes::saves::Team team = pes::saves::Pes21Team(number, text(kName, kNameRoom), text(kShortName, kShortRoom), ids, shirts, tactics,
                                                [&](uint32_t id) { return PlayerEntry(call, install, id); });
  for (pes::saves::Player& man : team.players)
    if (!Record(At<uint64_t>(At<uint64_t>(kDatabaseSlot) + kDatabaseLooks) + kLooksTable, pes::kAppearanceRecordBytes, man.id)) man.look.reset();
  return team;
}

bool PutTeamFile(PesCall call, const pes::saves::Team& file, std::string* error) {
  pes::saves::Team team = file;
  if (const std::string note = FillMissingAbilities(team); !note.empty())
    std::fprintf(stderr, "pes_match: team %u: %s\n", team.number, note.c_str());
  const Changes changes(team);
  const uint64_t install = Install();
  for (const pes::saves::Player& player : team.players) PutPlayer(call, install, player);
  uint64_t record = call(kFindTeam, {install, uint64_t(team.number) << kTeamShift});
  if (!record) record = NewTeam(call, install, team.number);
  if (!record) return *error = "PES has no room for another team", false;
  const std::vector<uint8_t> slots = Slots(record, team);
  PutSquad(record, team, slots);
  return PutFormation(call, install, team, slots, error);
}
