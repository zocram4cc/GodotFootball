// The team file, read and written (docs/team-files.md). Settings, skills and styles carry the names PES 2021's English menu gives them
// (common/menu's all.str); where a value has no name, its number stands.

#include <algorithm>
#include <charconv>
#include <map>
#include <set>

#include "pes/player_skills/names.hpp"
#include "pes/saves/format.hpp"
#include "pes/saves/team.hpp"

namespace pes::saves {
namespace {

using Names = std::span<const std::string_view>;
using player_skills::kCelebrated, player_skills::kPesCelebrations;
constexpr auto& kOurSkills = player_skills::kNames;  // on from PES's 41, bit for bit
constexpr std::string_view kStar = "Star";

constexpr std::string_view kPositions[] = {"GK", "CB", "LB", "RB", "DMF", "CMF", "LMF", "RMF", "AMF", "LWF", "RWF", "SS", "CF"};
// In Ability's order: the short name of a column.
constexpr std::string_view kColumns[kAbilityCount] = {"off", "ctl", "dri", "tig", "low", "lof", "fin", "hea", "plk",
                                                      "cur", "spd", "acc", "kpw", "jmp", "phy", "bal", "sta", "def",
                                                      "win", "agg", "gk",  "cat", "clr", "rfl", "rch"};
constexpr std::string_view kColumnLegend[] = {
    "off offensive awareness, ctl ball control, dri dribbling, tig tight possession, low low pass, lof lofted pass,",
    "fin finishing, hea heading, plk place kicking, cur curl, spd speed, acc acceleration, kpw kicking power, jmp jump,",
    "phy physical contact, bal balance, sta stamina, def defensive awareness, win ball winning, agg aggression,",
    "gk goalkeeper awareness, cat catching, clr clearing, rfl reflexes, rch reach"};
// By PES21's skill number.
constexpr std::string_view kSkills[] = {
    "Scissors Feint", "Flip Flap", "Marseille Turn", "Sombrero", "Cut Behind & Turn", "Scotch Move", "Heading", "Long Range Drive",
    "Knuckle Shot", "Acrobatic Finishing", "Heel Trick", "First-time Shot", "One-touch Pass", "Weighted Pass", "Pinpoint Crossing",
    "Outside Curler", "Rabona", "Low Lofted Pass", "GK Low Punt", "Long Throw", "GK Long Throw", "Gamesmanship", "Man Marking",
    "Track Back", "Acrobatic Clear", "Captaincy", "Super-sub", "Fighting Spirit", "No Look Pass", "Penalty Specialist",
    "GK Penalty Saver", "Chip Shot Control", "Step On Ball Control", "Dipping Shot", "Rising Shots", "GK High Punt", "Interception",
    "Double Touch", "Cross Over Turn", "Long Range Shooting", "Through Passing"};
constexpr std::string_view kStyles[] = {
    "-", "Goal Poacher", "Dummy Runner", "Fox in the Box", "Target Man", "Creative Playmaker", "Prolific Winger", "Roaming Flank",
    "Cross Specialist", "Classic No. 10", "Hole Player", "Box-to-Box", "The Destroyer", "Orchestrator", "Anchor Man",
    "Offensive Full-back", "Full-back Finisher", "Defensive Full-back", "Build Up", "Extra Frontman", "Offensive Goalkeeper",
    "Defensive Goalkeeper"};
constexpr std::string_view kComStyles[] = {"Trickster", "Mazing Run", "Speeding Bullet", "Incisive Run", "Long Ball Expert",
                                           "Early Cross", "Long Ranger"};
constexpr std::string_view kRatings[] = {"no", "B", "A"};
// By PES21's number.
constexpr std::string_view kOrders[] = {
    "off", "Hug the Touchline", "False No. 9", "False Full Backs", "Attacking Full Backs", "Wing Rotation", "Tiki-Taka",
    "Centring Targets", "Defensive", "False Winger", "Anchoring", "Swarm the Box", "Deep Defensive Line", "Gegenpress",
    "Tight Marking", "Counter Target", "Wing Back"};
constexpr uint16_t kTightMarking = 14;
struct Switch {
  std::string_view key;
  std::array<std::string_view, 2> words;
};
constexpr Switch kSwitches[7] = {{"attacking style", {"Counter Attack", "Possession Game"}},
                                 {"build up", {"Long-pass", "Short-pass"}},
                                 {"attacking area", {"Wide", "Centre"}},
                                 {"positioning", {"Maintain Formation", "Flexible"}},
                                 {"defensive style", {"Frontline Pressure", "All-out Defence"}},
                                 {"containment area", {"Centre", "Wide"}},
                                 {"pressuring", {"Aggressive", "Conservative"}}};
constexpr std::string_view kNumbers[] = {"", "few", "medium", "many"};
constexpr std::string_view kFormations[3] = {"kick-off", "in possession", "out of possession"};
constexpr std::string_view kTakers[] = {"long free kick", "short free kick", "2nd taker", "left corner",
                                        "right corner",   "penalty",         "captain"};
constexpr uint8_t Tactics::* kTakerFields[] = {&Tactics::free_kick_long, &Tactics::free_kick_short, &Tactics::free_kick_second,
                                              &Tactics::corner_left,    &Tactics::corner_right,    &Tactics::penalty,
                                              &Tactics::captain};
constexpr size_t kMostCelebration = kPesCelebrations + std::size(kCelebrated);
constexpr size_t kMostPlayers = 40;    // PES21's squad
constexpr size_t kMostExceptions = 5;  // more abilities than this apart from the common one, and a man gets his row of numbers
constexpr size_t kMostName = 61, kMostTeamName = 70, kMostShortName = 4;  // bytes, as the saves' fields hold

// The abilities a version's saves have: PES 17 to 19 know no tight possession and no aggression.
bool Has(int pes, size_t ability) { return pes < 17 || pes > 19 || (ability != kTightPossession && ability != kAggression); }

std::string Lower(std::string_view s) {
  std::string out(s);
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return out;
}

// --- writing ---

// How many bytes the UTF-8 character at `s` takes, 0 when the bytes are not one.
size_t Utf8Bytes(std::string_view s) {
  const uint8_t first = uint8_t(s[0]);
  const size_t n = first < 0x80 ? 1 : (first & 0xE0) == 0xC0 ? 2 : (first & 0xF0) == 0xE0 ? 3 : (first & 0xF8) == 0xF0 ? 4 : 0;
  if (n > s.size()) return 0;
  for (size_t i = 1; i < n; ++i)
    if ((uint8_t(s[i]) & 0xC0) != 0x80) return 0;
  return n;
}

std::string Quoted(std::string_view s) {
  constexpr char kHex[] = "0123456789abcdef";
  std::string out = "\"";
  for (size_t i = 0; i < s.size();) {
    const uint8_t c = uint8_t(s[i]);
    const size_t n = Utf8Bytes(s.substr(i));
    if (c == '"' || c == '\\') {
      out += '\\';
      out += char(c);
    } else if (c < 0x20 || c == 0x7F || n == 0) {
      out += "\\x";
      out += kHex[c >> 4];
      out += kHex[c & 15];
    } else {
      out.append(s.substr(i, n));
      i += n;
      continue;
    }
    ++i;
  }
  return out + '"';
}

size_t Width(std::string_view s) {
  return size_t(std::count_if(s.begin(), s.end(), [](char c) { return (uint8_t(c) & 0xC0) != 0x80; }));
}
std::string Pad(std::string s, size_t width) {
  if (Width(s) < width) s.append(width - Width(s), ' ');
  return s;
}
std::string Right(const std::string& s, size_t width) { return Width(s) < width ? std::string(width - Width(s), ' ') + s : s; }
std::string Right(unsigned v, size_t width) { return Right(std::to_string(v), width); }

// A value's word, or its number when it has none.
std::string Word(uint16_t value, Names names) {
  if (value < names.size() && !names[value].empty()) return std::string(names[value]);
  return std::to_string(value >= kUnknown ? value - kUnknown : value);
}

// How the file names the man at `place` of the squad: his shirt number, or his place when another wears the same.
std::string Man(const Team& team, size_t place) {
  if (place >= team.players.size()) return "-";
  const uint16_t shirt = team.players[place].shirt;
  const auto same = std::count_if(team.players.begin(), team.players.end(), [&](const Player& p) { return p.shirt == shirt; });
  return same == 1 ? std::to_string(shirt) : "@" + std::to_string(place + 1);
}

struct AbilityText {
  std::string text;
  bool table;    // a row of numbers
  bool columns;  // needs the columns' names to be read
};

AbilityText Abilities(const Player& p, int pes) {
  std::map<uint8_t, size_t> count;
  for (size_t i = 0; i < kAbilityCount; ++i)
    if (Has(pes, i) && p.abilities[i]) ++count[*p.abilities[i]];
  if (!count.empty()) {
    const uint8_t common =
        std::max_element(count.begin(), count.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    std::string but;
    size_t exceptions = 0;
    for (size_t i = 0; i < kAbilityCount; ++i) {
      const std::optional<uint8_t> expected = Has(pes, i) ? std::optional<uint8_t>(common) : std::nullopt;
      if (p.abilities[i] == expected) continue;
      but += (exceptions++ ? ", " : " but ") + std::string(kColumns[i]) + " " +
             (p.abilities[i] ? std::to_string(*p.abilities[i]) : "-");
    }
    if (exceptions <= kMostExceptions) return {"all " + std::to_string(common) + but, false, exceptions > 0};
  }
  std::string row;
  for (size_t i = 0; i < kAbilityCount; ++i)
    row += (i ? " " : "") + Right(p.abilities[i] ? std::to_string(*p.abilities[i]) : "-", 3);
  return {row, true, true};
}

void WritePlayers(const Team& team, std::string& out) {
  size_t names = 4, shirts = 8;
  std::vector<AbilityText> abilities;
  bool table = false, columns = false;
  for (const Player& p : team.players) {
    names = std::max(names, Width(Quoted(p.name)));
    shirts = std::max(shirts, Width(Quoted(p.shirt_name)));
    abilities.push_back(Abilities(p, team.pes));
    table |= abilities.back().table;
    columns |= abilities.back().columns;
  }
  out += "\nplayers   # the first eleven start, in this order; the rest are the bench\n";
  out += "# all 77: every ability 77. One that differs stands behind it: all 77 but spd 80, fin 99\n";
  if (columns)
    for (const std::string_view line : kColumnLegend) out += "# " + std::string(line) + "\n";
  std::string head = "# no        id  " + Pad("name", names) + " " + Pad("on shirt", shirts) + " pos age  cm  kg foot  wfu wfa form inj ";
  if (table)
    for (const std::string_view c : kColumns) head += " " + Right(std::string(c), 3);
  else
    head += " abilities";
  out += head + "\n";
  for (size_t i = 0; i < team.players.size(); ++i) {
    const Player& p = team.players[i];
    out += "  " + Pad(std::to_string(p.shirt), 3) + " " + Right(p.id, 8) + "  " + Pad(Quoted(p.name), names) + " " +
           Pad(Quoted(p.shirt_name), shirts) + " " + Pad(Word(p.position, kPositions), 3) + " " + Right(p.age, 3) + " " +
           Right(p.height_cm, 3) + " " + Right(p.weight_kg, 3) + " " + Pad(p.left_footed ? "left" : "right", 5) + " " +
           Right(p.weak_foot_usage, 3) + " " + Right(p.weak_foot_accuracy, 3) + " " + Right(p.form, 4) + " " +
           Right(p.injury_resistance, 3) + "  " + abilities[i].text + "\n";
  }
}

void WriteSkills(const Team& team, std::string& out) {
  size_t names = 4, styles = 1;
  for (const Player& p : team.players) {
    names = std::max(names, Width(Quoted(p.name)));
    styles = std::max(styles, Width(Word(p.style, kStyles)));
  }
  out += "\nskills    # number, name, playing style | skills | com playing styles | also plays (A, B or no) | goal celebrations\n";
  for (size_t i = 0; i < team.players.size(); ++i) {
    const Player& p = team.players[i];
    std::string skills;
    for (size_t k = 0; k < std::size(kSkills); ++k)
      if (p.skills >> k & 1) skills += (skills.empty() ? "" : ", ") + std::string(kSkills[k]);
    for (size_t k = 0; k < std::size(kOurSkills); ++k)
      if (p.skills >> (std::size(kSkills) + k) & 1) skills += (skills.empty() ? "" : ", ") + std::string(kOurSkills[k]);
    if (p.star) skills += (skills.empty() ? "" : ", ") + std::string(kStar);
    std::string line = "  " + Pad(Man(team, i), 3) + " " + Pad(Quoted(p.name), names) + "  " + Pad(Word(p.style, kStyles), styles) +
                       " | " + (skills.empty() ? "-" : skills);
    std::string com;
    for (size_t k = 0; k < std::size(kComStyles); ++k)
      if (p.com_styles >> k & 1) com += (com.empty() ? "" : ", ") + std::string(kComStyles[k]);
    if (!com.empty()) line += " | com " + com;
    std::string also;
    for (size_t k = 0; k < p.ratings.size(); ++k) {
      const uint8_t usual = k == p.position ? 2 : 0;  // at his own position a man is an A without saying
      if (p.ratings[k] != usual) also += (also.empty() ? "" : ", ") + std::string(kPositions[k]) + " " + Word(p.ratings[k], kRatings);
    }
    if (!also.empty()) line += " | also " + also;
    if (p.celebrations[0] || p.celebrations[1]) {
      const auto number = [](uint8_t c) { return c ? std::to_string(c) : std::string("-"); };
      line += " | celebration " + number(p.celebrations[0]) + (p.celebrations[1] ? ", " + number(p.celebrations[1]) : "");
      std::string whose;  // of those that are a player's own
      for (const uint8_t c : p.celebrations)
        if (c > kPesCelebrations && c <= kMostCelebration)
          whose += (whose.empty() ? "  # " : ", ") + std::to_string(c) + " is player " + std::to_string(kCelebrated[c - kPesCelebrations - 1]) + "'s";
      line += whose;
    }
    out += line + "\n";
  }
}

void WriteLooks(const Team& team, std::string& out) {
  if (std::none_of(team.players.begin(), team.players.end(), [](const Player& p) { return p.look.has_value(); })) return;
  out += "\nlooks     # boots and gloves by their numbers; skin 0 to 6, 7 is no skin; sleeves, inners and socks as PES numbers them\n";
  for (size_t i = 0; i < team.players.size(); ++i) {
    if (!team.players[i].look) continue;
    const Look& l = *team.players[i].look;
    out += "  " + Pad(Man(team, i), 3) + " skin " + std::to_string(l.skin) + "  boots " + Pad(std::to_string(l.boots), 4) +
           " gloves " + Pad(std::to_string(l.gloves), 4) + " sleeves " + std::to_string(l.sleeves) + "  inners " +
           std::to_string(l.inners) + "  socks " + std::to_string(l.socks) + "  untucked " + (l.untucked ? "yes" : "no") + "\n";
  }
}

// The bytes of each man's record that have no name: its size, then each run that is not zero as place:bytes, in hex.
void WriteRest(const Team& team, std::string& out) {
  if (std::all_of(team.players.begin(), team.players.end(), [](const Player& p) { return p.rest.empty(); })) return;
  out += "\nrest      # what a man's record holds that has no name yet: its size, then place:bytes in hex. Leave it as it is.\n";
  constexpr char kHex[] = "0123456789abcdef";
  for (size_t i = 0; i < team.players.size(); ++i) {
    const std::vector<uint8_t>& rest = team.players[i].rest;
    if (rest.empty()) continue;
    out += "  " + Pad(Man(team, i), 3) + " " + std::to_string(rest.size());
    for (size_t at = 0; at < rest.size();) {
      if (!rest[at]) {
        ++at;
        continue;
      }
      std::string run;
      const size_t from = at;
      for (size_t last = at; at < rest.size() && at - last < 4; ++at)  // a gap of three zeros does not end a run
        if (rest[at]) last = at;
      size_t end = at;
      while (!rest[end - 1]) --end;
      for (size_t k = from; k < end; ++k) run += {kHex[rest[k] >> 4], kHex[rest[k] & 15]};
      out += " " + std::to_string(from) + ":" + run;
    }
    out += "\n";
  }
}

std::string Order(const Team& team, const Instruction& order) {
  std::string out = Word(order.what, kOrders);
  if (PicksOwnMan(order.what)) return out + " " + Man(team, order.player);
  if (order.what == kTightMarking || order.what >= kUnknown)
    return out + " " + (order.player == kNobody ? std::string("-") : std::to_string(order.player));
  return out;
}

void WritePreset(const Team& team, size_t n, std::string& out) {
  const Preset& p = team.tactics.presets[n];
  const bool first = n == 0;
  out += "\npreset " + std::to_string(n + 1);
  for (size_t earlier = 0; earlier < n; ++earlier)
    if (team.tactics.presets[earlier] == p) {
      out += " = preset " + std::to_string(earlier + 1) + "\n";
      return;
    }
  out += first ? "   # a match starts with this one\n" : "\n";
  const auto line = [&](std::string_view key, const std::string& value, const std::string& note) {
    const std::string text = "  " + Pad(std::string(key), 19) + " " + value;
    out += (first && !note.empty() ? Pad(text, 44) + " # " + note : text) + "\n";
  };
  for (size_t k = 0; k < std::size(kSwitches); ++k) {
    const uint8_t v = p.switches[k];
    line(kSwitches[k].key, Word(v, kSwitches[k].words), v < 2 ? "or " + std::string(kSwitches[k].words[1 - v]) : "");
  }
  line("support range", std::to_string(p.support_range), "1 to 10");
  line("defensive line", std::to_string(p.defensive_line), "1 to 10");
  line("compactness", std::to_string(p.compactness), "1 to 10");
  line("numbers in attack", Word(p.numbers_in_attack, kNumbers), "few, medium or many");
  line("numbers in defence", Word(p.numbers_in_defence, kNumbers), "few, medium or many");
  line("fluid formation", p.fluid ? "on" : "off", "on: the team changes shape with the ball");
  line("attack 1", Order(team, p.attack[0]), "off, Hug the Touchline, False No. 9, False Full Backs, Attacking Full Backs,");
  line("attack 2", Order(team, p.attack[1]), "Wing Rotation, Tiki-Taka, Centring Targets, Defensive n, False Winger, Anchoring n");
  line("defence 1", Order(team, p.defence[0]), "off, Swarm the Box, Deep Defensive Line, Gegenpress, Wing Back,");
  line("defence 2", Order(team, p.defence[1]), "Tight Marking n, Counter Target n");
  if (std::any_of(p.man_marking.begin(), p.man_marking.end(), [](uint8_t m) { return m != kNobody; })) {
    std::string marks;
    for (const uint8_t m : p.man_marking) marks += (marks.empty() ? "" : " ") + (m == kNobody ? std::string("-") : std::to_string(m));
    line("man marking", marks, "");
  }
  // The formations side by side; one the same as an earlier one is named, not repeated.
  std::array<size_t, 3> same{};  // the first formation it equals
  std::string head = "  formation   ";
  for (size_t f = 0; f < 3; ++f) {
    while (!(p.formations[same[f]] == p.formations[f])) ++same[f];
    head += Pad(same[f] == f ? std::string(kFormations[f]) : "= " + std::string(kFormations[same[f]]), 19);
  }
  head.erase(head.find_last_not_of(' ') + 1);
  out += head + (first ? "   # position, x 0 left to 104 right, y from our goal line up to 52" : "") + "\n";
  for (size_t i = 0; i < 11; ++i) {
    std::string row = "    " + Pad(std::to_string(i + 1), 10);
    for (size_t f = 0; f < 3; ++f) {
      const Spot& s = p.formations[f][i];
      row += Pad(same[f] != f ? "" : Pad(Word(s.position, kPositions), 3) + " " + Right(s.x, 3) + " " + Right(s.y, 3), 19);
    }
    row.erase(row.find_last_not_of(' ') + 1);
    if (first && i < team.players.size()) row = Pad(row, 71) + "# " + Man(team, i) + " " + Quoted(team.players[i].name);
    out += row + "\n";
  }
}

// --- reading ---

struct Token {
  std::string text;
  bool quoted = false;
};

using Tokens = std::vector<Token>;

// The words of a line; what follows a # is left out. `mistake`: why the line cannot be read, else left as it is.
Tokens Split(std::string_view line, std::string* mistake) {
  Tokens out;
  const auto hex = [](char c) {
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
  };
  for (size_t i = 0; i < line.size();) {
    const char c = line[i];
    if (c == '#') break;
    if (c == ' ' || c == '\t' || c == '\r') {
      ++i;
    } else if (c == ',' || c == '|') {
      out.push_back({std::string(1, c)});
      ++i;
    } else if (c == '"') {
      Token t{"", true};
      for (++i; i < line.size() && line[i] != '"'; ++i) {
        if (line[i] != '\\') {
          t.text += line[i];
        } else if (i + 1 < line.size() && (line[i + 1] == '"' || line[i + 1] == '\\')) {
          t.text += line[++i];
        } else if (i + 3 < line.size() && line[i + 1] == 'x' && hex(line[i + 2]) >= 0 && hex(line[i + 3]) >= 0) {
          t.text += char(hex(line[i + 2]) * 16 + hex(line[i + 3]));
          i += 3;
        } else {
          *mistake = "after \\ comes \" or \\ or x and two hex digits";
        }
      }
      if (i >= line.size()) *mistake = "a \" is not closed";
      ++i;
      out.push_back(std::move(t));
    } else {
      const size_t end = std::min(line.find_first_of(" \t\r,|#\"", i), line.size());
      out.push_back({std::string(line.substr(i, end - i))});
      i = end;
    }
  }
  return out;
}

// Changes of one letter between two words, to say which name was meant.
size_t Distance(std::string_view a, std::string_view b) {
  std::vector<size_t> row(b.size() + 1);
  for (size_t j = 0; j <= b.size(); ++j) row[j] = j;
  for (size_t i = 1; i <= a.size(); ++i) {
    size_t diagonal = row[0];
    row[0] = i;
    for (size_t j = 1; j <= b.size(); ++j) {
      const size_t above = row[j];
      row[j] = std::min({above + 1, row[j - 1] + 1, diagonal + (a[i - 1] != b[j - 1])});
      diagonal = above;
    }
  }
  return row[b.size()];
}

// "; did you mean 'x'?" when one of `names` is near `word`.
std::string Meant(const std::string& word, std::initializer_list<Names> names) {
  std::string_view best;
  size_t least = 1 + word.size() / 3;  // farther than this is another word
  for (const Names list : names)
    for (const std::string_view name : list)
      if (const size_t d = name.empty() ? least + 1 : Distance(word, Lower(name)); d <= least && (best.empty() || d < least))
        best = name, least = d;
  return best.empty() ? "" : "; did you mean '" + std::string(best) + "'?";
}

// The index of the lower-case `word` in `names`, or -1.
int Find(const std::string& word, Names names) {
  for (size_t i = 0; i < names.size(); ++i)
    if (!names[i].empty() && word == Lower(names[i])) return int(i);
  return -1;
}

// One team: its lines from the 'team' line on.
class Reader {
 public:
  explicit Reader(std::vector<std::string>* warnings) : warnings_(warnings) {}
  void Take(const Tokens& t, size_t line, const std::string& mistake) {
    line_ = line;
    if (Failed()) return;
    if (!mistake.empty()) return Fail(mistake);
    Line(t);
    if (section_ == Section::kPreset) formation_rows_[preset_] = rows_;
  }
  std::optional<Team> Done(std::string* error);

 private:
  using Span = std::span<const Token>;

  void Fail(const std::string& what) {
    if (error_.empty()) error_ = "line " + std::to_string(line_) + ": " + what;
  }
  bool Failed() const { return !error_.empty(); }

  void Warn(const std::string& what) { warnings_->push_back("line " + std::to_string(line_) + ": " + what); }
  void Line(const Tokens& t);
  void TeamLine(Span t);
  void PlayerLine(Span t);
  void SkillLine(Span t);
  void LookLine(Span t);
  void RestLine(Span t);
  void PresetHeader(Span t);
  void PresetLine(Span t);
  void FormationHeader(Span t);
  void FormationLine(Span t);
  void Entries(Span t, bool takers);
  void Finish();

  // The words of `t` joined, lower case.
  static std::string Words(Span t) {
    std::string out;
    for (const Token& token : t) out += (out.empty() ? "" : " ") + Lower(token.text);
    return out;
  }
  // The pieces of `t` between the separator tokens.
  static std::vector<Span> Cut(Span t, std::string_view separator) {
    std::vector<Span> out;
    size_t from = 0;
    for (size_t i = 0; i <= t.size(); ++i)
      if (i == t.size() || (!t[i].quoted && t[i].text == separator)) {
        out.push_back(t.subspan(from, i - from));
        from = i + 1;
      }
    return out;
  }
  // The number of words of `key` when `t` begins with them, else 0.
  static size_t Begins(Span t, std::string_view key) {
    size_t words = 0;
    for (size_t at = 0; at <= key.size(); ++words) {
      const size_t end = std::min(key.find(' ', at), key.size());
      if (words >= t.size() || t[words].quoted || Lower(t[words].text) != Lower(key.substr(at, end - at))) return 0;
      at = end + 1;
    }
    return words;
  }

  uint32_t Number(const std::string& text, uint32_t low, uint32_t high, const std::string& what) {
    uint32_t v = 0;
    const auto [end, problem] = std::from_chars(text.data(), text.data() + text.size(), v);
    if (problem != std::errc{} || end != text.data() + text.size())
      Fail(what + " wants a number from " + std::to_string(low) + " to " + std::to_string(high) + ", found '" + text + "'");
    else if (v < low || v > high)
      Fail(what + " must be " + std::to_string(low) + " to " + std::to_string(high) + ", found " + text);
    else
      return v;
    return low;
  }
  // The index of `word` in `names`; kUnknown + the number for a number, which is how a save's value without a name is written.
  uint16_t Value(const std::string& word, Names names, const std::string& what) {
    for (size_t i = 0; i < names.size(); ++i)
      if (!names[i].empty() && word == Lower(names[i])) return uint16_t(i);
    uint32_t raw = 0;
    const auto [end, problem] = std::from_chars(word.data(), word.data() + word.size(), raw);
    if (problem == std::errc{} && end == word.data() + word.size() && raw <= 255) return uint16_t(kUnknown + raw);
    std::string choices;
    for (const std::string_view name : names)
      if (!name.empty()) choices += (choices.empty() ? "" : ", ") + std::string(name);
    Fail("unknown " + what + " '" + word + "'" + Meant(word, {names}) + " It can be: " + choices);
    return 0;
  }
  bool OnOff(const std::string& word, const std::string& what, std::string_view on = "on", std::string_view off = "off") {
    if (word != on && word != off) Fail(what + " wants " + std::string(on) + " or " + std::string(off) + ", found '" + word + "'");
    return word == on;
  }
  std::string Name(const Token& t, size_t most, const std::string& what) {
    if (!t.quoted) Fail(what + " goes in \"quotes\", found '" + t.text + "'");
    if (t.text.size() > most) Fail(what + " is longer than " + std::to_string(most) + " bytes");
    return t.text;
  }
  // The place in the squad of the man `word` names; kNobody for "-".
  uint8_t ManAt(const std::string& word) {
    if (word == "-") return kNobody;
    if (word.starts_with('@'))
      return uint8_t(Number(word.substr(1), 1, uint32_t(std::max<size_t>(team_.players.size(), 1)), "a place in the list") - 1);
    const uint32_t shirt = Number(word, 0, 999, "a shirt number");
    size_t found = 0, place = 0;
    for (size_t i = 0; i < team_.players.size(); ++i)
      if (team_.players[i].shirt == shirt) ++found, place = i;
    if (found == 0) Fail("no player wears number " + word);
    if (found > 1) Fail("more than one player wears number " + word + "; write @ and his place in the list, like @3");
    return found == 1 ? uint8_t(place) : kNobody;
  }

  enum class Section { kNone, kPlayers, kSkills, kLooks, kRest, kPreset, kTakers, kAuto, kUnknown };

  Team team_;
  std::string error_;
  size_t line_ = 0;
  Section section_ = Section::kNone;
  size_t players_line_ = 0;           // of the 'players' heading; 0 not seen
  std::array<size_t, 3> preset_line_{};  // of each preset's heading; 0 not seen
  uint64_t with_skills_ = 0, with_look_ = 0, with_rest_ = 0;  // the places that have their line
  // What of each preset has been said, by key; a preset that is a copy has all.
  size_t preset_ = 0;
  std::array<std::map<std::string, size_t>, 3> said_;
  std::array<bool, 3> copied_{};
  std::array<std::optional<size_t>, 3> columns_{};  // of the formation being read: where each formation's cells come from
  size_t rows_ = 0;                                  // of it
  std::map<std::string, size_t> entries_;            // of "set pieces" and "auto"
  std::array<size_t, 3> formation_rows_{};            // of each preset's formation table
  std::vector<std::string>* warnings_;
};

void Reader::TeamLine(Span t) {
  if (t.size() < 5 || Lower(t[3].text) != "short" || (t.size() != 5 && (t.size() != 7 || Lower(t[5].text) != "pes")))
    return Fail("expected: team NUMBER \"NAME\" short \"SHORT\" [pes YEAR]");
  team_.number = Number(t[1].text, 0, UINT32_MAX, "the team's number");
  team_.name = Name(t[2], kMostTeamName, "the team's name");
  team_.short_name = Name(t[4], kMostShortName, "the short name");
  if (t.size() == 7) team_.pes = int(Number(t[6].text, 2017, 2021, "pes") - 2000);
}

void Reader::PlayerLine(Span t) {
  constexpr size_t kBeforeAbilities = 13;
  if (team_.players.size() == kMostPlayers) return Fail("a squad has at most " + std::to_string(kMostPlayers) + " players");
  if (t.size() <= kBeforeAbilities)
    return Fail("a player's line is: number id \"name\" \"on shirt\" position age cm kg foot wfu wfa form inj abilities");
  Player p;
  p.shirt = uint16_t(Number(t[0].text, 0, 999, "the shirt number"));
  p.id = Number(t[1].text, 1, UINT32_MAX, "the player's id");
  p.name = Name(t[2], kMostName, "the player's name");
  p.shirt_name = Name(t[3], kMostName, "the name on the shirt");
  p.position = Value(Lower(t[4].text), kPositions, "position");
  p.age = uint8_t(Number(t[5].text, 0, 63, "age"));
  p.height_cm = uint8_t(Number(t[6].text, 0, 255, "height"));
  p.weight_kg = uint8_t(Number(t[7].text, 0, 255, "weight"));
  p.left_footed = OnOff(Lower(t[8].text), "foot", "left", "right");
  p.weak_foot_usage = uint8_t(Number(t[9].text, 1, 4, "wfu (weak foot use)"));
  p.weak_foot_accuracy = uint8_t(Number(t[10].text, 1, 4, "wfa (weak foot accuracy)"));
  p.form = uint8_t(Number(t[11].text, 1, 8, "form"));
  p.injury_resistance = uint8_t(Number(t[12].text, 1, 3, "inj (injury resistance)"));
  p.ratings.fill(0);
  if (p.position < p.ratings.size()) p.ratings[p.position] = 2;
  const Span rest = t.subspan(kBeforeAbilities);
  const auto ability = [&](std::string_view label, const std::string& word) -> std::optional<uint8_t> {
    if (word == "-") return std::nullopt;
    return uint8_t(Number(word, 40, 99, std::string(label)));
  };
  if (Lower(rest[0].text) == "all") {
    if (rest.size() < 2) return Fail("'all' wants a number: all 77");
    const std::optional<uint8_t> common = ability("all", rest[1].text);
    for (size_t i = 0; i < kAbilityCount; ++i) p.abilities[i] = Has(team_.pes, i) ? common : std::nullopt;
    if (rest.size() > 2) {
      if (Lower(rest[2].text) != "but") return Fail("after 'all " + rest[1].text + "' comes nothing, or 'but spd 80, fin 99'");
      for (const Span one : Cut(rest.subspan(3), ",")) {
        if (one.size() != 2) return Fail("after 'but' come pairs like: spd 80, fin 99");
        const std::string label = Lower(one[0].text);
        const int which = Find(label, kColumns);
        if (which < 0) {
          Warn("unknown ability '" + label + "' skipped" + Meant(label, {kColumns}));
          continue;
        }
        p.abilities[size_t(which)] = ability(kColumns[which], one[1].text);
      }
    }
  } else {
    if (rest.size() != kAbilityCount)
      return Fail("expected 'all 77' or " + std::to_string(kAbilityCount) + " abilities, found " + std::to_string(rest.size()));
    for (size_t i = 0; i < kAbilityCount; ++i) p.abilities[i] = ability(kColumns[i], rest[i].text);
  }
  team_.players.push_back(std::move(p));
}

void Reader::SkillLine(Span t) {
  const uint8_t place = ManAt(t[0].text);
  if (Failed()) return;
  if (place == kNobody) return Fail("a skills line begins with a player's number");
  if (with_skills_ >> place & 1) return Fail("this player has two skills lines");
  with_skills_ |= uint64_t{1} << place;
  Player& p = team_.players[place];
  t = t.subspan(t.size() > 1 && t[1].quoted ? 2 : 1);  // his name is only there to be read
  const std::vector<Span> parts = Cut(t, "|");
  if (parts.size() < 2) return Fail("a skills line is: number \"name\" playing style | skills | com ... | also ...");
  p.style = Value(Words(parts[0]), kStyles, "playing style");
  p.skills = 0;
  p.star = false;
  p.com_styles = 0;
  p.celebrations = {};
  if (Words(parts[1]) != "-")
    for (const Span one : Cut(parts[1], ",")) {
      const std::string word = Words(one);
      if (const int k = Find(word, kSkills); k >= 0)
        p.skills |= uint64_t{1} << k;
      else if (const int ours = Find(word, kOurSkills); ours >= 0)
        p.skills |= uint64_t{1} << (std::size(kSkills) + size_t(ours));
      else if (word == Lower(kStar))
        p.star = true;
      else
        Warn("unknown skill '" + word + "' skipped" + Meant(word, {kSkills, kOurSkills}));
    }
  for (size_t i = 2; i < parts.size(); ++i) {
    const Span part = parts[i];
    const std::string label = part.empty() ? "" : Lower(part[0].text);
    if (label == "com") {
      for (const Span one : Cut(part.subspan(1), ",")) {
        const std::string word = Words(one);
        if (const int k = Find(word, kComStyles); k >= 0)
          p.com_styles |= uint8_t(1u << k);
        else
          Warn("unknown com playing style '" + word + "' skipped" + Meant(word, {kComStyles}));
      }
    } else if (label == "also") {
      for (const Span one : Cut(part.subspan(1), ",")) {
        if (one.size() != 2) return Fail("after 'also' come pairs like: CF B, SS A");
        const uint16_t position = Value(Lower(one[0].text), kPositions, "position");
        const uint16_t rating = Value(Lower(one[1].text), kRatings, "rating");
        if (position >= p.ratings.size()) return Fail("unknown position '" + one[0].text + "'");
        p.ratings[position] = uint8_t(rating >= kUnknown ? rating - kUnknown : rating);
      }
    } else if (label == "celebration") {
      const std::vector<Span> values = Cut(part.subspan(1), ",");
      if (values.size() > p.celebrations.size()) return Fail("a player has two goal celebrations at most");
      for (size_t k = 0; k < values.size(); ++k) {
        if (values[k].size() != 1) return Fail("a goal celebration is a number, or - for none");
        const std::string& word = values[k][0].text;
        p.celebrations[k] = word == "-" ? 0 : uint8_t(Number(word, 0, uint32_t(kMostCelebration), "celebration"));
      }
    } else {
      Warn("'" + (label.empty() ? std::string("|") : label) + "' on a skills line is not known here; skipped");
    }
  }
}

void Reader::LookLine(Span t) {
  const uint8_t place = ManAt(t[0].text);
  if (Failed()) return;
  if (place == kNobody) return Fail("a looks line begins with a player's number");
  if (with_look_ >> place & 1) return Fail("this player has two looks lines");
  with_look_ |= uint64_t{1} << place;
  constexpr std::string_view kKeys[] = {"skin", "boots", "gloves", "sleeves", "inners", "socks", "untucked"};
  if (t.size() != 1 + 2 * std::size(kKeys)) return Fail("a looks line is: number skin 0 boots 0 gloves 0 sleeves 0 inners 0 socks 0 untucked no");
  std::array<std::string, std::size(kKeys)> v;
  for (size_t i = 0; i < std::size(kKeys); ++i) {
    if (Lower(t[1 + 2 * i].text) != kKeys[i]) return Fail("expected '" + std::string(kKeys[i]) + "', found '" + t[1 + 2 * i].text + "'");
    v[i] = Lower(t[2 + 2 * i].text);
  }
  Look l;
  l.skin = uint8_t(Number(v[0], 0, 7, "skin"));
  l.boots = uint16_t(Number(v[1], 0, 16383, "boots"));
  l.gloves = uint16_t(Number(v[2], 0, 16383, "gloves"));
  l.sleeves = uint8_t(Number(v[3], 0, 3, "sleeves"));
  l.inners = uint8_t(Number(v[4], 0, 3, "inners"));
  l.socks = uint8_t(Number(v[5], 0, 3, "socks"));
  l.untucked = OnOff(v[6], "untucked", "yes", "no");
  team_.players[place].look = l;
}

void Reader::RestLine(Span t) {
  const uint8_t place = ManAt(t[0].text);
  if (Failed()) return;
  if (place == kNobody) return Fail("a rest line begins with a player's number");
  if (with_rest_ >> place & 1) return Fail("this player has two rest lines");
  with_rest_ |= uint64_t{1} << place;
  if (t.size() < 2) return Fail("a rest line is: number size place:bytes ...");
  std::vector<uint8_t>& rest = team_.players[place].rest;
  rest.assign(Number(t[1].text, 1, 4096, "the size of a record"), 0);
  for (size_t i = 2; i < t.size(); ++i) {
    const std::string& word = t[i].text;
    const size_t colon = word.find(':');
    if (colon == std::string::npos || (word.size() - colon - 1) % 2) return Fail("expected place:bytes, found '" + word + "'");
    size_t at = Number(word.substr(0, colon), 0, uint32_t(rest.size() - 1), "a place in the record");
    for (size_t k = colon + 1; k < word.size(); k += 2, ++at) {
      uint8_t byte = 0;
      const auto [end, problem] = std::from_chars(&word[k], &word[k] + 2, byte, 16);
      if (problem != std::errc{} || end != &word[k] + 2 || at >= rest.size()) return Fail("'" + word + "' is not bytes within the record");
      rest[at] = byte;
    }
  }
}

void Reader::PresetHeader(Span t) {
  if (t.size() < 2) return Fail("which preset? preset 1, 2 or 3");
  preset_ = Number(t[1].text, 1, 3, "preset") - 1;
  if (preset_line_[preset_]) return Fail("preset " + t[1].text + " is there twice");
  preset_line_[preset_] = line_;
  columns_ = {};
  rows_ = 0;
  if (t.size() == 2) return;
  if (t.size() != 5 || t[2].text != "=" || Lower(t[3].text) != "preset") return Fail("expected: preset 2 = preset 1");
  const size_t other = Number(t[4].text, 1, uint32_t(preset_ ? preset_ : 1), "the preset to copy") - 1;
  if (other == preset_ || !preset_line_[other]) return Fail("a preset copies one written above it");
  team_.tactics.presets[preset_] = team_.tactics.presets[other];
  copied_[preset_] = true;
}

void Reader::PresetLine(Span t) {
  if (copied_[preset_]) return Fail("a preset that copies another has no lines of its own");
  Preset& p = team_.tactics.presets[preset_];
  if (Lower(t[0].text) == "formation") return FormationHeader(t.subspan(1));
  if (rows_ < 11 && columns_[0] && std::all_of(t[0].text.begin(), t[0].text.end(), [](char c) { return c >= '0' && c <= '9'; }))
    return FormationLine(t);
  std::string key;
  size_t words = 0;
  const auto is = [&](std::string_view name) {
    const size_t n = Begins(t, name);
    if (n > words) words = n, key = std::string(name);
  };
  for (const Switch& s : kSwitches) is(s.key);
  for (const std::string_view name : {"support range", "defensive line", "compactness", "numbers in attack", "numbers in defence",
                                      "fluid formation", "attack 1", "attack 2", "defence 1", "defence 2", "man marking"})
    is(name);
  if (!words) return Warn("unknown setting '" + Words(t) + "' skipped" + Meant(Lower(t[0].text), {}));
  if (t.size() == words) return Fail("'" + key + "' wants a value");
  if (!said_[preset_].emplace(key, line_).second) return Fail("'" + key + "' is said twice");
  const Span value = t.subspan(words);
  const std::string word = Words(value);
  for (size_t k = 0; k < std::size(kSwitches); ++k)
    if (key == kSwitches[k].key) {
      const uint16_t v = Value(word, kSwitches[k].words, key);
      p.switches[k] = uint8_t(v >= kUnknown ? v - kUnknown : v);
      return;
    }
  const auto slider = [&] { return uint8_t(Number(word, 1, 10, key)); };
  const auto numbers = [&] {
    const uint16_t v = Value(word, kNumbers, key);
    return uint8_t(v >= kUnknown ? v - kUnknown : v);
  };
  if (key == "support range") p.support_range = slider();
  else if (key == "defensive line") p.defensive_line = slider();
  else if (key == "compactness") p.compactness = slider();
  else if (key == "numbers in attack") p.numbers_in_attack = numbers();
  else if (key == "numbers in defence") p.numbers_in_defence = numbers();
  else if (key == "fluid formation") p.fluid = OnOff(word, key);
  else if (key == "man marking") {
    if (value.size() != p.man_marking.size()) return Fail("man marking wants eleven values, numbers or -");
    for (size_t i = 0; i < value.size(); ++i)
      p.man_marking[i] = value[i].text == "-" ? kNobody : uint8_t(Number(value[i].text, 0, 254, key));
  } else {
    Instruction& order = (key.starts_with("attack") ? p.attack : p.defence)[key.back() - '1'];
    // The instruction's words, then the man for those that pick one.
    size_t of_name = 0;
    order = {};
    for (size_t i = 0; i < std::size(kOrders); ++i)
      if (Begins(value, kOrders[i]) > of_name) of_name = Begins(value, kOrders[i]), order.what = uint16_t(i);
    if (!of_name) order.what = Value(Lower(value[0].text), kOrders, "instruction"), of_name = 1;
    const Span who = value.subspan(of_name);
    const bool own = PicksOwnMan(order.what), number = order.what == kTightMarking || order.what >= kUnknown;
    if (who.size() != size_t(own || number))
      return Fail(own || number ? "this instruction wants a number (or -) behind it" : "this instruction picks no man");
    if (own)
      order.player = ManAt(who[0].text);
    else if (number)
      order.player = who[0].text == "-" ? kNobody : uint8_t(Number(who[0].text, 0, 254, key));
  }
}

// t: the heads of the three columns, each the formation's name or "= " and the name of an earlier one.
void Reader::FormationHeader(Span t) {
  if (columns_[0]) return Fail("a preset has one 'formation' table");
  size_t at = 0;
  for (size_t f = 0; f < 3; ++f) {
    if (at < t.size() && t[at].text == "=") {
      ++at;
      size_t other = 0, words = 0;
      while (other < f && !(words = Begins(t.subspan(at), kFormations[other]))) ++other;
      if (other == f) return Fail("after '=' comes the name of a formation to the left");
      columns_[f] = *columns_[other];
      at += words;
    } else {
      const size_t words = Begins(t.subspan(at), kFormations[f]);
      if (!words) return Fail("expected: formation kick-off, in possession, out of possession (or '= kick-off' for one the same)");
      columns_[f] = f;
      at += words;
    }
  }
  if (at != t.size()) return Fail("a formation table has three columns");
}

void Reader::FormationLine(Span t) {
  Preset& p = team_.tactics.presets[preset_];
  if (Number(t[0].text, 1, 11, "the line of a formation") != rows_ + 1)
    return Fail("expected line " + std::to_string(rows_ + 1) + " of the formation");
  size_t at = 1;
  for (size_t f = 0; f < 3; ++f) {
    if (*columns_[f] != f) continue;
    if (t.size() < at + 3) return Fail("each formation wants: position x y");
    Spot& s = p.formations[f][rows_];
    s.position = Value(Lower(t[at].text), kPositions, "position");
    s.x = uint8_t(Number(t[at + 1].text, 0, 104, "x"));
    s.y = uint8_t(Number(t[at + 2].text, 0, 52, "y"));
    at += 3;
  }
  if (at != t.size()) return Fail("too many values for the formations named above");
  for (size_t f = 0; f < 3; ++f) p.formations[f][rows_] = p.formations[*columns_[f]][rows_];
  ++rows_;
}

// "key value, key value" of "set pieces" (takers) or "auto".
void Reader::Entries(Span t, bool takers) {
  Tactics& tactics = team_.tactics;
  for (const Span one : Cut(t, ",")) {
    if (one.empty()) continue;
    std::string key;
    size_t words = 0;
    const auto is = [&](std::string_view name) {
      const size_t n = Begins(one, name);
      if (n > words) words = n, key = std::string(name);
    };
    if (takers) {
      for (const std::string_view name : kTakers) is(name);
      is("join attack");
    } else {
      for (const std::string_view name : {"substitutions", "offside trap", "change preset tactics", "change attack/defence level",
                                          "switch preset tactics", "lineup select"})
        is(name);
    }
    if (!words) {
      Warn("unknown setting '" + Words(one) + "' skipped");
      continue;
    }
    if (!entries_.emplace(key, line_).second) return Fail("'" + key + "' is said twice");
    const Span value = one.subspan(words);
    if (value.size() != (key == "join attack" ? 3u : 1u))
      return Fail("'" + key + "' wants " + (key == "join attack" ? "three values" : "one value"));
    const std::string word = Lower(value[0].text);
    const auto level = [&] { return word == "off" ? uint8_t{0} : uint8_t(Number(word, 0, 255, key)); };
    if (key == "join attack") {
      for (size_t i = 0; i < 3; ++i) tactics.join_attack[i] = ManAt(value[i].text);
    } else if (takers) {
      tactics.*kTakerFields[std::find(std::begin(kTakers), std::end(kTakers), key) - std::begin(kTakers)] = ManAt(word);
    } else if (key == "substitutions") {
      tactics.auto_substitutions = level();
    } else if (key == "offside trap") {
      tactics.auto_offside_trap = OnOff(word, key);
    } else if (key == "change preset tactics") {
      tactics.auto_change_preset = OnOff(word, key);
    } else if (key == "change attack/defence level") {
      tactics.auto_attack_level = OnOff(word, key);
    } else if (key == "switch preset tactics") {
      tactics.switch_presets = OnOff(word, key);
    } else {
      tactics.auto_lineup = level();
    }
  }
}

void Reader::Line(const Tokens& tokens) {
  Span t = tokens;
  const std::string first = t[0].quoted ? "" : Lower(t[0].text);
  if (first == "team") return TeamLine(t);
  if (first == "players" && t.size() == 1) {
    if (players_line_) return Fail("there is a second 'players' list");
    players_line_ = line_;
    section_ = Section::kPlayers;
    return;
  }
  const bool skills = first == "skills" && t.size() == 1, looks = first == "looks" && t.size() == 1, rest = first == "rest" && t.size() == 1,
             takers = Begins(t, "set pieces"), automatic = first == "auto";
  if (skills || looks || rest || takers || automatic || first == "preset") {
    if (!players_line_) return Fail("the 'players' list comes first");
    section_ = skills      ? Section::kSkills
               : looks     ? Section::kLooks
               : rest      ? Section::kRest
               : takers    ? Section::kTakers
               : automatic ? Section::kAuto
                           : Section::kPreset;
    if (first == "preset") return PresetHeader(t);
    if (takers) return Entries(t.subspan(2), true);
    if (automatic) return Entries(t.subspan(1), false);
    return;
  }
  // A heading this version does not know: its whole block is skipped.
  if (t.size() == 1 && !t[0].quoted && std::all_of(first.begin(), first.end(), [](char c) { return c >= 'a' && c <= 'z'; })) {
    section_ = Section::kUnknown;
    return Warn("'" + first + "' is not known here; its block is skipped");
  }
  switch (section_) {
    case Section::kNone: return Fail("expected 'players'");
    case Section::kPlayers: return PlayerLine(t);
    case Section::kSkills: return SkillLine(t);
    case Section::kLooks: return LookLine(t);
    case Section::kRest: return RestLine(t);
    case Section::kPreset: return PresetLine(t);
    case Section::kTakers: return Entries(t, true);
    case Section::kAuto: return Entries(t, false);
    case Section::kUnknown: return;
  }
}

void Reader::Finish() {
  if (!players_line_) return Fail("there is no 'players' list");
  if (!team_.players.empty() && team_.players.size() < 11) {
    line_ = players_line_;
    return Fail("the squad has " + std::to_string(team_.players.size()) + " players; a team needs eleven at least");
  }
  for (size_t n = 0; n < 3; ++n) {
    const std::string preset = "preset " + std::to_string(n + 1);
    if (!preset_line_[n]) return Fail(preset + " is missing");
    if (copied_[n]) continue;
    line_ = preset_line_[n];
    for (const Switch& s : kSwitches)
      if (!said_[n].count(std::string(s.key))) return Fail(preset + " has no '" + std::string(s.key) + "'");
    for (const char* key : {"support range", "defensive line", "compactness", "numbers in attack", "numbers in defence",
                            "fluid formation", "attack 1", "attack 2", "defence 1", "defence 2"})
      if (!said_[n].count(key)) return Fail(preset + " has no '" + key + "'");
  }
  for (const std::string_view key : kTakers)
    if (!entries_.count(std::string(key))) return Fail("'set pieces' has no '" + std::string(key) + "'");
  for (const char* key : {"join attack", "substitutions", "offside trap", "change preset tactics", "change attack/defence level",
                          "lineup select"})
    if (!entries_.count(key)) return Fail("there is no '" + std::string(key) + "' in 'set pieces' or 'auto'");
}

std::optional<Team> Reader::Done(std::string* error) {
  for (size_t n = 0; n < 3 && !Failed(); ++n)
    if (preset_line_[n] && !copied_[n] && formation_rows_[n] != 11) {
      line_ = preset_line_[n];
      Fail("preset " + std::to_string(n + 1) + " has " + std::to_string(formation_rows_[n]) + " formation lines; it needs eleven");
    }
  if (!Failed()) Finish();
  if (Failed()) {
    *error = error_;
    return std::nullopt;
  }
  return std::move(team_);
}

void WriteTeam(const Team& team, std::string& out);

}  // namespace

std::vector<Team> ReadTeamFiles(std::string_view text, std::vector<std::string>* errors, std::vector<std::string>* warnings) {
  std::vector<Team> teams;
  std::set<uint32_t> numbers;
  std::optional<Reader> reader;
  size_t line = 0, team_line = 0;
  const auto fail = [&](size_t at, const std::string& what) { errors->push_back("line " + std::to_string(at) + ": " + what); };
  const auto finish = [&] {
    if (!reader) return;
    std::string error;
    if (std::optional<Team> team = reader->Done(&error)) {
      if (numbers.insert(team->number).second)
        teams.push_back(std::move(*team));
      else
        fail(team_line, "there is a second team " + std::to_string(team->number));
    } else {
      errors->push_back(error);
    }
    reader.reset();
  };
  if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);  // some editors put this mark first
  std::array<std::string, 2> header;  // what 'version' and 'kind' say
  size_t header_lines = 0;
  for (size_t at = 0; at < text.size();) {
    const size_t end = std::min(text.find('\n', at), text.size());
    ++line;
    std::string mistake;
    const Tokens tokens = Split(text.substr(at, end - at), &mistake);
    at = end + 1;
    if (tokens.empty() && mistake.empty()) continue;
    if (header_lines < header.size()) {
      constexpr std::string_view kKeys[] = {"version", "kind"};
      if (tokens.size() == 2 && Lower(tokens[0].text) == kKeys[header_lines]) header[header_lines++] = Lower(tokens[1].text);
      else header_lines = header.size();
      if (header_lines < header.size()) continue;
      const bool both = !header[1].empty();
      if (const std::string wrong = HeaderMistake(header[0], header[1], "team"); !wrong.empty()) {
        fail(line, wrong);
        return teams;
      }
      if (both) continue;
    }
    if (!tokens.empty() && !tokens[0].quoted && Lower(tokens[0].text) == "team") {
      finish();
      reader.emplace(warnings);
      team_line = line;
    } else if (!reader) {
      fail(line, "after the header comes: team NUMBER \"NAME\" short \"SHORT\"");
      return teams;
    }
    reader->Take(tokens, line, mistake);
  }
  finish();
  if (header_lines < header.size() || header[1].empty()) {
    if (const std::string wrong = HeaderMistake(header[0], header[1], "team"); !wrong.empty() && errors->empty()) fail(line, wrong);
  } else if (teams.empty() && errors->empty()) {
    fail(line, "there is no 'team' line");
  }
  return teams;
}

std::optional<Team> ReadTeamFile(std::string_view text, std::string* error, std::vector<std::string>* warnings) {
  std::vector<std::string> errors, unheard;
  std::vector<Team> teams = ReadTeamFiles(text, &errors, warnings ? warnings : &unheard);
  if (!errors.empty()) {
    *error = errors.front();
  } else if (teams.size() != 1) {
    *error = "the file holds " + std::to_string(teams.size()) + " teams; one is wanted";
  } else {
    return std::move(teams.front());
  }
  return std::nullopt;
}

namespace {

void WriteTeam(const Team& team, std::string& out) {
  out +=
      "# A team for GodotFootball: change it in any text editor (docs/team-files.md). '#' starts a comment.\n"
      "# A man is named by his shirt number, or @3 for the third of the list; '-' is nobody.\n"
      "# A name in the skills list or behind '#' is only a help: the numbers and the order of the players count.\n";
  if (team.pes >= 17 && team.pes <= 19)
    out += "# PES 20" + std::to_string(team.pes) + " has no tight possession (tig) and no aggression (agg)" +
           (team.pes < 19 ? ", and no 'switch preset tactics'." : ".") + "\n";
  out += "team " + std::to_string(team.number) + " " + Quoted(team.name) + " short " + Quoted(team.short_name);
  if (team.pes) out += " pes " + std::to_string(2000 + team.pes);
  out += "\n";
  WritePlayers(team, out);
  WriteSkills(team, out);
  WriteLooks(team, out);
  WriteRest(team, out);
  for (size_t n = 0; n < 3; ++n) WritePreset(team, n, out);

  const Tactics& t = team.tactics;
  out += "\nset pieces   ";
  for (size_t i = 0; i < std::size(kTakers); ++i)
    out += std::string(kTakers[i]) + " " + Man(team, t.*kTakerFields[i]) + (i == 4 ? "\n             " : ", ");
  out += "join attack " + Man(team, t.join_attack[0]) + " " + Man(team, t.join_attack[1]) + " " + Man(team, t.join_attack[2]) + "\n";
  const auto onoff = [](bool on) { return std::string(on ? "on" : "off"); };
  const auto level = [](uint8_t v) { return v ? std::to_string(v) : std::string("off"); };
  out += "auto         substitutions " + level(t.auto_substitutions) + ", offside trap " + onoff(t.auto_offside_trap) +
         ", change preset tactics " + onoff(t.auto_change_preset) + "\n             change attack/defence level " +
         onoff(t.auto_attack_level);
  if (t.switch_presets) out += ", switch preset tactics " + onoff(*t.switch_presets);
  out += ", lineup select " + level(t.auto_lineup) + "\n";
}

}  // namespace

std::string WriteTeamFiles(std::span<const Team> teams) {
  std::string out = FileHeader("team");
  for (const Team& team : teams) {
    out += '\n';
    WriteTeam(team, out);
  }
  return out;
}

std::string WriteTeamFile(const Team& team) { return WriteTeamFiles({&team, 1}); }

}  // namespace pes::saves
