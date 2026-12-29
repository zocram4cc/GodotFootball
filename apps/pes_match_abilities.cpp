#include "pes_match_abilities.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>

std::string FillMissingAbilities(pes::saves::Team& team) {
  using namespace pes::saves;
  bool borrowed = false;
  for (Player& man : team.players) {
    auto& abilities = man.abilities;
    const auto first = std::find_if(abilities.begin(), abilities.end(), [](const auto& value) { return value.has_value(); });
    if (first == abilities.end()) continue;
    const std::optional<uint8_t> same = *first;
    if (std::all_of(abilities.begin(), abilities.end(), [&](const auto& value) { return !value || value == same; })) {
      std::fill(abilities.begin(), abilities.end(), same);
      continue;
    }
    for (const auto& [missing, from] : {std::pair{kTightPossession, kDribbling}, std::pair{kAggression, kBallWinning}})
      if (!abilities[missing] && abilities[from]) abilities[missing] = abilities[from], borrowed = true;
  }
  if (!borrowed) return "";
  const std::string who = team.pes >= 17 && team.pes <= 19 ? "PES 20" + std::to_string(team.pes) + " has" : "the team file has";
  return who + " no Tight Possession and no Aggression: taken from Dribbling and Ball Winning; write them into the team file to choose others";
}
