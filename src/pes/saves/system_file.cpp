#include "pes/saves/system_file.hpp"

#include <charconv>

#include "pes/saves/format.hpp"

namespace pes::saves {
namespace {

constexpr std::string_view kDefault = "default";
constexpr std::string_view kKind = "system";

constexpr std::string_view kOnOff[] = {"off", "on"};
constexpr std::string_view kLevels[] = {"beginner", "amateur", "regular", "professional", "top player", "super star", "legend"};
constexpr std::string_view kTimes[] = {"day", "night"};
constexpr std::string_view kWeathers[] = {"fine", "rain", "snow"};
constexpr std::string_view kSeasons[] = {"summer", "winter"};
constexpr std::string_view kGrasses[] = {"long", "normal", "short"};
constexpr std::string_view kPitches[] = {"dry", "normal", "wet"};
// PES's camera menu, in its order and by its names.
constexpr std::string_view kCameras[] = {"stadium", "stadium custom", "live broadcast", "dynamic wide", "dynamic wide custom", "mid range",
                                         "long", "wide", "pitch side", "blimp", "fan view", "vertical", "custom"};
constexpr std::string_view kWindows[] = {"1280x720", "1600x900", "1920x1080", "2560x1440", "3840x2160"};
constexpr std::string_view kScales[] = {"50%", "67%", "75%", "100%"};

constexpr SystemSetting Choice(std::string_view section, std::string_view name, std::string_view key, std::span<const std::string_view> words,
                              std::string_view fallback, std::string_view help) {
  return {section, name, key, SystemSetting::kWords, words, 0, 0, {}, 0, fallback, help};
}
constexpr SystemSetting Number(std::string_view section, std::string_view name, std::string_view key, long first, long last,
                               std::string_view fallback, std::string_view help, std::string_view alias = {}, long aliased = 0) {
  return {section, name, key, SystemSetting::kNumber, {}, first, last, alias, aliased, fallback, help};
}
constexpr SystemSetting Switch(std::string_view section, std::string_view name, std::string_view key, std::string_view fallback,
                               std::string_view help = {}) {
  return Choice(section, name, key, kOnOff, fallback, help);
}
constexpr SystemSetting Path(std::string_view section, std::string_view name, std::string_view key, std::string_view help) {
  return {section, name, key, SystemSetting::kText, {}, 0, 0, {}, 0, kDefault, help};
}
constexpr SystemSetting KeyOf(std::string_view name, std::string_view key, std::string_view fallback, std::string_view help = {}) {
  return {"controls", name, key, SystemSetting::kKey, {}, 0, 0, {}, 0, fallback, help};
}

constexpr long kBig = 65534;
constexpr long kLastScene = 0xFFFFFF;  // a scene is its category (1 to 8 are known) above bit 16, its number below

constexpr SystemSetting kSettings[] = {
    Choice("match", "level", "level", kLevels, kDefault, "how well the men of both teams think and play; you coach them, they play"),
    Number("match", "minutes", "minutes", 1, 30, kDefault, "of the whole match"),
    Switch("match", "extra time", "extra-time", kDefault),
    Switch("match", "penalties", "shoot-out", kDefault),
    Switch("match", "injuries", "injuries", kDefault),
    Switch("match", "all playing styles", "all-styles", kDefault, "on: every playing style works in every position, such as a goal poacher at centre-back"),
    Switch("match", "freehand formations", "freehand", kDefault, "on: any player in any position anywhere, such as ten centre-forwards or no goalkeeper"),
    Number("match", "substitutions", "substitutions", 0, 23, kDefault, "for each team"),
    Number("match", "extra substitutions", "extra-substitutions", 0, 23, kDefault, "more allowed in extra time"),
    Number("match", "home condition", "home-condition", 0, 4, kDefault, "PES's menu choices, counted from 0; random: each player his own", "random", 5),
    Number("match", "away condition", "away-condition", 0, 4, kDefault, {}, "random", 5),
    Number("match", "referee", "referee", 1, 35, kDefault, "the officials' numbers in PES, which the menu shows; random: PES draws anew for every match", "random", 0),
    Number("match", "assistant referee 1", "assistant-1", 1, 35, kDefault, {}, "random", 0),
    Number("match", "assistant referee 2", "assistant-2", 1, 35, kDefault, {}, "random", 0),

    Number("stadium", "stadium", "stadium", 0, kBig, kDefault, "PES's number of the stadium"),
    Path("stadium", "pack", "stadium-pack", "a stadium of your own by its name, from the stadium packs under 'paths'; it goes before the number"),
    Choice("stadium", "time", "night", kTimes, kDefault, {}),
    Choice("stadium", "weather", "weather", kWeathers, kDefault, {}),
    Choice("stadium", "season", "season", kSeasons, kDefault, {}),
    Choice("stadium", "grass", "grass", kGrasses, kDefault, "how long"),
    Choice("stadium", "pitch", "pitch", kPitches, kDefault, "how wet"),
    Number("stadium", "ball", "ball", 0, kBig, kDefault, "PES's number of the ball"),

    Number("cutscenes", "entrance scene", "entrance-scene", 0, kLastScene, kDefault, {}),
    Number("cutscenes", "entrance cup", "entrance-cup", 0, kBig, kDefault, {}),
    Number("cutscenes", "entrance stage", "entrance-stage", 0, kBig, kDefault, {}),
    Number("cutscenes", "ending scene", "ending-scene", 0, kLastScene, kDefault, {}),
    Number("cutscenes", "ending cup", "ending-cup", 0, kBig, kDefault, {}),
    Number("cutscenes", "ending stage", "ending-stage", 0, kBig, kDefault, {}),

    Choice("camera", "type", "camera", kCameras, "dynamic wide", {}),
    Number("camera", "zoom", "camera-zoom", 0, 10, "2", "zoom, height and angle count for the custom cameras"),
    Number("camera", "height", "camera-height", 0, 10, "2", {}),
    Number("camera", "angle", "camera-angle", 0, 10, "0", {}),

    Switch("screen", "radar", "radar", "on"),
    Switch("screen", "player plates", "plates", "on"),
    Switch("screen", "player names", "names", "on"),
    Switch("screen", "score", "score", "on"),

    Number("sound", "menu sounds", "menu-sounds", 0, 15, "15", "every volume: 0 (silent) to 15"),
    Number("sound", "music", "music", 0, 15, "15", {}),
    Number("sound", "commentary", "commentary", 0, 15, "15", {}),
    Number("sound", "crowd", "crowd", 0, 15, "15", {}),
    Number("sound", "announcer", "announcer", 0, 15, "15", {}),
    Number("sound", "stadium music", "stadium-music", 0, 15, "15", {}),
    Number("sound", "pitch sounds", "pitch-sounds", 0, 15, "15", {}),

    Switch("picture", "full screen", "full-screen", "off"),
    Choice("picture", "window", "window", kWindows, "1920x1080", "the window's size when not full screen"),
    Choice("picture", "scale", "scale", kScales, "100%", "the 3D picture's resolution, as a share of the window's"),
    Switch("picture", "anti-aliasing", "smooth", "on"),
    Switch("picture", "ambient occlusion", "obscurance", "on"),
    Switch("picture", "shadows", "shadows", "on"),
    Switch("picture", "grass blades", "turf", "on"),
    Number("picture", "frame limit", "frame-limit", 30, 1000, "off", "pictures a second at most, or off", "off", 0),
    Switch("picture", "vsync", "vsync", "on", "wait for the screen"),

    KeyOf("coach keys", "key-coach", "F1", "shows the coaches' keys"),
    KeyOf("match menu", "key-menu", "F2"),
    KeyOf("debug", "key-debug", "F3"),
    KeyOf("skip walk in", "key-skip", "Space"),
    KeyOf("pause", "key-pause", "Escape"),
    KeyOf("replay a", "key-replay-a", "X", "in a goal's replay, a controller's buttons as in PES; A is Replay Control, the next camera"),
    KeyOf("replay x", "key-replay-x", "A"),
    KeyOf("replay b", "key-replay-b", "D"),
    KeyOf("replay y", "key-replay-y", "W"),
    KeyOf("replay lt", "key-replay-lt", "Z"),
    KeyOf("replay rt", "key-replay-rt", "C"),
    KeyOf("replay lb", "key-replay-lb", "Q"),
    KeyOf("replay rb", "key-replay-rb", "E"),
    KeyOf("replay back", "key-replay-back", "B"),
    KeyOf("team 1 up", "key-1-up", "W", "attack level; up in a list"),
    KeyOf("team 1 down", "key-1-down", "S"),
    KeyOf("team 1 back", "key-1-back", "A", "preset tactics"),
    KeyOf("team 1 next", "key-1-next", "D"),
    KeyOf("team 1 line up", "key-1-line-up", "X", "defensive line"),
    KeyOf("team 1 line down", "key-1-line-down", "Z"),
    KeyOf("team 1 change", "key-1-change", "E", "substitute a player; choose in a list"),
    KeyOf("team 1 plan", "key-1-plan", "R", "sliders, styles, instructions"),
    KeyOf("team 1 leave", "key-1-leave", "Q", "leave a list"),
    KeyOf("team 1 instruction 1", "key-1-instruction-1", "1"),
    KeyOf("team 1 instruction 2", "key-1-instruction-2", "2"),
    KeyOf("team 1 instruction 3", "key-1-instruction-3", "3"),
    KeyOf("team 1 instruction 4", "key-1-instruction-4", "4"),
    KeyOf("team 2 up", "key-2-up", "Up"),
    KeyOf("team 2 down", "key-2-down", "Down"),
    KeyOf("team 2 back", "key-2-back", "Left"),
    KeyOf("team 2 next", "key-2-next", "Right"),
    KeyOf("team 2 line up", "key-2-line-up", "Period"),
    KeyOf("team 2 line down", "key-2-line-down", "Comma"),
    KeyOf("team 2 change", "key-2-change", "Enter"),
    KeyOf("team 2 plan", "key-2-plan", "P"),
    KeyOf("team 2 leave", "key-2-leave", "Backspace"),
    KeyOf("team 2 instruction 1", "key-2-instruction-1", "7"),
    KeyOf("team 2 instruction 2", "key-2-instruction-2", "8"),
    KeyOf("team 2 instruction 3", "key-2-instruction-3", "9"),
    KeyOf("team 2 instruction 4", "key-2-instruction-4", "0"),

    Path("paths", "pes21", "pes21-root", "the folder of PES 2021"),
    Path("paths", "pes17", "pes17-root", "your PES 2017, for teams whose file says 'models pes 2017'; likewise below"),
    Path("paths", "pes16", "pes16-root", {}),
    Path("paths", "pes15", "pes15-root", {}),
    Path("paths", "pes14", "pes14-root", {}),
    Path("paths", "edit folder", "edit", "your EDIT folder, the one that holds teams/"),
    Path("paths", "stadium packs", "stadium-packs", "a folder of stadium packs, as folders or .cpk files; default: stadiums/ in the EDIT folder"),
};

// What the file says above a section.
constexpr std::pair<std::string_view, std::string_view> kSections[] = {
    {"match", "A match's settings, as PES's match screen has them. 'default' leaves one to PES."},
    {"stadium", "Where the match is played, and the weather."},
    {"cutscenes", "The scenes before and after the match. Choose them in the match menu, which writes these numbers.\n"
                  "# To go back to PES's own choice, write default."},
    {"camera", "The camera during play."},
    {"screen", "What PES shows over the picture."},
    {"sound", "Volumes."},
    {"picture", "The window and what is drawn."},
    {"controls", "Keys, by their place on the keyboard. A pad's buttons are PES's own and are not set here: A choose, B back,\n"
                 "# X and Y as each screen says, L1/R1 pages, L2/R2 turn, the d-pad and left stick move, Start pause.\n"
                 "# In the game plan, Back turns to the other team and pressing the right stick changes the formation shown."},
    {"paths", "Folders and files. A path with spaces or # stands in quotes."},
};

constexpr std::string_view kNamedKeys[] = {"space", "enter", "escape", "backspace", "tab", "up", "down", "left", "right", "period", "comma", "minus",
                                           "equal", "semicolon", "apostrophe", "slash", "backslash", "bracketleft", "bracketright", "shift", "ctrl",
                                           "alt", "insert", "delete", "home", "end", "pageup", "pagedown"};

std::string_view SectionNames(size_t i) { return kSections[i].first; }

std::optional<long> Integer(std::string_view word) {
  long value = 0;
  const auto [end, error] = std::from_chars(word.data(), word.data() + word.size(), value);
  return error == std::errc() && end == word.data() + word.size() ? std::optional(value) : std::nullopt;
}

bool IsKeyName(const std::string& word) {
  if (word.size() == 1) return (word[0] >= 'a' && word[0] <= 'z') || (word[0] >= '0' && word[0] <= '9');
  if (word[0] == 'f')
    if (const auto n = Integer(std::string_view(word).substr(1))) return *n >= 1 && *n <= 12;
  for (const std::string_view name : kNamedKeys)
    if (word == name) return true;
  return false;
}

std::string Choices(const SystemSetting& s) {
  std::string out;
  if (s.kind == SystemSetting::kWords) {
    for (const std::string_view word : s.words) out += (out.empty() ? "" : " | ") + std::string(word);
  } else if (s.kind == SystemSetting::kNumber) {
    out = std::to_string(s.first) + " to " + std::to_string(s.last);
    if (!s.alias.empty()) out += " | " + std::string(s.alias);
  } else if (s.kind == SystemSetting::kKey) {
    return "a key";
  } else {
    return "a path";
  }
  return out + (s.fallback == kDefault ? " | default" : "");
}

// The game's term for the words after a setting's name; empty for "default"; nullopt for a value the setting does not take.
std::optional<std::string> Taken(const SystemSetting& s, Span value) {
  if (value.empty()) return std::nullopt;
  if (s.kind == SystemSetting::kText) {
    if (value.size() == 1 && value[0].quoted) return value[0].text;
    std::string out;
    for (const Token& token : value) out += (out.empty() ? "" : " ") + token.text;
    return Lower(out) == kDefault ? std::string() : out;
  }
  const std::string word = Words(value);
  if (word == kDefault) return std::string();
  if (s.kind == SystemSetting::kKey) return value.size() == 1 && IsKeyName(word) ? std::optional(value[0].text) : std::nullopt;
  if (s.kind == SystemSetting::kWords) {
    for (size_t i = 0; i < s.words.size(); ++i)
      if (word == s.words[i]) return std::to_string(i);
    return std::nullopt;
  }
  if (!s.alias.empty() && word == s.alias) return std::to_string(s.aliased);
  const std::optional<long> n = Integer(word);
  return n && *n >= s.first && *n <= s.last ? std::optional(std::to_string(*n)) : std::nullopt;
}

// How the file writes a value given in the game's terms; nullopt when the setting does not take it.
std::optional<std::string> Written(const SystemSetting& s, std::string_view value) {
  if (value.empty()) return std::string(kDefault);
  if (s.kind == SystemSetting::kText) return value.find_first_of(" \t#\"") == std::string_view::npos ? std::string(value) : Quoted(value);
  if (s.kind == SystemSetting::kKey) return IsKeyName(Lower(value)) ? std::optional(std::string(value)) : std::nullopt;
  const std::optional<long> n = Integer(value);
  if (!n) return std::nullopt;
  if (s.kind == SystemSetting::kWords)
    return *n >= 0 && size_t(*n) < s.words.size() ? std::optional(std::string(s.words[size_t(*n)])) : std::nullopt;
  if (!s.alias.empty() && *n == s.aliased) return std::string(s.alias);
  return *n >= s.first && *n <= s.last ? std::optional(std::string(value)) : std::nullopt;
}

constexpr std::string_view kSpaces = " \t";

// Where the value of a setting's line lies: past the setting's name (as many words) and before the comment.
std::pair<size_t, size_t> ValueAt(const std::string& line, std::string_view name) {
  size_t at = line.find_first_not_of(kSpaces);
  for (size_t word = 0, from = 0; from <= name.size(); ++word) {
    at = std::min(line.find_first_of(" \t#", at), line.size());
    at = std::min(line.find_first_not_of(kSpaces, at), line.size());
    const size_t space = name.find(' ', from);
    from = space == std::string_view::npos ? name.size() + 1 : space + 1;
  }
  size_t end = at;
  for (bool quoted = false; end < line.size() && (quoted || line[end] != '#'); ++end) {
    if (quoted && line[end] == '\\') ++end;
    else if (line[end] == '"') quoted = !quoted;
  }
  end = std::min(end, line.size());
  while (end > at && (line[end - 1] == ' ' || line[end - 1] == '\t' || line[end - 1] == '\r')) --end;
  return {at, end};
}

// A setting's line as a new file has it: the choices, and the help, behind #.
std::string NewLine(const SystemSetting& s, std::string_view written) {
  constexpr size_t kValueColumn = 24, kCommentColumn = 40;
  std::string line = "  " + std::string(s.name);
  line.resize(std::max(line.size() + 2, kValueColumn), ' ');
  line += written;
  line.resize(std::max(line.size() + 2, kCommentColumn), ' ');
  line += "# " + Choices(s);
  if (!s.help.empty()) line += "; " + std::string(s.help);
  return line;
}

int Index(std::string_view key) {
  for (size_t i = 0; i < std::size(kSettings); ++i)
    if (kSettings[i].key == key) return int(i);
  return -1;
}

}  // namespace

std::span<const SystemSetting> SystemSettings() { return kSettings; }

SystemFile SystemFile::Read(std::string_view text, std::vector<std::string>* told) {
  SystemFile file;
  HeaderReader header(kKind);
  std::string section;  // empty before the first one, "-" in one that is not known
  std::vector<bool> said(std::size(kSettings));
  for (size_t from = 0; from < text.size();) {
    const size_t end = std::min(text.find('\n', from), text.size());
    file.lines_.push_back({std::string(text.substr(from, end - from))});
    from = end + 1;
  }
  for (size_t i = 0; i < file.lines_.size(); ++i) {
    Line& line = file.lines_[i];
    const auto tell = [&](const std::string& what) {
      if (told) told->push_back("line " + std::to_string(i + 1) + ": " + what);
    };
    std::string mistake;
    const Tokens tokens = Split(line.text, &mistake);
    if (!mistake.empty()) {
      tell(mistake + "; the line is skipped");
      continue;
    }
    if (tokens.empty()) continue;
    std::string wrong;
    if (header.Takes(tokens, &wrong)) {
      if (wrong.empty()) continue;
      tell(wrong + "; the file is not used");
      file.writable_ = false;
      return file;
    }
    const Span t(tokens);
    const std::string all = Words(t);
    const bool indented = line.text.find_first_not_of(kSpaces) != 0;
    if (!indented) {
      section = "-";
      for (const auto& [name, help] : kSections)
        if (all == name) section = name;
      if (section == "-") {
        std::vector<std::string_view> names;
        for (size_t k = 0; k < std::size(kSections); ++k) names.push_back(SectionNames(k));
        tell("unknown section '" + all + "' skipped" + Meant(all, {names}));
      }
      continue;
    }
    if (section == "-") continue;
    int found = -1;
    size_t words = 0;
    std::vector<std::string_view> names;
    for (size_t k = 0; k < std::size(kSettings); ++k) {
      if (kSettings[k].section != section) continue;
      names.push_back(kSettings[k].name);
      if (const size_t n = Begins(t, kSettings[k].name); n > words) found = int(k), words = n;
    }
    if (found < 0) {
      tell("unknown setting '" + all + "' skipped" + Meant(tokens[0].text, {names}));
      continue;
    }
    const SystemSetting& setting = kSettings[found];
    line.setting = found;
    const std::optional<std::string> value = Taken(setting, t.subspan(words));
    if (!value) {
      tell(std::string(setting.name) + " takes " + Choices(setting) + ", not '" + Words(t.subspan(words)) + "'; the default is used");
      continue;
    }
    if (said[size_t(found)]) tell(std::string(setting.name) + " is there twice; this line is used");
    said[size_t(found)] = true;
    line.value = *value;
  }
  if (const std::string unfinished = header.Unfinished(); !unfinished.empty()) {
    if (told) told->push_back(unfinished + "; the file is not used");
    file.writable_ = false;
  }
  return file;
}

SystemFile SystemFile::New(std::string_view note) {
  std::string text =
      "# GodotFootball's settings. Change them here or in the game's menus, which keep your lines and comments.\n"
      "# An option on the command line takes priority over this file.\n";
  if (!note.empty()) text += "# " + std::string(note) + "\n";
  text += "\n" + FileHeader(kKind);
  for (const auto& [section, help] : kSections) {
    text += "\n# " + std::string(help) + "\n" + std::string(section) + "\n";
    for (const SystemSetting& s : kSettings)
      if (s.section == section) text += NewLine(s, s.fallback) + "\n";
  }
  return Read(text, nullptr);
}

const SystemFile::Line* SystemFile::Find(std::string_view key) const {
  const int setting = Index(key);
  for (auto line = lines_.rbegin(); setting >= 0 && line != lines_.rend(); ++line)
    if (line->setting == setting) return &*line;
  return nullptr;
}

std::optional<std::string> SystemFile::Value(std::string_view key) const {
  const Line* line = Find(key);
  if (line && !line->value.empty()) return line->value;
  return std::nullopt;
}

bool SystemFile::Set(std::string_view key, std::string_view value) {
  const int index = Index(key);
  if (!writable_ || index < 0) return false;
  const SystemSetting& setting = kSettings[index];
  const std::optional<std::string> written = Written(setting, value);
  if (!written) return false;
  const std::string taken(*written == kDefault ? std::string_view() : value);
  if (const Line* found = Find(key)) {
    Line& line = lines_[size_t(found - lines_.data())];
    if (line.value == taken) return true;  // nothing changes, so the line stays as the user wrote it
    auto [from, to] = ValueAt(line.text, setting.name);
    std::string put = *written;
    if (from == line.text.size() || from == to) put = "  " + put;  // a line that named no value
    // The comment stays in its column where the new value leaves room for it.
    const size_t comment = line.text.find_first_not_of(kSpaces, to);
    if (comment != std::string::npos && line.text[comment] == '#') {
      const size_t room = comment - from;
      put.resize(std::max(put.size() + 1, room), ' ');
      to = comment;
    }
    line.text.replace(from, to - from, put);
    line.value = taken;
    return true;
  }
  // Not in the file: behind the last setting of its section, or behind the section's own line, or in a new section at the end.
  size_t after = 0;
  std::string section;
  for (size_t i = 0; i < lines_.size(); ++i) {
    std::string mistake;
    const Tokens tokens = Split(lines_[i].text, &mistake);
    if (tokens.empty()) continue;
    if (lines_[i].text.find_first_not_of(kSpaces) == 0) section = Words(Span(tokens));
    if (section == setting.section) after = i + 1;
  }
  const Line added{NewLine(setting, *written), index, taken};
  if (after) {
    lines_.insert(lines_.begin() + ptrdiff_t(after), added);
  } else {
    lines_.push_back({""});
    lines_.push_back({std::string(setting.section)});
    lines_.push_back(added);
  }
  return true;
}

std::string SystemFile::Text() const {
  std::string out;
  for (const Line& line : lines_) out += line.text + "\n";
  return out;
}

}  // namespace pes::saves
