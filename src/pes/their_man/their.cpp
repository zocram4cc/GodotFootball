#include "their.hpp"

#include <cstdint>

namespace pes::their_man {
namespace {

int SideOf(int man) { return man >= 11 && man < 22; }

}  // namespace

int TheirMan(Asks& ask, int man, const Numbers& numbers) {
  const int mine = SideOf(man);
  const int holder = ask.ManOnTheBall();
  if (uint32_t(holder) <= 21 && (holder >= 11) != mine) return holder;
  // The side he is not on, by his number; 1 for a number below 11.
  const int side = man >= 11 ? man >= 22 : 1;
  const int named = ask.NamedManOfTeam(side);
  if (uint32_t(named) > 21 || (named >= 11) == mine) return numbers.nobody;
  return named;
}

}  // namespace pes::their_man
