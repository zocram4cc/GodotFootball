#include "turn.hpp"

#include <cmath>

namespace pes::turn_to_place {

bool IsLookedAt(int motion, const Numbers& n) { return motion >= n.first_motion && motion <= n.last_motion; }

bool MayHeadThere(float degrees_off, int phase, const Numbers& n) { return n.behind > float(std::abs(double(degrees_off))) || phase != n.phase_no; }

}  // namespace pes::turn_to_place
