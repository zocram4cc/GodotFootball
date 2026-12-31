// Two other teams of the install for the match PES is about to load (docs/ports/pes-port-AnyTeams.md).
#pragma once

#include <array>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string_view>

#include "pes/match_frame.hpp"

// Runs a function of PES's: its integer arguments in order; returns rax.
using PesCall = uint64_t (*)(uint64_t va, std::initializer_list<uint64_t> arguments);

// The install's records in PES's memory (docs/ports/pes-port-AnyTeams.md 1, docs/re/pes-re-formation-record.md).
namespace pes_records {
constexpr uint64_t kDatabaseSlot = 0x143705E10, kInstall = 0x48;  // the install's tables: *(*kDatabaseSlot + kInstall)
constexpr uint64_t kFindTeam = 0x1414BCA80;                       // (install, key): its record or 0
constexpr int kTeamShift = 14;                                    // a team's key, and a kit's: the team's number above 14 bits
// The teams 0x1414BCA80 searches, sorted by key; the key is at +0, the name at +4, the short name at +0x4A.
constexpr uint64_t kTable = 0xADF4BC, kCount = 0xD0BCEC, kName = 4, kTeamStride = 0x690;
constexpr uint64_t kSquad = 0x14C;    // of a team: 8 bytes a man, his number the upper 4
constexpr uint64_t kShirts = 0x29A;   // u16 a man
constexpr uint64_t kPlayerStride = 0x17C;
constexpr uint64_t kFormations = 0xC4CA0C, kFormationCount = 0xD0BCF0, kFormationStride = 0x258, kFormationTeam = 0x04;  // 0x1414BC780
constexpr uint64_t kLineUp = 0x220;   // of a formation: the squad index of the man at each place
constexpr uint64_t kDatabaseLooks = 0x60, kLooksTable = 0x50910;  // *(*kDatabaseSlot + kDatabaseLooks) + kLooksTable: the appearances, by number
}  // namespace pes_records

// What PES's settings menus choose for a match (docs/ports/pes-port-AnyTeams.md 5). What is not given stays as the state has it.
struct MatchSettings {
  std::optional<uint32_t> minutes, extra_time, shoot_out;  // minutes: of the whole match, 1 to 30; the others 0 or 1
  std::optional<uint32_t> stadium, night, weather, season; // the stadium's number; 0 or 1; 0 fine, 1 rain, 2 snow; 0 summer, 1 winter
  std::optional<uint32_t> grass, pitch;                    // the grass's length and the pitch's condition, 0 to 2, 1 normal
  std::optional<uint32_t> ball;                            // its number in Ball.bin; the install's default ball when there is no such one
  std::optional<uint32_t> level, injuries;                 // the computer's, from 0; 0 or 1
  std::optional<uint32_t> all_styles;                      // 1: every playing style works in every position
  std::optional<uint32_t> freehand;                        // 1: a formation stands as the coach sets it, without PES's limits on positions and places
  std::optional<uint32_t> better_play;                     // the steps of src/pes/better_play.hpp, a bit each; 0: PES's own play
  std::optional<uint32_t> substitutions, extra_substitutions;  // a side's, and how many more in extra time
    std::optional<uint32_t> home_condition, away_condition;  // of all the side's men; 5: each man's own at random
    std::optional<uint32_t> condition_seed;                  // the men's conditions are rolled from it, so that a plan and its match agree
  std::optional<uint32_t> referee, assistant_1, assistant_2;  // 1 to 35; 0 or none: PES's draw (pes/officials/draw.hpp)
  std::optional<uint32_t> home_kit, away_kit;              // a team's kits from 0; the first when it has no such one
  // The cutscenes of General Settings (pes/cutscenes/chosen.hpp); a scene of 0 leaves them to PES.
  std::optional<uint32_t> entrance_scene, entrance_cup, entrance_stage, ending_scene, ending_cup, ending_stage;
};
// Their names, as options of the program (behind "--") and in the order "match HOME AWAY [NAME VALUE]...".
struct SettingName { const char* name; std::optional<uint32_t> MatchSettings::*value; };
inline constexpr SettingName kSettingNames[] = {
    {"minutes", &MatchSettings::minutes}, {"extra-time", &MatchSettings::extra_time}, {"shoot-out", &MatchSettings::shoot_out},
    {"stadium", &MatchSettings::stadium}, {"night", &MatchSettings::night}, {"weather", &MatchSettings::weather}, {"season", &MatchSettings::season},
    {"grass", &MatchSettings::grass}, {"pitch", &MatchSettings::pitch}, {"ball", &MatchSettings::ball}, {"level", &MatchSettings::level},
    {"injuries", &MatchSettings::injuries}, {"all-styles", &MatchSettings::all_styles}, {"freehand", &MatchSettings::freehand},
    {"better-play", &MatchSettings::better_play},
    {"substitutions", &MatchSettings::substitutions}, {"extra-substitutions", &MatchSettings::extra_substitutions},
    {"home-condition", &MatchSettings::home_condition}, {"away-condition", &MatchSettings::away_condition},
    {"referee", &MatchSettings::referee}, {"assistant-1", &MatchSettings::assistant_1}, {"assistant-2", &MatchSettings::assistant_2},
    {"home-kit", &MatchSettings::home_kit}, {"away-kit", &MatchSettings::away_kit}, {"condition-seed", &MatchSettings::condition_seed},
    {"entrance-scene", &MatchSettings::entrance_scene}, {"entrance-cup", &MatchSettings::entrance_cup}, {"entrance-stage", &MatchSettings::entrance_stage},
    {"ending-scene", &MatchSettings::ending_scene}, {"ending-cup", &MatchSettings::ending_cup}, {"ending-stage", &MatchSettings::ending_stage}};
// The program's generator is made once, long before a state is saved, and every state brings the same one along: the men's condition for the day
// comes from it. This makes it anew from a seed, as 0x1415870F0 does.
void SeedProgram(uint64_t seed);
bool AllStylesCount();  // the setting all_styles of the match that was put last
bool Freehand();        // the setting freehand of the match that was put last
uint32_t MatchLevel();  // the match level, 0 to 6, of the match that was put last
void SetFreehand(bool on);  // as PutTeams does from its settings
// PES's game plan of the match made anew from the teams' data, as PutTeams does; to be called again when those data change before the match loads.
void RefillPlan(PesCall call);
// The setting of that name, or null.
std::optional<uint32_t>* Setting(MatchSettings& settings, std::string_view name);
// What `with` gives, over what `settings` has.
void Update(MatchSettings& settings, const MatchSettings& with);

// What PES's menus leave for a match: the teams (PES's team numbers), their men, formations and kits, and the settings, in the match's data. To be called
// while no match is loaded: PES's loading takes everything about a team from there. roll: the menus also give every man a condition for the day at random;
// without it each has the one his record in the install holds. False, and nothing changed, when the install lacks one of the teams.
bool PutTeams(PesCall call, uint32_t home, uint32_t away, const MatchSettings& settings, bool roll = true);

// Every setting as the match that PutTeams has laid down is played with it: what was asked, else what PES left there. A scene and the condition seed
// are as asked; the ball stays unnamed while PES has not chosen one.
MatchSettings SettingsInUse(const MatchSettings& asked);
// The referee and his assistants of that match, PES's numbers.
std::array<uint32_t, 3> Officials();
void SetOfficials(const std::array<uint32_t, 3>& officials);
// Those the settings name, the others drawn as PES draws them before every match. The program's generator is left alone: the match's numbers come from it.
void AppointOfficials(const MatchSettings& settings, uint64_t seed);

// The install's teams, "NUMBER<tab>NAME" a line.
void ListTeams();
// For the menus before a match, a line each, its words between tabs:
//   team NUMBER NAME KITS STADIUM STRENGTH   the install's teams; KITS "NUMBER:RRGGBB:RRGGBB,...", the men's; STADIUM their own one's number,
//                                    65535 for none; STRENGTH "FW,MF,DF,HALF STARS", as PES works them out
//   men TEAM CAPTAIN MAN...          the eleven of its line-up by position, "NUMBER SHIRT HEIGHT LOOK NAME" each, HEIGHT in cm, LOOK his appearance record in hex, "-" for none; CAPTAIN: his place among them, from 0; else 255
//   stadium NUMBER RAIN SNOW         whether it may rain or snow there, 0 or 1
//   setting NAME VALUE               what the settings above were left at
void ListForMenus(PesCall call);

// The record of `id` in one of the database's tables, which are sorted by id; 0 when it has none.
uint64_t Record(uint64_t table, uint64_t stride, uint32_t id);

// The owner of the match has taken the old one down and waits for the command to begin another.
bool NoMatchStands();
// That command, as the menus send it.
void StartMatch(PesCall call);
// What the match is played in and with: night, weather, season and ball of the frame. The ball is 0xFFFF before PES has loaded one.
void ReadSurroundings(pes::MatchFrame& frame);
