#include "skills.hpp"

#include <unordered_map>
#include <unordered_set>


#include "give.hpp"
#include "names.hpp"

namespace pes::player_skills {
namespace {

static_assert(std::size(kNames) == int(Skill::kRobbenDrive) - kFirstOfOurs + 1);

// The skill word is full. What PES gives single players and has no bit stands beside it.
struct Given {
  std::unordered_map<uint32_t, uint64_t> of_player;       // by PES's number of the player; only bits of ours
  std::unordered_map<uint32_t, uint32_t> celebration_of;  // a player, and the player whose goal celebration he has
  std::unordered_set<uint32_t> stars;                     // whom the crowd greets as it does PES's own stars
};
Given g_given;

// A number as it stands in PES's memory, without two bits that say how the man was made (PES: 0x141FE40CF takes them off).
constexpr uint32_t Plain(uint32_t player_number) { return player_number & 0x800BFFFF; }

}  // namespace

void Give(uint32_t player_number, uint64_t skills, uint32_t celebrated, bool star) {
  if (skills) g_given.of_player[player_number] |= skills;
  if (celebrated) g_given.celebration_of[player_number] = celebrated;
  if (star) g_given.stars.insert(player_number);
}

uint64_t SkillsOf(uint32_t player_number) {
  if (g_given.of_player.empty()) return 0;
  const auto has = g_given.of_player.find(Plain(player_number));
  return has == g_given.of_player.end() ? 0 : has->second;
}

uint32_t CelebrationOf(uint32_t player_number) {
  const auto has = g_given.celebration_of.find(Plain(player_number));
  return has == g_given.celebration_of.end() ? 0 : has->second;
}

bool IsStar(uint32_t player_number) { return g_given.stars.contains(Plain(player_number)); }

bool NoneGiven() { return g_given.of_player.empty() && g_given.celebration_of.empty() && g_given.stars.empty(); }

}  // namespace pes::player_skills
