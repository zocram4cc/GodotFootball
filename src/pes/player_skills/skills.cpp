#include "skills.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <optional>
#include <utility>

#include "give.hpp"
#include "names.hpp"

namespace pes::player_skills {
namespace {

SkillList g_given;

static_assert(std::size(kNames) == int(Skill::kRobbenDrive) - kFirstOfOurs + 1);
static_assert(std::ranges::is_sorted(kCelebrated));

std::string_view Trimmed(std::string_view text) {
  constexpr std::string_view kSpace = " \t\r";
  const size_t first = text.find_first_not_of(kSpace);
  return first == std::string_view::npos ? std::string_view{} : text.substr(first, text.find_last_not_of(kSpace) - first + 1);
}

// The part before the next `end`, which `text` then goes on behind.
std::string_view TakeUntil(std::string_view& text, char end) {
  const size_t at = text.find(end);
  const std::string_view part = text.substr(0, at);
  text = at == std::string_view::npos ? std::string_view{} : text.substr(at + 1);
  return part;
}

bool IsSameName(std::string_view a, std::string_view b) {
  return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

std::optional<Skill> SkillNamed(std::string_view name) {
  for (size_t i = 0; i < std::size(kNames); ++i)
    if (IsSameName(kNames[i], name)) return Skill(kFirstOfOurs + int(i));
  return std::nullopt;
}

constexpr std::string_view kStar = "Star", kCelebrationOf = "Celebration of ";

std::optional<uint32_t> NumberIn(std::string_view text) {
  uint32_t number = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
  return error == std::errc{} && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
}

std::string Quoted(std::string_view text) { return '"' + std::string(text) + '"'; }

// A number as it stands in PES's memory, without two bits that say how the man was made (PES: 0x141FE40CF takes them off).
constexpr uint32_t Plain(uint32_t player_number) { return player_number & 0x800BFFFF; }

}  // namespace

void HandOut(SkillList list) { g_given = std::move(list); }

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

SkillList ReadSkillList(std::string_view text) {
  SkillList list;
  for (int line_number = 1; !text.empty(); ++line_number) {
    std::string_view line = TakeUntil(text, '\n');
    line = Trimmed(TakeUntil(line, '#'));
    if (line.empty()) continue;
    const auto problem = [&](const std::string& what) { list.problems.push_back("line " + std::to_string(line_number) + ": " + what); };
    if (line.find(':') == std::string_view::npos) {
      problem("no colon after the player's number");
      continue;
    }
    const std::string_view player = Trimmed(TakeUntil(line, ':'));
    const auto number = NumberIn(player);
    if (!number) {
      problem(Quoted(player) + " is no player's number");
      continue;
    }
    while (!line.empty()) {
      const std::string_view name = Trimmed(TakeUntil(line, ','));
      if (const std::optional<Skill> skill = SkillNamed(name)) {
        list.of_player[*number] |= BitOf(*skill);
      } else if (IsSameName(name, kStar)) {
        list.stars.insert(*number);
      } else if (IsSameName(name.substr(0, kCelebrationOf.size()), kCelebrationOf)) {
        const std::string_view whose = Trimmed(name.substr(kCelebrationOf.size()));
        const auto celebrated = NumberIn(whose);
        if (celebrated && std::ranges::binary_search(kCelebrated, *celebrated)) list.celebration_of[*number] = *celebrated;
        else problem("PES has no goal celebration of " + Quoted(whose));
      } else {
        problem("no skill " + Quoted(name));
      }
    }
  }
  return list;
}

}  // namespace pes::player_skills
