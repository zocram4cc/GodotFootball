#pragma once

// What our own EDIT and SYSTEM files share: every one begins with the version of the format and its kind; '#' starts a comment;
// words may be quoted; a message names the line. This is the one place that knows the versions. When the format changes, the old
// reader stays as a converter to the new one.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pes::saves {

inline constexpr std::string_view kFormatVersion = "v1alpha1";

inline std::string FileHeader(std::string_view kind) {
  return "version  " + std::string(kFormatVersion) + "\nkind     " + std::string(kind) + "\n";
}

// A word of a line, or a "quoted text"; , and | stand alone.
struct Token {
  std::string text;
  bool quoted = false;
};

using Tokens = std::vector<Token>;
using Span = std::span<const Token>;
using Names = std::span<const std::string_view>;

// Takes the header of a file of kind `wanted`, line by line.
class HeaderReader {
 public:
  explicit HeaderReader(std::string_view wanted) : wanted_(wanted) {}
  // True when the line belongs to the header. `wrong` says what is, and then nothing further of the file is read.
  bool Takes(const Tokens& line, std::string* wrong);
  // What is wrong with a file that ended within its header; empty when nothing is.
  std::string Unfinished() const;

 private:
  std::string Mistake() const;
  std::string_view wanted_;
  std::array<std::string, 2> said_;  // what 'version' and 'kind' say
  size_t lines_ = 0;
};

// Every line of `text` that says something: its number from 1, its words, and why it cannot be read (else empty). Stops when
// `take` answers false.
void EachLine(std::string_view text, const std::function<bool(size_t, const Tokens&, const std::string&)>& take);

// The words of a line; what follows a # is left out. `mistake`: why the line cannot be read, else left as it is.
Tokens Split(std::string_view line, std::string* mistake);
// `s` as Split reads it back between quotes.
std::string Quoted(std::string_view s);
// How many bytes the UTF-8 character at `s` takes, 0 when the bytes are not one.
size_t Utf8Bytes(std::string_view s);
std::string Lower(std::string_view s);
// "; did you mean 'x'?" when one of `names` is near `word`, else nothing.
std::string Meant(const std::string& word, std::initializer_list<Names> names);
// The index of the lower-case `word` in `names`, or -1.
int Find(const std::string& word, Names names);

// The words of `t` joined, lower case.
inline std::string Words(Span t) {
  std::string out;
  for (const Token& token : t) out += (out.empty() ? "" : " ") + Lower(token.text);
  return out;
}
// The pieces of `t` between the separator tokens.
inline std::vector<Span> Cut(Span t, std::string_view separator) {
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
inline size_t Begins(Span t, std::string_view key) {
  size_t words = 0;
  for (size_t at = 0; at <= key.size(); ++words) {
    const size_t end = std::min(key.find(' ', at), key.size());
    if (words >= t.size() || t[words].quoted || Lower(t[words].text) != Lower(key.substr(at, end - at))) return 0;
    at = end + 1;
  }
  return words;
}

}  // namespace pes::saves
