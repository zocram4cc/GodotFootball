// The kits the 4chan Cup added to PES: two functions of its own behind the program's, 0x14252E700 and 0x14252E758. A team's kit may name PES's dummy kit
// with the team's number in the folder; before such a file is opened its name becomes that of the kit the team wears, so a team can have nine.
// Nothing here knows an address of PES's.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::own_kits {

inline constexpr int kKits = 9;
inline constexpr char kAnyDigit = '?', kKitDigit = '!';

// `pattern` at the head of `text`, each '?' a digit: the number they make, or -1.
inline int64_t TeamNamed(const char* text, const char* pattern) {
  uint32_t number = 0;
  for (; *pattern; ++pattern, ++text) {
    if (!*text) return -1;
    if (*pattern == kAnyDigit) {
      if (*text < '0' || *text > '9') return -1;
      number = number * 10 + uint32_t(*text - '0');
    } else if (*pattern != *text) {
      return -1;
    }
  }
  return number;
}

// Writes `made_of` over `text`: three '?' together become the team's number, '!' the kit's, counted from one. What stood behind the pattern follows.
// It gives the end of the text. Written from the front: a new name is never longer than the one it replaces.
inline char* Rename(char* text, size_t pattern_length, const char* made_of, uint32_t team, int kit) {
  const char* rest = text + pattern_length;
  while (*made_of) {
    if (*made_of == kAnyDigit) {
      text[2] = char('0' + team % 10), text[1] = char('0' + team / 10 % 10), text[0] = char('0' + team / 100);
      text += 3, made_of += 3;
    } else {
      *text++ = *made_of == kKitDigit ? char('1' + kit) : *made_of;
      ++made_of;
    }
  }
  while ((*text = *rest)) ++text, ++rest;
  return text;
}

}  // namespace pes::own_kits
