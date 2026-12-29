// Player skills of ours, beside PES's 41 cards: what PES 2021 gives to single players by their number, for anybody. Which player has which stands in
// his team file (docs/team-files.md). Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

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

}  // namespace pes::player_skills
