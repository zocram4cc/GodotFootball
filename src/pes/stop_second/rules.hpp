// Rules of the run stop rule (run_stop): each answers yes when what it names holds for this man's run. Numbers in numbers.hpp.
#pragma once
#include "match.hpp"

namespace pes::stop_second {

bool RunningBesideTheBall(Match& match);       // 0x140694D10
bool BallTurnedAwayBehindHim(Match& match);    // 0x14068DBA0
bool ManOnTheBallTurnsBack(Match& match);      // 0x14068E300
bool ManOnTheBallIsFree(Match& match, const Vec3& place);  // 0x1405A4F40
bool TheyGoDifferentWays(Match& match);  // 0x14068DE30
bool CrossOnItsWay(Match& match, int side);  // 0x1405A4B90
bool PassWouldBeCutOut(Match& match);     // 0x1405A1CC0

}  // namespace pes::stop_second
