#pragma once

// A team of PES 17 to 21, read from an EDIT save or from a team file (docs/edit.md).
//
// Every value is kept by what it means and numbered as PES21 numbers it, so a team of an older version goes into a PES21 match as it
// is. What a version does not have stays absent. A value with no name here is kept as kUnknown + the save's own number.
// The squad is in line-up order: players[0..10] start, in the order of the formations; the rest are the bench, in order. A reference to
// a man (captain, takers, ...) is his place in `players`, kNobody for none.
//
// The saves' field tables follow the4chancup/4ccEditor (zlib) and 4cc-studio's pes_savefile (MIT or Apache-2.0); where they differ,
// PES21's own program decides.

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pes::saves {

inline constexpr uint16_t kUnknown = 0x100;
inline constexpr uint8_t kNobody = 255;

// In the order of the team file's columns.
enum Ability : size_t {
  kOffensiveAwareness, kBallControl, kDribbling, kTightPossession, kLowPass, kLoftedPass, kFinishing, kHeading, kPlaceKicking, kCurl,
  kSpeed, kAcceleration, kKickingPower, kJump, kPhysicalContact, kBalance, kStamina, kDefensiveAwareness, kBallWinning, kAggression,
  kGkAwareness, kGkCatching, kGkClearing, kGkReflexes, kGkReach, kAbilityCount
};

// What a player wears, by the save's own numbers. Face shapes are not kept.
struct Look {
  uint8_t skin = 0;            // 0 to 7; 7 is no skin (invisible)
  uint16_t boots = 0, gloves = 0;
  uint8_t sleeves = 0, inners = 0, socks = 0;
  bool untucked = false;
  bool operator==(const Look&) const = default;
};

struct Player {
  uint32_t id = 0;
  uint16_t shirt = 0;
  std::string name, shirt_name;
  uint16_t position = 0;               // 0 GK, CB, LB, RB, DMF, CMF, LMF, RMF, AMF, LWF, RWF, SS, 12 CF
  std::array<uint8_t, 13> ratings{};   // by position: 0 no, 1 B, 2 A
  uint8_t age = 0, height_cm = 0, weight_kg = 0;
  bool left_footed = false;
  uint8_t weak_foot_usage = 1, weak_foot_accuracy = 1;  // 1 to 4
  uint8_t form = 4;                    // 1 to 8
  uint8_t injury_resistance = 1;       // 1 to 3
  std::array<std::optional<uint8_t>, kAbilityCount> abilities{};
  uint64_t skills = 0;                 // bit n: skill n as PES21's match numbers it, 0 to 40; 41 on are ours (player_skills/names.hpp)
  bool star = false;                   // the crowd greets him as it does PES's own stars (ours; no save holds it)
  std::array<uint8_t, 2> celebrations{};  // his goal celebrations: 0 none, 1 to 162 EDIT's, on from there ours (player_skills/names.hpp)
  uint16_t style = 0;                  // playing style, PES21's number; 0 none
  uint8_t com_styles = 0;              // bits: trickster, mazing run, speeding bullet, incisive run, long ball expert, early cross, long ranger
  std::optional<Look> look;
  // His record in the save with every value above blanked out: what has no name here yet (motions, face settings, ...). Empty when all
  // of it is zero; else 188 bytes (PES 17 to 19) or 312 (PES 20 and 21, whose layout Pes21PlayerEntry lays it under).
  std::vector<uint8_t> rest;
  bool operator==(const Player&) const = default;
};

struct Spot {
  uint16_t position = 0;
  uint8_t x = 0, y = 0;  // x: 0 left to 104 right; y: grows from our goal line towards theirs
  bool operator==(const Spot&) const = default;
};
using Formation = std::array<Spot, 11>;

// An advanced instruction. `what` is PES21's number (0 off). `player` is a man of the squad for the instructions that pick one
// (defensive, anchoring, counter target), an opponent's number for tight marking, kNobody otherwise.
struct Instruction {
  uint16_t what = 0;
  uint8_t player = kNobody;
  bool operator==(const Instruction&) const = default;
};
// True for the instructions whose `player` is a man of the squad: defensive (8), anchoring (10), counter target (15).
constexpr bool PicksOwnMan(uint16_t what) { return what == 8 || what == 10 || what == 15; }

struct Preset {
  // PES's seven switches, 0 or 1: counter attack/possession game, long/short pass, wide/centre attack, maintain/flexible positioning,
  // frontline pressure/all-out defence, middle/wide containment, aggressive/conservative pressing.
  std::array<uint8_t, 7> switches{};
  uint8_t support_range = 5, defensive_line = 5, compactness = 5;  // 1 to 10
  uint8_t numbers_in_attack = 2, numbers_in_defence = 2;           // 1 few, 2 medium, 3 many
  bool fluid = false;
  std::array<Formation, 3> formations{};  // kick-off, in possession, out of possession
  std::array<Instruction, 2> attack{}, defence{};
  std::array<uint8_t, 11> man_marking = {kNobody, kNobody, kNobody, kNobody, kNobody, kNobody,
                                         kNobody, kNobody, kNobody, kNobody, kNobody};  // PES's numbers, no names for them
  bool operator==(const Preset&) const = default;
};

struct Tactics {
  std::array<Preset, 3> presets{};
  uint8_t captain = kNobody;
  uint8_t free_kick_long = kNobody, free_kick_short = kNobody, free_kick_second = kNobody;
  uint8_t corner_left = kNobody, corner_right = kNobody, penalty = kNobody;
  std::array<uint8_t, 3> join_attack = {kNobody, kNobody, kNobody};
  uint8_t auto_substitutions = 0;  // PES's number, 0 off
  bool auto_offside_trap = false, auto_change_preset = false, auto_attack_level = false;
  std::optional<bool> switch_presets;  // PES 19 on
  uint8_t auto_lineup = 0;             // PES's number, 0 off
  bool operator==(const Tactics&) const = default;
};

struct Team {
  int pes = 0;  // the PES version it was saved by, 17 to 21; 0 not said
  int models = 0;  // the install its models, kits, boots and gloves come from, 14 to 21 (line 'models pes 2017'); 0 not said
  uint32_t number = 0;
  std::string name, short_name;
  std::vector<Player> players;  // none, or eleven and the bench
  Tactics tactics;
  bool operator==(const Team&) const = default;
};

struct Save {
  int version = 0;  // 17 to 21
  std::vector<Team> teams;
};

// An EDIT00000000 of PES 17 to 21. Empty, and `error` says why, when the file is not one.
std::optional<Save> OpenSave(std::span<const uint8_t> file, std::string* error);

// Team files (docs/edit.md). A file holds one team or more. A team with a value that cannot be read is left out and `errors` says why,
// naming the line; so is the whole file when it is not a team file of a version read here. `warnings` gets what was skipped: words and
// lines this version does not know.
std::vector<Team> ReadTeamFiles(std::string_view text, std::vector<std::string>* errors, std::vector<std::string>* warnings);
// The team of a file that holds exactly one.
std::optional<Team> ReadTeamFile(std::string_view text, std::string* error, std::vector<std::string>* warnings = nullptr);
std::string WriteTeamFile(const Team& team);
std::string WriteTeamFiles(std::span<const Team> teams);

// The EDIT folder: teams/NUMBER-name.team, one file a team or several teams a file. Errors and warnings name the file and the line;
// a team that cannot be read, or that a file before it holds already, is left out.
std::vector<Team> ReadEditFolder(const std::filesystem::path& folder, std::vector<std::string>* errors, std::vector<std::string>* warnings);
// Every team of the save into the folder. Without `force` nothing is written when one of them is there already.
bool ExportTeams(const Save& save, const std::filesystem::path& folder, bool force, std::string* error);

// What PES21's own loaders take. A player: the 0x138 bytes of a PES21 save's player entry (player, then his appearance at +0xF0, whose
// id is set only when he has a look), holding what `player` says, his `rest` when it is a PES 20 or 21 one, and zeros elsewhere.
// Tactics: bytes 0x004 to 0x21C of a PES21 save's tactics record, the line-up being the squad in order.
std::array<uint8_t, 0x138> Pes21PlayerEntry(const Player& player);
// The way back from a PES 21 player entry.
Player Pes21Player(const std::array<uint8_t, 0x138>& entry);
// A PES 21 team from what its records hold: the squad and shirts by slot (id 0: an empty one), and the tactics as Pes21TacticsBytes lays
// them out, naming men by their slot. `player`: the entry of a player of the squad.
Team Pes21Team(uint32_t number, std::string name, std::string short_name, const std::array<uint32_t, 40>& ids, const std::array<uint16_t, 40>& shirts,
               const std::array<uint8_t, 0x218>& tactics, const std::function<std::array<uint8_t, 0x138>(uint32_t)>& player);
std::array<uint8_t, 0x218> Pes21TacticsBytes(const Tactics& tactics);

}  // namespace pes::saves
