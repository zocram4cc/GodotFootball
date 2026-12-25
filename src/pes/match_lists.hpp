// What PES's menus before a match choose from, read from the install (docs/re/pes-re-prematch-menu.md 3): teams by league, stadiums, balls, texts.
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/vfs.hpp"

namespace pes {

using Bytes = std::vector<uint8_t>;

struct ListedBall { int id = 0; std::string name; };
struct ListedStadium { int id = 0; std::string name; };
struct ListedLeague {
  int competition = 0;          // PES's number of it; its emblem and flag go by it
  int flag = 0;                 // its country's, common/render/symbol/flag/flag_NNN; 0: of none
  std::string name;
  std::vector<uint32_t> teams;  // PES's team numbers, by their place in the league
};
struct MatchLists {
  std::vector<ListedBall> balls;
  std::vector<ListedStadium> stadiums;
  std::vector<ListedLeague> leagues;
};

// The parses take the files as they are after UnwrapWesys; one of a wrong size gives an empty list.
std::vector<ListedBall> ParseBalls(std::span<const uint8_t> ball);
std::vector<ListedStadium> ParseStadiums(std::span<const uint8_t> stadium, std::span<const uint8_t> order);  // those the order file places
std::vector<ListedLeague> ParseLeagues(std::span<const uint8_t> entry, std::span<const uint8_t> regulation, std::span<const uint8_t> competition,
                                       std::span<const uint8_t> country);  // those with teams
std::optional<MatchLists> ReadMatchLists(const PesVfs& vfs, std::string* error);

// The menus' texts (<language>/string/all.str), by the number PES's code calls them by: the section's above 16 bits, the text's in it below.
class MenuTexts {
 public:
  static std::optional<MenuTexts> Parse(std::span<const uint8_t> file);  // none: it is cut off
  std::string Find(uint32_t number) const;                               // "" when there is no such text

 private:
  std::map<uint32_t, std::string> texts_;
};

}  // namespace pes
