// The names of our skills and the goal celebrations of single players: what a team file writes (docs/team-files.md) and skills.cpp reads.
#pragma once
#include <cstdint>
#include <string_view>

namespace pes::player_skills {

// In Skill's order: the first is bit kFirstOfOurs.
inline constexpr std::string_view kNames[] = {
    "All Out",        "Sweeper Keeper", "Feint Artist",  "Lurker",        "Storming Full Back", "Thunder Free Kick",
    "Joga Bonito",    "Step Master",    "Cut-in Touch",  "Curl Master",   "Show Fall",          "Sole Trap",
    "Roulette Touch", "Chapeau Touch",  "Sombrero Touch", "Turning Lean", "Raw Strike",         "Box Crosser",
    "Eighth Move",    "Switch Turn",    "Nedved Drive",  "Outside Touch", "Robben Drive"};

// The men PES has a goal celebration scene for (the table it reads at 0x140478190), by number. A team file numbers their celebrations on from
// PES's own 162, in this order: it never changes, and new ones go to the end.
inline constexpr uint32_t kCelebrated[] = {815,    857,    866,    970,    1631,   2089,   2380,   2453,   2586,   2826,   3497,   4251,
                                           7511,   8639,   36714,  42641,  113370, 115976, 117559, 118718, 121864, 123447, 125740, 130523,
                                           133704, 134567, 134583, 134622, 134632, 134666, 134671, 134684, 136057, 136067, 136074};
inline constexpr int kPesCelebrations = 162;  // EDIT's goal celebrations are 1 to 162; 0 none

}  // namespace pes::player_skills
