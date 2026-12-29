#include "pes/saves/format.hpp"

namespace pes::saves {
namespace {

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

}  // namespace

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

std::string Meant(const std::string& word, std::initializer_list<Names> names) {
  std::string_view best;
  size_t least = 1 + word.size() / 3;  // farther than this is another word
  for (const Names list : names)
    for (const std::string_view name : list)
      if (const size_t d = name.empty() ? least + 1 : Distance(word, Lower(name)); d <= least && (best.empty() || d < least))
        best = name, least = d;
  return best.empty() ? "" : "; did you mean '" + std::string(best) + "'?";
}

int Find(const std::string& word, Names names) {
  for (size_t i = 0; i < names.size(); ++i)
    if (!names[i].empty() && word == Lower(names[i])) return int(i);
  return -1;
}

std::string Lower(std::string_view s) {
  std::string out(s);
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return out;
}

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

std::string HeaderReader::Mistake() const {
  const std::string reads = "this game reads version " + std::string(kFormatVersion) + ", kind " + std::string(wanted_);
  const auto& [version, kind] = said_;
  if (version.empty()) return "the file does not begin with 'version " + std::string(kFormatVersion) + "'; " + reads;
  if (version != kFormatVersion) return "the file is of version '" + version + "'; " + reads;
  if (kind.empty()) return "the second line is not 'kind " + std::string(wanted_) + "'; " + reads;
  if (kind != wanted_) return "the file is of kind '" + kind + "'; " + reads;
  return "";
}

bool HeaderReader::Takes(const Tokens& line, std::string* wrong) {
  if (lines_ >= said_.size()) return false;
  constexpr std::string_view kKeys[] = {"version", "kind"};
  if (line.size() == 2 && Lower(line[0].text) == kKeys[lines_]) {
    said_[lines_++] = Lower(line[1].text);
    if (lines_ == said_.size()) *wrong = Mistake();
    return true;
  }
  lines_ = said_.size();
  *wrong = Mistake();
  return !wrong->empty();  // a line that is not the header's is the body's, when the header before it was whole
}

std::string HeaderReader::Unfinished() const { return lines_ < said_.size() || said_[1].empty() ? Mistake() : ""; }

void EachLine(std::string_view text, const std::function<bool(size_t, const Tokens&, const std::string&)>& take) {
  if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);  // some editors put this mark first
  size_t line = 0;
  for (size_t at = 0; at < text.size();) {
    const size_t end = std::min(text.find('\n', at), text.size());
    ++line;
    std::string mistake;
    const Tokens tokens = Split(text.substr(at, end - at), &mistake);
    at = end + 1;
    if ((!tokens.empty() || !mistake.empty()) && !take(line, tokens, mistake)) return;
  }
}

}  // namespace pes::saves
