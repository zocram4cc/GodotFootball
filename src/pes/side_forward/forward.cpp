#include "forward.hpp"

namespace pes::side_forward {

float Forward(Asks& ask, const Numbers& numbers) {
  const int man = ask.Man();
  const int side = man >= 11 && man < 22;
  ask.FirstMethod();
  if (!ask.ForwardOfTeam(side)) return numbers.without_a_team;
  ask.FirstMethod();
  return float(*ask.ForwardOfTeam(side));  // PES asks for the team twice
}

}  // namespace pes::side_forward
