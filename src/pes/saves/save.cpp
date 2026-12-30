// Teams of an EDIT save of PES 17 to 21, and what PES21's own loaders take of them.
//
// Where each version keeps what: 4cc-studio's pes_savefile schemas and 4ccEditor's readers (team.hpp names both). Where they differ,
// PES21's program decides: the advanced instructions' numbers (pes-re-tactics.md 6.2), the switches' meanings (pes-re-tactics.md 2),
// and PES21's player fields, which come from the table the exe is checked against (editsave.hpp).

#include <algorithm>
#include <functional>
#include <cstring>
#include <unordered_map>

#include "pes/editsave.hpp"
#include "pes/player_skills/names.hpp"
#include "pes/saves/save_data.hpp"

namespace pes::saves {
namespace {

// LSB first, as PES's getters read a record.
uint32_t Bits(const uint8_t* record, size_t at, size_t width) {
  uint32_t v = 0;
  for (size_t i = 0; i < width; ++i) v |= uint32_t((record[(at + i) / 8] >> ((at + i) % 8)) & 1u) << i;
  return v;
}

void SetBits(uint8_t* record, size_t at, size_t width, uint32_t v) {
  for (size_t i = 0; i < width; ++i) {
    const uint8_t bit = uint8_t(1u << ((at + i) % 8));
    record[(at + i) / 8] = uint8_t((v >> i & 1) ? record[(at + i) / 8] | bit : record[(at + i) / 8] & ~bit);
  }
}

constexpr size_t kAppearanceAt = 0xF0;  // of a PES 20 or 21 record: his appearance, which begins with an id

constexpr size_t kSkills = 41;

// Where a version keeps a player's fields: bit offsets into his record, 0 for one it does not have. The record begins with his id.
struct PlayerLayout {
  uint16_t record_bytes;
  uint16_t name, name_bytes, shirt_name, shirt_name_bytes;  // in bytes
  std::array<uint16_t, kAbilityCount> ability;
  std::array<uint16_t, 13> rating;  // by position
  uint16_t age, height, weight, left_foot, weak_usage, weak_accuracy, form, injury, position, style, com;
  std::array<uint16_t, kSkills> skill;  // by PES21's skill number
  uint16_t skin, boots, gloves, sleeves, inners, socks, untucked;
  std::array<uint16_t, 2> celebration;  // eight bits each
};

// The skills PES 17 and 18 have are the first 28, in a row of bits.
constexpr std::array<uint16_t, kSkills> First28(uint16_t at) {
  std::array<uint16_t, kSkills> out{};
  for (uint16_t i = 0; i < 28; ++i) out[i] = uint16_t(at + i);
  return out;
}

constexpr PlayerLayout kPlayer17 = {
    188, 52, 46, 98, 18,
    {128, 272, 149, 0, 167, 174, 160, 181, 342, 192, 359, 245, 238, 288, 231, 224, 352, 135, 279, 0, 142, 199, 206, 213, 301},
    {334, 328, 330, 332, 320, 322, 324, 326, 318, 314, 316, 312, 310},
    256, 96, 104, 371, 308, 286, 188, 220, 262, 267, 373, First28(380),
    161 * 8, 964, 978, 1094, 1096, 1098, 1102, {112, 120}};

constexpr PlayerLayout kPlayer18 = {
    188, 52, 46, 98, 18,
    {128, 272, 149, 0, 167, 174, 160, 181, 344, 192, 361, 245, 238, 288, 231, 224, 352, 135, 279, 0, 142, 199, 206, 213, 304},
    {336, 330, 332, 334, 322, 324, 326, 328, 320, 317, 359, 315, 313},
    256, 96, 104, 374, 311, 286, 188, 220, 262, 267, 376, First28(383),
    161 * 8, 964, 978, 1094, 1096, 1098, 1102, {112, 120}};

constexpr PlayerLayout kPlayer19 = {
    188, 52, 46, 98, 18,
    {112, 119, 305, 0, 128, 135, 142, 160, 149, 271, 278, 192, 181, 213, 206, 199, 288, 167, 174, 0, 295, 224, 231, 238, 245},
    {316, 318, 320, 322, 324, 326, 328, 330, 332, 334, 336, 338, 340},
    346, 80, 88, 361, 126, 312, 252, 314, 256, 261, 362,
    {369, 371, 372, 373, 375, 376, 378, 379, 381, 384, 385, 386, 387, 388, 389, 390, 391, 393, 394, 396, 397, 400, 401, 402, 404, 405,
     406, 407, 392, 398, 399, 380, 377, 382, 383, 395, 403, 370, 374, 0, 0},
    161 * 8, 964, 978, 1094, 1096, 1098, 1102, {96, 104}};

// PES 20 and 21: the bit of the field the row byte `row` of the match's roster is made from (editsave.hpp).
constexpr uint16_t RowBit(uint8_t row) {
  for (const EditRowField& f : kEditRowFields)
    if (f.row == row) return f.bit;
  return 0;
}

constexpr PlayerLayout Player21() {
  constexpr std::array<uint8_t, kAbilityCount> ability_row = {0x14, 0x18, 0x17, 0x19, 0x1B, 0x1C, 0x1A, 0x1D, 0x20,
                                                              0x21, 0x27, 0x2B, 0x2A, 0x2C, 0x28, 0x29, 0x2D, 0x15,
                                                              0x1E, 0x1F, 0x16, 0x22, 0x23, 0x24, 0x25};
  PlayerLayout out = {312, 54, 61, 115, 61, {}, {}, RowBit(0x30), RowBit(0x31), RowBit(0x32), RowBit(0x34), RowBit(0x35),
                      RowBit(0x26), RowBit(0x2E), RowBit(0x2F), RowBit(0x00), kEditStyleBit, kEditFlagFirstBit, {},
                      285 * 8, 1956, 1970, 2086, 2088, 2090, 2094, {RowBit(0x12), RowBit(0x13)}};
  for (size_t i = 0; i < kAbilityCount; ++i) out.ability[i] = RowBit(ability_row[i]);
  for (size_t i = 0; i < 13; ++i) out.rating[i] = RowBit(uint8_t(1 + i));  // rows 1 to 13 are the positions in order
  for (size_t k = 0; k < kSkills; ++k) out.skill[kEditSkillBit[k]] = uint16_t(kEditSkillFirstBit + k);
  return out;
}
constexpr PlayerLayout kPlayer21 = Player21();

// Playing styles of older versions as PES21 numbers them.
constexpr uint8_t kStyles1718[] = {0, 1, 2, 3, 6, 9, 10, 11, 14, 12, 19, 15, 17, 4, 5, 18, 20, 21};
constexpr uint8_t kStyles19[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 18, 15, 16, 17, 19, 20, 21};
constexpr uint8_t kStyles21[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21};
// Advanced instructions likewise. PES 18 and 19 lack anchoring (10), PES 17 also defensive (8), false winger (9) and wing back (16).
constexpr uint8_t kOrders17[] = {0, 1, 2, 3, 4, 5, 6, 7, 11, 12, 13, 14, 15};
constexpr uint8_t kOrders1819[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16};
constexpr uint8_t kOrders21[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
constexpr uint16_t kTightMarking = 14;

struct Version {
  int version;
  const PlayerLayout* player;
  size_t players_at, player_count_at;
  size_t teams_at, team_count_at, team_bytes, team_name, short_name;
  size_t rosters_at, roster_bytes, squad_slots;
  size_t tactics_at;
  std::span<const uint8_t> styles, orders;
};
constexpr Version kVersions[] = {
    {17, &kPlayer17, 0x78, 0x5C, 0x3C3E58, 0x60, 480, 152, 222, 0x475A90, 164, 32, 0x490640, kStyles1718, kOrders17},
    {18, &kPlayer18, 0x7C, 0x60, 0x3C3E5C, 0x64, 480, 152, 222, 0x46FF54, 164, 32, 0x488B74, kStyles1718, kOrders1819},
    {19, &kPlayer19, 0x7C, 0x60, 0x5BCC7C, 0x64, 416, 88, 158, 0x6773C4, 244, 40, 0x69EC8C, kStyles19, kOrders1819},
    {20, &kPlayer21, 0x7C, 0x60, 0x8ED2FC, 0x64, 528, 104, 174, 0x9CCC04, 284, 40, 0xA01E3C, kStyles21, kOrders21},
    {21, &kPlayer21, 0x7C, 0x60, 0x8ED2FC, 0x64, 588, 104, 174, 0x9D4648, 284, 40, 0xA09880, kStyles21, kOrders21}};
constexpr size_t kTacticsBytes = 628, kPresetAt = 4, kPresetBytes = 160, kLineUpAt = 484, kRosterIdsAt = 4;
constexpr size_t kTeamNameBytes = 70, kShortNameBytes = 4;

uint16_t Code(std::span<const uint8_t> table, uint8_t raw) { return raw < table.size() ? table[raw] : uint16_t(kUnknown + raw); }
uint16_t PositionCode(uint8_t raw) { return raw < 13 ? raw : uint16_t(kUnknown + raw); }

std::string Text(const uint8_t* at, size_t bytes) {
  return std::string(reinterpret_cast<const char*>(at), strnlen(reinterpret_cast<const char*>(at), bytes));
}

// The record with every field Player holds blanked; empty when nothing is left.
std::vector<uint8_t> Rest(const uint8_t* record, const PlayerLayout& l) {
  std::vector<uint8_t> out(record, record + l.record_bytes);
  const auto clear = [&](size_t at, size_t width) {
    if (at || width == 32) SetBits(out.data(), at, width, 0);
  };
  const auto clear_text = [&](size_t at, size_t bytes) { std::fill_n(out.begin() + at, Text(record + at, bytes).size(), 0); };
  if (l.record_bytes > kAppearanceAt && Bits(record, kAppearanceAt * 8, 32) == Bits(record, 0, 32)) clear(kAppearanceAt * 8, 32);
  clear(0, 32);
  clear_text(l.name, l.name_bytes);
  clear_text(l.shirt_name, l.shirt_name_bytes);
  clear(l.position, 4);
  for (const uint16_t at : l.rating) clear(at, 2);
  for (const uint16_t at : l.ability) clear(at, 7);
  for (const uint16_t at : l.skill) clear(at, 1);
  for (const uint16_t at : l.celebration) clear(at, 8);
  clear(l.age, 6);
  clear(l.height, 8);
  clear(l.weight, 8);
  clear(l.left_foot, 1);
  clear(l.weak_usage, 2);
  clear(l.weak_accuracy, 2);
  clear(l.form, 3);
  clear(l.injury, 2);
  clear(l.style, 5);
  clear(l.com, 7);
  clear(l.skin, 3);
  clear(l.boots, 14);
  clear(l.gloves, 14);
  clear(l.sleeves, 2);
  clear(l.inners, 2);
  clear(l.socks, 2);
  clear(l.untucked, 1);
  if (std::all_of(out.begin(), out.end(), [](uint8_t b) { return b == 0; })) out.clear();
  return out;
}

Player ReadPlayer(const uint8_t* r, const PlayerLayout& l, std::span<const uint8_t> styles) {
  Player p;
  p.id = Bits(r, 0, 32);
  p.name = Text(r + l.name, l.name_bytes);
  p.shirt_name = Text(r + l.shirt_name, l.shirt_name_bytes);
  p.position = PositionCode(uint8_t(Bits(r, l.position, 4)));
  for (size_t i = 0; i < 13; ++i) p.ratings[i] = uint8_t(Bits(r, l.rating[i], 2));
  p.age = uint8_t(Bits(r, l.age, 6));
  p.height_cm = uint8_t(Bits(r, l.height, 8));
  p.weight_kg = uint8_t(Bits(r, l.weight, 8));
  p.left_footed = Bits(r, l.left_foot, 1);
  p.weak_foot_usage = uint8_t(Bits(r, l.weak_usage, 2) + 1);
  p.weak_foot_accuracy = uint8_t(Bits(r, l.weak_accuracy, 2) + 1);
  p.form = uint8_t(Bits(r, l.form, 3) + 1);
  p.injury_resistance = uint8_t(Bits(r, l.injury, 2) + 1);
  for (size_t i = 0; i < kAbilityCount; ++i)
    if (l.ability[i]) p.abilities[i] = uint8_t(Bits(r, l.ability[i], 7));
  for (size_t i = 0; i < kSkills; ++i)
    if (l.skill[i] && Bits(r, l.skill[i], 1)) p.skills |= uint64_t{1} << i;
  p.style = Code(styles, uint8_t(Bits(r, l.style, 5)));
  p.com_styles = uint8_t(Bits(r, l.com, 7));
  for (size_t i = 0; i < p.celebrations.size(); ++i) p.celebrations[i] = uint8_t(Bits(r, l.celebration[i], 8));
  Look look;
  look.skin = uint8_t(Bits(r, l.skin, 3));
  look.boots = uint16_t(Bits(r, l.boots, 14));
  look.gloves = uint16_t(Bits(r, l.gloves, 14));
  look.sleeves = uint8_t(Bits(r, l.sleeves, 2));
  look.inners = uint8_t(Bits(r, l.inners, 2));
  look.socks = uint8_t(Bits(r, l.socks, 2));
  look.untucked = Bits(r, l.untucked, 1);
  p.look = look;
  p.rest = Rest(r, l);
  return p;
}

// `place`: where each squad slot of the record stands in the line-up.
Tactics ReadTactics(const uint8_t* t, const Version& v, const std::array<uint8_t, 40>& place) {
  const auto man = [&](uint8_t slot) { return slot < v.squad_slots ? place[slot] : kNobody; };
  Tactics out;
  for (size_t p = 0; p < 3; ++p) {
    const uint8_t* b = t + kPresetAt + kPresetBytes * p;
    Preset& preset = out.presets[p];
    for (size_t f = 0; f < 3; ++f) {
      const uint8_t* at = b + 33 * f;  // eleven positions, then eleven (y, x)
      for (size_t i = 0; i < 11; ++i) preset.formations[f][i] = {PositionCode(at[i]), at[12 + 2 * i], at[11 + 2 * i]};
    }
    std::copy_n(b + 99, preset.switches.size(), preset.switches.begin());
    for (size_t k = 0; k < 4; ++k) {  // two attacking, two defending; each a word for the number and a word for the man
      Instruction& order = (k < 2 ? preset.attack : preset.defence)[k % 2];
      order.what = Code(v.orders, b[108 + 8 * k]);
      const uint8_t who = b[112 + 8 * k];
      if (order.what >= kUnknown || order.what == kTightMarking)
        order.player = who;
      else
        order.player = PicksOwnMan(order.what) ? man(who) : kNobody;
    }
    preset.support_range = b[140];
    preset.numbers_in_attack = b[141];
    preset.defensive_line = b[142];
    preset.compactness = b[143];
    preset.numbers_in_defence = b[144];
    std::copy_n(b + 145, preset.man_marking.size(), preset.man_marking.begin());
    preset.fluid = b[156];
  }
  const uint8_t* s = t + kLineUpAt + v.squad_slots;  // after the line-up: the takers, the men who join the attack, the captain
  out.free_kick_long = man(s[0]);
  out.free_kick_short = man(s[1]);
  out.free_kick_second = man(s[2]);
  out.corner_left = man(s[3]);
  out.corner_right = man(s[4]);
  out.penalty = man(s[5]);
  for (size_t i = 0; i < 3; ++i) out.join_attack[i] = man(s[6 + i]);
  out.captain = man(s[9]);
  out.auto_substitutions = s[10];
  out.auto_offside_trap = s[11];
  out.auto_change_preset = s[12];
  s += 13;
  if (v.version >= 19) out.switch_presets = *s++ != 0;
  out.auto_attack_level = s[0];
  out.auto_lineup = s[1];
  return out;
}

// The squad in line-up order: the line-up's slots, then any man it leaves out. Of each slot, where its man stands; kNobody for an empty one.
std::array<uint8_t, 40> LineUpPlaces(const uint8_t* line_up, const std::array<uint32_t, 40>& ids, size_t slots) {
  std::array<uint8_t, 40> place;
  place.fill(kNobody);
  uint8_t men = 0;
  const auto take = [&](uint8_t slot) {
    if (slot < slots && ids[slot] && place[slot] == kNobody) place[slot] = men++;
  };
  for (size_t i = 0; i < slots; ++i) take(line_up[i]);
  for (size_t i = 0; i < slots; ++i) take(uint8_t(i));
  return place;
}

// The men of the slots, each where `place` puts him.
std::vector<Player> Squad(const std::array<uint8_t, 40>& place, size_t slots, const std::function<Player(uint8_t slot)>& man) {
  std::vector<Player> players(slots - size_t(std::count(place.begin(), place.begin() + slots, kNobody)));
  for (size_t slot = 0; slot < slots; ++slot)
    if (place[slot] != kNobody) players[place[slot]] = man(uint8_t(slot));
  return players;
}

}  // namespace

std::optional<std::vector<Team>> TeamsFromData(int version, std::span<const uint8_t> data, std::string* error) {
  const auto found = std::find_if(std::begin(kVersions), std::end(kVersions), [&](const Version& v) { return v.version == version; });
  if (found == std::end(kVersions)) {
    *error = "EDIT save: PES " + std::to_string(2000 + version) + " is not one of 2017 to 2021";
    return std::nullopt;
  }
  const Version& v = *found;
  // The records of one table by the id each begins with; the table's count is a u16 in the data block's header.
  const auto table = [&](size_t at, size_t count_at, size_t bytes, std::vector<const uint8_t*>* out) {
    if (data.size() < count_at + 2) return false;
    const size_t count = size_t(data[count_at]) | size_t(data[count_at + 1]) << 8;
    if (data.size() < at || count > (data.size() - at) / bytes) return false;
    out->reserve(count);
    for (size_t i = 0; i < count; ++i) out->push_back(data.data() + at + bytes * i);
    return true;
  };
  std::vector<const uint8_t*> players, teams, rosters, tactics;
  if (!table(v.players_at, v.player_count_at, v.player->record_bytes, &players) ||
      !table(v.teams_at, v.team_count_at, v.team_bytes, &teams) || !table(v.rosters_at, v.team_count_at, v.roster_bytes, &rosters) ||
      !table(v.tactics_at, v.team_count_at, kTacticsBytes, &tactics)) {
    *error = "EDIT save of PES " + std::to_string(2000 + version) + ": its tables run past the end of the data";
    return std::nullopt;
  }
  const auto by_id = [](const std::vector<const uint8_t*>& records) {
    std::unordered_map<uint32_t, const uint8_t*> out;
    for (const uint8_t* r : records) out.emplace(Bits(r, 0, 32), r);
    return out;
  };
  const auto player_of = by_id(players), roster_of = by_id(rosters), tactics_of = by_id(tactics);

  std::vector<Team> out;
  out.reserve(teams.size());
  for (const uint8_t* record : teams) {
    Team team;
    team.pes = version;
    team.models = version;
    team.number = Bits(record, 0, 32);
    team.name = Text(record + v.team_name, kTeamNameBytes);
    team.short_name = Text(record + v.short_name, kShortNameBytes);
    const auto roster = roster_of.find(team.number);
    const auto sheet = tactics_of.find(team.number);
    if (roster == roster_of.end() || sheet == tactics_of.end()) {
      *error = "EDIT save: team " + std::to_string(team.number) + " has no squad or no tactics";
      return std::nullopt;
    }
    std::array<uint32_t, 40> ids{};
    for (size_t i = 0; i < v.squad_slots; ++i) ids[i] = Bits(roster->second + kRosterIdsAt + 4 * i, 0, 32);
    const uint8_t* numbers = roster->second + kRosterIdsAt + 4 * v.squad_slots;  // a byte each in PES 17 and 18, then two
    const std::array<uint8_t, 40> place = LineUpPlaces(sheet->second + kLineUpAt, ids, v.squad_slots);
    team.players = Squad(place, v.squad_slots, [&](uint8_t slot) {
      const auto record_of = player_of.find(ids[slot]);
      Player p;
      if (record_of != player_of.end()) p = ReadPlayer(record_of->second, *v.player, v.styles);
      p.id = ids[slot];
      p.shirt = v.version <= 18 ? numbers[slot] : uint16_t(numbers[2 * slot] | numbers[2 * slot + 1] << 8);
      return p;
    });
    team.tactics = ReadTactics(sheet->second, v, place);
    out.push_back(std::move(team));
  }
  return out;
}

std::optional<Save> OpenSave(std::span<const uint8_t> file, std::string* error) {
  const std::optional<EditContainer> container = DecryptEditContainer(file, error);
  if (!container) return std::nullopt;
  constexpr size_t kDataBlock = 2;
  std::optional<std::vector<Team>> teams = TeamsFromData(container->version, container->blocks[kDataBlock], error);
  if (!teams) return std::nullopt;
  return Save{container->version, std::move(*teams)};
}

Player Pes21Player(const std::array<uint8_t, 0x138>& entry) { return ReadPlayer(entry.data(), kPlayer21, kStyles21); }

Team Pes21Team(uint32_t number, std::string name, std::string short_name, const std::array<uint32_t, 40>& ids, const std::array<uint16_t, 40>& shirts,
               const std::array<uint8_t, 0x218>& tactics, const std::function<std::array<uint8_t, 0x138>(uint32_t)>& player) {
  const Version& v = kVersions[std::size(kVersions) - 1];  // PES 21
  std::array<uint8_t, kTacticsBytes> sheet{};
  std::copy(tactics.begin(), tactics.end(), sheet.begin() + kPresetAt);
  Team team;
  team.pes = v.version;
  team.number = number;
  team.name = std::move(name);
  team.short_name = std::move(short_name);
  const std::array<uint8_t, 40> place = LineUpPlaces(sheet.data() + kLineUpAt, ids, v.squad_slots);
  team.players = Squad(place, v.squad_slots, [&](uint8_t slot) {
    Player p = Pes21Player(player(ids[slot]));
    p.id = ids[slot];
    p.shirt = shirts[slot];
    return p;
  });
  team.tactics = ReadTactics(sheet.data(), v, place);
  return team;
}

std::array<uint8_t, 0x138> Pes21PlayerEntry(const Player& p) {
  const PlayerLayout& l = kPlayer21;
  std::array<uint8_t, 0x138> out{};
  if (p.rest.size() == out.size()) std::copy(p.rest.begin(), p.rest.end(), out.begin());
  uint8_t* r = out.data();
  SetBits(r, 0, 32, p.id);
  std::memcpy(r + l.name, p.name.data(), std::min(p.name.size(), size_t(l.name_bytes - 1)));
  std::memcpy(r + l.shirt_name, p.shirt_name.data(), std::min(p.shirt_name.size(), size_t(l.shirt_name_bytes - 1)));
  SetBits(r, l.position, 4, p.position & 0xFF);
  for (size_t i = 0; i < 13; ++i) SetBits(r, l.rating[i], 2, p.ratings[i]);
  SetBits(r, l.age, 6, p.age);
  SetBits(r, l.height, 8, p.height_cm);
  SetBits(r, l.weight, 8, p.weight_kg);
  SetBits(r, l.left_foot, 1, p.left_footed);
  SetBits(r, l.weak_usage, 2, p.weak_foot_usage - 1u);
  SetBits(r, l.weak_accuracy, 2, p.weak_foot_accuracy - 1u);
  SetBits(r, l.form, 3, p.form - 1u);
  SetBits(r, l.injury, 2, p.injury_resistance - 1u);
  for (size_t i = 0; i < kAbilityCount; ++i)
    if (p.abilities[i]) SetBits(r, l.ability[i], 7, *p.abilities[i]);
  for (size_t i = 0; i < kSkills; ++i)
    if (l.skill[i]) SetBits(r, l.skill[i], 1, uint32_t(p.skills >> i & 1));
  if (p.style < std::size(kStyles21)) SetBits(r, l.style, 5, p.style);
  SetBits(r, l.com, 7, p.com_styles);
  for (size_t i = 0; i < p.celebrations.size(); ++i)
    if (p.celebrations[i] <= player_skills::kPesCelebrations) SetBits(r, l.celebration[i], 8, p.celebrations[i]);  // PES knows no others
  if (p.look) {
    if (!Bits(r, kAppearanceAt * 8, 32)) SetBits(r, kAppearanceAt * 8, 32, p.id);  // unless `rest` names another man's
    SetBits(r, l.skin, 3, p.look->skin);
    SetBits(r, l.boots, 14, p.look->boots);
    SetBits(r, l.gloves, 14, p.look->gloves);
    SetBits(r, l.sleeves, 2, p.look->sleeves);
    SetBits(r, l.inners, 2, p.look->inners);
    SetBits(r, l.socks, 2, p.look->socks);
    SetBits(r, l.untucked, 1, p.look->untucked);
  }
  return out;
}

std::array<uint8_t, 0x218> Pes21TacticsBytes(const Tactics& t) {
  std::array<uint8_t, 0x218> out{};
  const auto at = [&](size_t offset) { return out.data() + offset - kPresetAt; };  // offsets as in the record
  for (size_t p = 0; p < 3; ++p) {
    uint8_t* b = at(kPresetAt + kPresetBytes * p);
    const Preset& preset = t.presets[p];
    for (size_t f = 0; f < 3; ++f)
      for (size_t i = 0; i < 11; ++i) {
        const Spot& spot = preset.formations[f][i];
        b[33 * f + i] = uint8_t(spot.position);
        b[33 * f + 11 + 2 * i] = spot.y;
        b[33 * f + 12 + 2 * i] = spot.x;
      }
    std::copy(preset.switches.begin(), preset.switches.end(), b + 99);
    for (size_t k = 0; k < 4; ++k) {
      const Instruction& order = (k < 2 ? preset.attack : preset.defence)[k % 2];
      if (order.what >= kUnknown) continue;  // a number with no name here is of the save's version, not PES21's
      b[108 + 8 * k] = uint8_t(order.what);
      const uint8_t who = PicksOwnMan(order.what) || order.what == kTightMarking ? order.player : 0;
      std::fill_n(b + 112 + 8 * k, who == kNobody ? 4 : 1, who);  // PES's "nobody" fills the word
    }
    b[140] = preset.support_range;
    b[141] = preset.numbers_in_attack;
    b[142] = preset.defensive_line;
    b[143] = preset.compactness;
    b[144] = preset.numbers_in_defence;
    std::copy(preset.man_marking.begin(), preset.man_marking.end(), b + 145);
    b[156] = preset.fluid;
  }
  constexpr size_t kSlots = 40;
  for (size_t i = 0; i < kSlots; ++i) *at(kLineUpAt + i) = uint8_t(i);
  uint8_t* s = at(kLineUpAt + kSlots);
  const uint8_t rest[] = {t.free_kick_long, t.free_kick_short, t.free_kick_second, t.corner_left, t.corner_right, t.penalty,
                          t.join_attack[0], t.join_attack[1], t.join_attack[2], t.captain, t.auto_substitutions,
                          t.auto_offside_trap, t.auto_change_preset, t.switch_presets.value_or(false), t.auto_attack_level,
                          t.auto_lineup};
  std::copy(std::begin(rest), std::end(rest), s);
  return out;
}

}  // namespace pes::saves
