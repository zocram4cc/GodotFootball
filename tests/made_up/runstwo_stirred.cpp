// RunsTwo's functions that the match runs but not through all their branches (as defence_stirred.cpp does for Defence): where the match calls one, it is
// asked again with the same arguments, over and over, on a match stirred about each time - the restart, the period, the ball and where the 22 stand and face.
#include <algorithm>

#include "made_up.hpp"

void pes_fn_140A57800(PesState& s);

using pes::made_up::Case;
using pes::At;

namespace {

void StirTwo(Case& c) {
  const uint64_t match = At<uint64_t>(c.Main() + 0x270), object = At<uint64_t>(c.Main() + 0x40);
  if (c.Chance(0.3)) c.Poke(match + 0x1168, int32_t(c.One<int>({1, 1, 3, 3, 5, 7})));  // the period
  if (c.Chance(0.4)) c.Poke(match + 0x1554, int32_t(c.Int(0, 7)));                     // the restart
  if (c.Chance(0.4)) c.Poke(match + 0x1558, uint32_t(c.Int(0, 1)));                    // whose it is
  if (c.Chance(0.4)) c.Poke(match + 0x116C, int32_t(c.One<int>({1, 2, 2, 3, 4})));      // in play, stopped, at rest ...
  if (c.Chance(0.2)) c.Poke(match + 0x1574, int32_t(c.Int(0, 6)));                      // the phase
  if (object && c.Chance(0.6)) {
    const uint64_t ball = pes::Call<uint64_t>(c.s, pes_fn_140A57800, object);
    const bool by_a_goal = c.Chance(0.4);
    c.Poke(ball, by_a_goal ? (c.Chance(0.5) ? 1.0f : -1.0f) * c.Float(35, 52) : c.Float(-52, 52));
    c.Poke(ball + 4, c.Chance(0.6) ? 0.11f : c.Float(0.11f, 3.0f));
    c.Poke(ball + 8, by_a_goal ? c.Float(-12, 12) : c.Float(-34, 34));
  }
  const bool far = c.Chance(0.15);
  for (int man = 0; man < 22; ++man) {
    const uint64_t body = c.Motion(man);
    if (!body || !c.Chance(0.6)) continue;
    const float x = At<float>(body + 0x55C), z = At<float>(body + 0x564);
    c.Poke(body + 0x55C, far ? c.Float(-52, 52) : std::clamp(x + c.Float(-8, 8), -52.f, 52.f));
    c.Poke(body + 0x564, far ? c.Float(-34, 34) : std::clamp(z + c.Float(-8, 8), -34.f, 34.f));
    if (c.Chance(0.5)) c.Poke(body + 0x554, c.Float(0, 360));  // facing
  }
}

// One in eight asks at a time, each in its turn: all of them at one frame take longer than the match waits for a frame.
bool ItsTurn(const Case& c, int nth) { return (At<uint32_t>(At<uint64_t>(c.Main() + 0x270) + 0x1198) / 3000 + nth) % 8 == 0; }

}  // namespace

#define STIRRED_TWO(va)                      \
  MADE_UP_AT(va, va) {                       \
    if (ItsTurn(c, __LINE__)) StirTwo(c), c.CallAsGiven(); \
  }

STIRRED_TWO(1405D06C0)
STIRRED_TWO(1406049B0)
STIRRED_TWO(140921B20)
STIRRED_TWO(140924300)
STIRRED_TWO(1409F2990)
STIRRED_TWO(140639100)
STIRRED_TWO(14212D180)
STIRRED_TWO(14212C670)
STIRRED_TWO(1409FBCE0)
STIRRED_TWO(1405948D0)
STIRRED_TWO(140584480)
STIRRED_TWO(14059B180)
STIRRED_TWO(140A7BEE0)
STIRRED_TWO(1409F44B0)
STIRRED_TWO(142106110)
STIRRED_TWO(1409322D0)
STIRRED_TWO(140595AB0)
STIRRED_TWO(14059F250)
STIRRED_TWO(1405A2540)
STIRRED_TWO(1405A4790)
STIRRED_TWO(1409F4DB0)
STIRRED_TWO(14058EC10)
STIRRED_TWO(14092E7E0)
STIRRED_TWO(1405AB380)
STIRRED_TWO(140670A10)
STIRRED_TWO(140664EE0)
STIRRED_TWO(140611CE0)
STIRRED_TWO(14060C720)
STIRRED_TWO(140593290)
STIRRED_TWO(14060CB50)
STIRRED_TWO(140A534A0)
STIRRED_TWO(1405A2850)
STIRRED_TWO(14060FE20)
STIRRED_TWO(140611140)
STIRRED_TWO(140610A30)
STIRRED_TWO(1406121E0)
STIRRED_TWO(14060F9F0)
STIRRED_TWO(1405A3080)
STIRRED_TWO(140593E30)
STIRRED_TWO(1405BA100)
STIRRED_TWO(140A79240)
STIRRED_TWO(1405A7D10)
STIRRED_TWO(14068BD90)
STIRRED_TWO(140692810)
STIRRED_TWO(14068F600)
STIRRED_TWO(140692A00)
STIRRED_TWO(140692580)
STIRRED_TWO(140694D10)
STIRRED_TWO(14068DBA0)
STIRRED_TWO(14068E300)
STIRRED_TWO(1405A4F40)
STIRRED_TWO(14068DE30)
STIRRED_TWO(1405A4B90)
STIRRED_TWO(1405A1CC0)
STIRRED_TWO(140587F40)
STIRRED_TWO(140A716C0)
STIRRED_TWO(1405DFC70)
STIRRED_TWO(1405DFE40)
STIRRED_TWO(1405E0010)
STIRRED_TWO(140698950)
STIRRED_TWO(1405A5FF0)
STIRRED_TWO(14061B590)
STIRRED_TWO(14052A080)
STIRRED_TWO(1405082D0)
STIRRED_TWO(1406613F0)
STIRRED_TWO(1405A5240)
STIRRED_TWO(140644650)
STIRRED_TWO(140A54220)
STIRRED_TWO(140A3AC20)
STIRRED_TWO(1405A5670)
STIRRED_TWO(140587920)
STIRRED_TWO(140679D00)
STIRRED_TWO(14063BD70)
STIRRED_TWO(14063A290)
STIRRED_TWO(14063A3B0)
STIRRED_TWO(14063A370)
STIRRED_TWO(14063A3A0)
STIRRED_TWO(14063A420)
STIRRED_TWO(140509E50)
