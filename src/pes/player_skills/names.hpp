// The names of our skills and the goal celebrations of single players: what a team file writes (docs/edit.md) and skills.cpp reads.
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
// Behind each: its number in a team file, and the player (docs/re/pes-re-special-players.md).
inline constexpr uint32_t kCelebrated[] = {
    815,     // 163 David Beckham
    857,     // 164 Pep Guardiola
    866,     // 165 Xavi
    970,     // 166 Francesco Totti
    1631,    // 167 Ronaldinho
    2089,    // 168 Rafael van der Vaart
    2380,    // 169 Frank Rijkaard
    2453,    // 170 Diego Maradona
    2586,    // 171 Zlatan Ibrahimović
    2826,    // 172 Paul Gascoigne
    3497,    // 173 Diego Forlán
    4251,    // 174 Xabi Alonso
    7511,    // 175 Lionel Messi
    8639,    // 176 Gerard Piqué
    36714,   // 177 Arturo Vidal
    42641,   // 178 Philippe Coutinho
    113370,  // 179 Jan Koller
    115976,  // 180 Guti
    117559,  // 181 Diego Maradona
    118718,  // 182 David Beckham
    121864,  // 183 Takefusa Kubo
    123447,  // 184 David Beckham
    125740,  // 185 Krzysztof Piątek
    130523,  // 186 Ronaldinho
    133704,  // 187 Ronaldinho
    134567,  // 188 Xavi
    134583,  // 189 Pep Guardiola
    134622,  // 190 Rafael van der Vaart
    134632,  // 191 Frank Rijkaard
    134666,  // 192 Jan Koller
    134671,  // 193 Guti
    134684,  // 194 Zlatan Ibrahimović, inferred: the same scene as 171
    136057,  // 195 Pep Guardiola
    136067,  // 196 Frank Rijkaard
    136074,  // 197 Xavi
};
inline constexpr int kPesCelebrations = 162;  // EDIT's goal celebrations are 1 to 162; 0 none

}  // namespace pes::player_skills
