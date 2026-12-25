#include "skills.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <optional>

namespace pes::player_skills {
namespace {

struct Card {
  std::string_view name;
  Skill skill;
};
constexpr Card kCards[] = {{"All Out", Skill::kAllOut},
                           {"Sweeper Keeper", Skill::kSweeperKeeper},
                           {"Feint Artist", Skill::kFeintArtist},
                           {"Lurker", Skill::kLurker},
                           {"Storming Full Back", Skill::kStormingFullBack},
                           {"Thunder Free Kick", Skill::kThunderFreeKick}};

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

const Card* CardNamed(std::string_view name) {
  const auto* card = std::find_if(std::begin(kCards), std::end(kCards), [&](const Card& c) { return IsSameName(c.name, name); });
  return card == std::end(kCards) ? nullptr : card;
}

std::optional<uint32_t> NumberIn(std::string_view text) {
  uint32_t number = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
  return error == std::errc{} && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
}

std::string Quoted(std::string_view text) { return '"' + std::string(text) + '"'; }

}  // namespace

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
      if (const Card* card = CardNamed(name)) list.of_player[*number] |= BitOf(card->skill);
      else problem("no skill " + Quoted(name));
    }
  }
  return list;
}

}  // namespace pes::player_skills
