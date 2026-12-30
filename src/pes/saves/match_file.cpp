#include "pes/saves/match_file.hpp"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <system_error>
#include <tuple>

#include "os/file.hpp"
#include "pes/exe.hpp"
#include "pes/saves/format.hpp"

namespace pes::saves {
namespace {

constexpr std::string_view kSides[2] = {"home", "away"};

// FNV-1a, eight bytes a step where there are eight: no one forges these, they tell one thing from another.
class Hash {
 public:
  void Add(const void* data, size_t size) {
    const auto* bytes = static_cast<const uint8_t*>(data);
    for (; size >= sizeof(uint64_t); bytes += sizeof(uint64_t), size -= sizeof(uint64_t)) {
      uint64_t word;
      std::memcpy(&word, bytes, sizeof word);
      Mix(word);
    }
    for (size_t i = 0; i < size; ++i) Mix(bytes[i]);
  }
  void Add(std::string_view text) { Add(text.data(), text.size()); }
  uint64_t Value() const { return value_; }

 private:
  void Mix(uint64_t word) { value_ = (value_ ^ word) * 1099511628211ull; }
  uint64_t value_ = 1469598103934665603ull;
};

std::string Hex(uint64_t value, size_t digits = 0) {
  char text[16];
  const char* const end = std::to_chars(text, text + sizeof text, value, 16).ptr;
  const size_t size = size_t(end - text);
  return std::string(size < digits ? digits - size : 0, '0') + std::string(text, size);
}

// The whole of `text` as a number; false when it is none.
template <class T>
bool Number(std::string_view text, T& out, int base = 10) {
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), out, base);
  return !text.empty() && error == std::errc{} && end == text.data() + text.size();
}

std::string Line(std::string_view name, std::string_view value) {
  std::string line = "  " + std::string(name);
  line.resize(std::max(line.size() + 1, size_t(24)), ' ');
  return line + std::string(value) + "\n";
}

std::string Framed(int frame, std::string_view what) {
  std::string line = "  " + std::to_string(frame);
  line.resize(std::max(line.size() + 1, size_t(10)), ' ');
  return line + std::string(what) + "\n";
}

std::string Score(const std::array<uint8_t, 2>& score) { return std::to_string(score[0]) + "-" + std::to_string(score[1]); }

std::string Told(const std::array<uint8_t, 2>& score, const std::optional<std::array<uint8_t, 2>>& shoot_out) {
  return Score(score) + (shoot_out ? " (" + Score(*shoot_out) + " on penalties)" : "");
}

bool ReadScore(std::string_view text, std::array<uint8_t, 2>& out) {
  const size_t dash = text.find('-');
  return dash != std::string_view::npos && Number(text.substr(0, dash), out[0]) && Number(text.substr(dash + 1), out[1]);
}

std::string_view Trimmed(std::string_view s) {
  const size_t from = s.find_first_not_of(' '), to = s.find_last_not_of(" \r");
  return from == std::string_view::npos || to == std::string_view::npos ? std::string_view{} : s.substr(from, to - from + 1);
}

// The first word of `line`, which is left with the rest.
std::string_view Word(std::string_view& line) {
  line = Trimmed(line);
  const std::string_view word = line.substr(0, line.find(' '));
  line = Trimmed(line.substr(word.size()));
  return word;
}

// A line of the section "match".
bool TakeFact(std::string_view name, std::string_view value, MatchFile& m) {
  if (name == "program") m.program = value;
  else if (name == "system") m.system = value;
  else if (name == "note") m.note = value;
  else if (name == "image") return Number(value, m.image, 16);
  else if (name == "seed") return Number(value, m.seed);
  else if (name == "officials") return std::all_of(m.officials.begin(), m.officials.end(), [&](uint32_t& id) { return Number(Word(value), id); });
  else if (name == "start") {
    const std::string_view kind = Word(value);
    m.start.pes = kind == "pes";
    if (kind == "saved") return Number(value, m.start.state, 16);
    return kind == "pes" && Number(Word(value), m.start.frame) && Number(value, m.start.clock, 16);
  }
  return true;
}

// A line under "orders": the frame, then an order, "check HASH" or "end SCORE [(SHOOT-OUT)] HASH".
bool TakeFramed(std::string_view line, MatchFile& m) {
  int frame = 0;
  if (!Number(Word(line), frame) || line.empty()) return false;
  std::string_view rest = line;
  const std::string_view what = Word(rest);
  if (what == "check") {
    MatchMark check{frame, 0};
    if (!Number(rest, check.places, 16)) return false;
    m.checks.push_back(check);
  } else if (what == "end") {
    MatchEnd end{frame, {}, std::nullopt, 0};
    if (!ReadScore(Word(rest), end.score)) return false;
    if (rest.starts_with('(')) {
      const std::string_view shoot_out = Word(rest);
      if (shoot_out.size() < 2 || !ReadScore(shoot_out.substr(1, shoot_out.size() - 2), end.shoot_out.emplace())) return false;
    }
    if (!Number(rest, end.places, 16)) return false;
    m.end = end;
  } else {
    m.orders.push_back({frame, std::string(line)});
  }
  return true;
}

}  // namespace

std::string MatchFileHead(const MatchFile& m) {
  std::string out = FileHeader("match") +
                    "# A match played in GodotFootball. Start the game with --repeat and this file to watch it again (docs/match-file.md).\n\nmatch\n";
  out += Line("program", m.program) + Line("system", m.system) + Line("image", Hex(m.image, 16));
  out += Line("start", m.start.pes ? "pes " + std::to_string(m.start.frame) + " " + Hex(m.start.clock) : "saved " + Hex(m.start.state, 16));
  out += Line("seed", std::to_string(m.seed));
  out += Line("officials", std::to_string(m.officials[0]) + " " + std::to_string(m.officials[1]) + " " + std::to_string(m.officials[2]));
  if (!m.note.empty()) out += Line("note", m.note);
  out += "settings\n";
  for (const auto& [name, value] : m.settings) out += Line(name, std::to_string(value));
  for (int side = 0; side < 2; ++side) out += "\n" + std::string(kSides[side]) + (m.teams[side].from_file ? "  file\n" : "  install\n") + m.teams[side].text;
  return out + "\norders\n";
}

std::string MatchFileLine(const MatchOrder& order) { return Framed(order.frame, order.text); }
std::string MatchFileLine(const MatchMark& check) { return Framed(check.frame, "check " + Hex(check.places, 16)); }
std::string MatchFileLine(const MatchEnd& end) {
  return Framed(end.frame, "end " + Score(end.score) + (end.shoot_out ? " (" + Score(*end.shoot_out) + ") " : " ") + Hex(end.places, 16));
}

std::optional<MatchFile> ReadMatchFile(std::string_view text, std::string* error) {
  MatchFile m;
  HeaderReader header("match");
  enum { kHeader, kFacts, kSettings, kTeam, kOrders } at = kHeader;
  int side = 0;
  size_t number = 0;
  const auto fail = [&](const std::string& why) {
    *error = number ? "line " + std::to_string(number) + ": " + why : why;
    return std::nullopt;
  };
  // A heading ends a team's text, and the empty line written before the heading is none of it.
  const auto end_team = [&] {
    std::string& team = m.teams[side].text;
    if (team.ends_with("\n\n")) team.pop_back();
  };
  for (size_t from = 0, to; (to = text.find('\n', from)) != std::string_view::npos; from = to + 1) {
    std::string_view line = text.substr(from, to - from);
    if (line.ends_with('\r')) line.remove_suffix(1);  // edited on Windows
    ++number;
    if (at == kOrders) {
      if (!Trimmed(line).empty() && !TakeFramed(line, m)) return fail("no order, check or end");
      continue;
    }
    if (line == "home  install" || line == "home  file" || line == "away  install" || line == "away  file" || line == "orders") {
      if (at == kTeam) end_team();
      if (line == "orders") at = kOrders;
      else side = line.starts_with("away"), m.teams[side].from_file = line.ends_with("file"), at = kTeam;
      continue;
    }
    if (at == kTeam) {
      m.teams[side].text.append(line) += '\n';
      continue;
    }
    std::string mistake;
    const Tokens words = Split(line, &mistake);
    if (words.empty()) continue;
    if (at == kHeader) {
      std::string wrong;
      if (header.Takes(words, &wrong)) {
        if (!wrong.empty()) return fail(wrong);
        continue;
      }
    }
    if (line == "match") at = kFacts;
    else if (line == "settings") at = kSettings;
    else if (at == kFacts) {
      std::string_view value = line.substr(0, line.find(" #"));
      const std::string_view name = Word(value);
      if (!TakeFact(name, value, m)) return fail("cannot read " + std::string(name));
    } else if (at == kSettings) {
      uint32_t value = 0;
      if (words.size() != 2 || !Number(words[1].text, value)) return fail("a setting is a name and a number");
      m.settings.emplace_back(words[0].text, value);
    } else {
      return fail("not a match file");
    }
  }
  number = 0;
  if (at != kOrders) return fail(header.Unfinished().empty() ? "the file ends before the match began" : header.Unfinished());
  if (m.teams[0].text.empty() || m.teams[1].text.empty() || m.image == 0) return fail("the file lacks a team or the image");
  return m;
}

std::string MatchRefusal(const MatchFile& match, uint64_t image, const MatchStart& state) {
  if (image != match.image) return "it was played with another PES program image";
  if (match.start.pes && !state.pes) return "it was played from PES's own start, and this state is a saved one";
  if (!match.start.pes && (state.pes || state.state != match.start.state)) return "it was played from a saved state, and this is not that state";
  return "";
}

std::vector<std::string> MatchNotes(const MatchFile& match, std::string_view program, std::string_view system) {
  std::vector<std::string> notes;
  const auto tell = [&](std::string_view what, const std::string& then, std::string_view now) {
    if (then != now) notes.push_back("it was played " + std::string(what) + " " + then + ", this is " + std::string(now) + ": it may not be the same match");
  };
  tell("by version", match.program, program);
  tell("on", match.system, system);
  if (!match.note.empty()) notes.push_back(match.note);
  return notes;
}

MatchComparison::MatchComparison(const MatchFile& match) : match_(match) {
  if (match.end) {
    last_ = match.end->frame;
    return;
  }
  if (!match.orders.empty()) last_ = match.orders.back().frame;
  if (!match.checks.empty()) last_ = std::max(last_, match.checks.back().frame);
}

std::optional<std::string> MatchComparison::At(const MatchEnd& here) {
  if (told_) return std::nullopt;
  const bool end = match_.end && here.frame == match_.end->frame;
  const auto check = std::find_if(match_.checks.begin(), match_.checks.end(), [&](const MatchMark& c) { return c.frame == here.frame; });
  if (!off_ && ((check != match_.checks.end() && check->places != here.places) || (end && match_.end->places != here.places))) off_ = here.frame;
  const bool cut_off_here = !match_.end && !match_.checks.empty() && here.frame == match_.checks.back().frame;
  if (!end && !cut_off_here) return std::nullopt;
  told_ = true;
  std::string wrong;
  if (end && (here.score != match_.end->score || here.shoot_out != match_.end->shoot_out))
    wrong = "the score is " + Told(here.score, here.shoot_out) + ", " + Told(match_.end->score, match_.end->shoot_out) + " was recorded";
  if (off_) wrong += (wrong.empty() ? "" : "; ") + std::string("the ball and the men are elsewhere from frame ") + std::to_string(off_) + " on";
  const std::string far = end ? "" : " as far as the file goes (frame " + std::to_string(here.frame) + ")";
  if (!wrong.empty()) return "not the same match" + far + ": " + wrong;
  return "the same match as recorded" + (end ? ", " + Told(here.score, here.shoot_out) : far);
}

uint64_t ImageId(const std::filesystem::path& image) {
  // The sections that stay as they are while PES runs, and the few places it changes in them, zeroed
  // (tools/pes21_import/image_hashes.json; .tls$ is such a place as a whole).
  static constexpr std::string_view kStable[] = {".bss",  ".data1",  ".edata", ".idata", ".pdata", ".rdata", ".reloc", ".rsrc",
                                                 ".sbss", ".sxdata", ".text1", ".tls",   ".trace", ".xcode", ".xtext", ".xtls"};
  static constexpr std::pair<uint32_t, uint32_t> kChanged[] = {{0x252f000, 6240}, {0x2647c64, 8}, {0x447e79, 3}, {0x1b957010, 1}, {0x1b95f000, 1}};  // RVA, bytes
  std::string error;
  const std::unique_ptr<std::FILE, int (*)(std::FILE*)> file(OpenInMemory(os::Utf8Of(image), &error), std::fclose);
  if (!file) return 0;
  const auto read = [&](uint64_t at, void* to, size_t size) { return os::SeekFile(file.get(), at) && std::fread(to, 1, size, file.get()) == size; };
  char magic[2];
  uint32_t pe = 0;
  uint16_t sections = 0, optional = 0;
  if (!read(0, magic, 2) || std::memcmp(magic, "MZ", 2) || !read(0x3C, &pe, 4) || !read(pe + 6, &sections, 2) || !read(pe + 20, &optional, 2)) return 0;
  Hash hash;
  std::vector<uint8_t> bytes;
  for (uint16_t i = 0; i < sections; ++i) {
    char name[8] = {};
    uint32_t size = 0, va = 0;
    const uint64_t header = uint64_t(pe) + 24 + optional + 40 * i;
    if (!read(header, name, 8) || !read(header + 8, &size, 4) || !read(header + 12, &va, 4)) return 0;
    const std::string_view named(name, strnlen(name, sizeof name));
    if (std::find(std::begin(kStable), std::end(kStable), named) == std::end(kStable)) continue;
    bytes.resize(size);
    if (!read(va, bytes.data(), size)) return 0;
    for (const auto& [from, length] : kChanged)
      if (const uint64_t start = std::max(from, va), end = std::min<uint64_t>(from + length, uint64_t(va) + size); start < end)
        std::memset(bytes.data() + (start - va), 0, end - start);
    hash.Add(named);
    hash.Add(&size, sizeof size);
    hash.Add(bytes.data(), bytes.size());
  }
  return hash.Value();
}

MatchStart StateOf(const std::filesystem::path& state) {
  std::error_code none;
  if (std::filesystem::exists(state / "imports.txt", none)) return {};
  Hash hash;
  for (const char* name : {"start.txt", "heap.txt", "native_maps.txt"}) {
    std::ifstream file(state / name, std::ios::binary);
    hash.Add(std::string(std::istreambuf_iterator<char>(file), {}));
  }
  return {false, 0, 0, hash.Value()};
}

uint64_t PlacesHash(const pes::MatchFrame& frame) {
  Hash hash;
  hash.Add(frame.ball, sizeof frame.ball);
  for (const pes::MatchMan& man : frame.men) hash.Add(man.position, sizeof man.position);
  return hash.Value();
}

MatchEnd MarkOf(const pes::MatchFrame& frame) {
  const std::array<uint8_t, 2> penalties{frame.report.shoot_out_goals[0], frame.report.shoot_out_goals[1]};
  return {int(frame.number), {frame.hud.score[0], frame.hud.score[1]}, frame.report.shoot_out ? std::optional(penalties) : std::nullopt, PlacesHash(frame)};
}

std::string MatchTeamText(const Team& team) { return WriteTeamFile(team).substr(FileHeader("team").size() + 1); }

std::optional<Team> ReadMatchTeam(std::string_view text, std::string* error) {
  std::vector<std::string> warnings;
  return ReadTeamFile(FileHeader("team") + std::string(text), error, &warnings);
}

std::filesystem::path NewMatchFile(const std::filesystem::path& folder, const std::string& stamp, size_t keep) {
  namespace fs = std::filesystem;
  std::error_code none;
  fs::create_directories(folder, none);
  // Ours: "match-YYYYMMDD-HHMMSS.match" or "...-N.match", and a match file inside.
  std::vector<std::tuple<std::string, unsigned, fs::path>> own;  // stamp, N, path
  for (const auto& entry : fs::directory_iterator(folder, none)) {
    const std::string name = entry.path().filename().string();
    constexpr std::string_view kStart = "match-", kEnd = ".match";
    constexpr size_t kStamp = 15;  // YYYYMMDD-HHMMSS
    if (name.size() < kStart.size() + kStamp + kEnd.size() || !name.starts_with(kStart) || !name.ends_with(kEnd)) continue;
    std::string_view number = std::string_view(name).substr(kStart.size() + kStamp);
    number.remove_suffix(kEnd.size());
    unsigned n = 1;
    if (!number.empty() && (number[0] != '-' || !Number(number.substr(1), n))) continue;
    const std::string_view when = std::string_view(name).substr(kStart.size(), kStamp);
    if (when.find_first_not_of("0123456789-") != std::string_view::npos) continue;
    const std::string header = FileHeader("match");
    std::string there(header.size(), '\0');
    if (!std::ifstream(entry.path(), std::ios::binary).read(there.data(), std::streamsize(there.size())) || there != header) continue;
    own.emplace_back(when, n, entry.path());
  }
  std::sort(own.begin(), own.end());
  for (size_t i = 0; i + keep <= own.size(); ++i) fs::remove(std::get<2>(own[i]), none);
  fs::path made = folder / ("match-" + stamp + ".match");
  for (unsigned n = 2; fs::exists(made, none); ++n) made = folder / ("match-" + stamp + "-" + std::to_string(n) + ".match");
  return made;
}

}  // namespace pes::saves
