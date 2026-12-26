// Player skills of ours, beside PES's 41 cards: what PES 2021 gives to single players by their number, for anybody. Which player has which stands in
// a text file (README.md). Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace pes::player_skills {

// The bits of PES's skill word. PES's own cards are 0 to 40; it neither sets nor reads the rest (docs/re/pes-re-special-players.md).
// Bit 63 is the last there is. A save of who has what is by name, so the order may only grow at the end.
enum class Skill : int { kAllOut = 41, kSweeperKeeper, kFeintArtist, kLurker, kStormingFullBack, kThunderFreeKick, kJogaBonito, kStepMaster, kCutInTouch,
                         kCurlMaster, kShowFall, kSoleTrap, kRouletteTouch, kChapeauTouch, kSombreroTouch, kTurningLean, kRawStrike, kBoxCrosser,
                         kEighthMove, kSwitchTurn, kNedvedDrive, kOutsideTouch, kRobbenDrive };
inline constexpr int kFirstOfOurs = 41;
inline constexpr uint64_t kPesSkills = (uint64_t{1} << kFirstOfOurs) - 1;

constexpr uint64_t BitOf(Skill skill) { return uint64_t{1} << int(skill); }
constexpr bool Has(uint64_t skills, Skill skill) { return (skills & BitOf(skill)) != 0; }

struct SkillList {
  std::unordered_map<uint32_t, uint64_t> of_player;  // by PES's number of the player; only bits of ours
  std::vector<std::string> problems;                 // what was not understood, with its line
};
// Lines "NUMBER: Skill, Skill". What follows a # is a comment. Names are read without regard to case.
SkillList ReadSkillList(std::string_view text);

}  // namespace pes::player_skills
