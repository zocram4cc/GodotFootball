// Defence's functions that the match runs but not through all their branches: where the match calls one, it is asked again with the
// same arguments, over and over, on a match stirred about each time - the restart, the period and where the 22 stand and face.
#include <algorithm>

#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

void Stir(Case& c) {
  const uint64_t match = At<uint64_t>(c.Main() + 0x270);
  if (c.Chance(0.3)) c.Poke(match + 0x1168, int32_t(c.One<int>({1, 1, 3, 3, 5, 7})));  // the period
  if (c.Chance(0.5)) c.Poke(match + 0x1554, int32_t(c.Int(0, 7)));                     // the restart
  if (c.Chance(0.5)) c.Poke(match + 0x1558, uint32_t(c.Int(0, 1)));                    // whose it is
  if (c.Chance(0.5)) c.Poke(match + 0x116C, int32_t(c.One<int>({1, 2, 2, 3, 4})));      // in play, stopped, at rest ...
  if (c.Chance(0.3)) c.Poke(match + 0x1574, int32_t(c.Int(0, 6)));                      // the phase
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

}  // namespace

#define STIRRED(va) \
  MADE_UP_AT(va, va) { Stir(c), c.CallAsGiven(); }

STIRRED(1404339F0)
STIRRED(140439F50)
STIRRED(14043B870)
STIRRED(14043C410)
STIRRED(140507740)
STIRRED(14050CD40)
STIRRED(14050CD70)
STIRRED(14050D250)
STIRRED(14050D280)
STIRRED(14050D610)
STIRRED(140520350)
STIRRED(140523A10)
STIRRED(140526890)
STIRRED(140527140)
STIRRED(140527E10)
STIRRED(140528380)
STIRRED(1405293E0)
STIRRED(140529490)
STIRRED(14052A350)
STIRRED(14052A820)
STIRRED(14052C4E0)
STIRRED(14052C720)
STIRRED(14052C8B0)
STIRRED(14052D350)
STIRRED(14052EAB0)
STIRRED(140531E00)
STIRRED(140582E10)
STIRRED(14058BCF0)
STIRRED(14058C870)
STIRRED(14058CF90)
STIRRED(14058E680)
STIRRED(14058EB90)
STIRRED(1405976D0)
STIRRED(1405A7270)
STIRRED(1405A9950)
STIRRED(1405AABA0)
STIRRED(1405B9200)
STIRRED(1405BA6B0)
STIRRED(1405BEBD0)
STIRRED(1405C0F00)
STIRRED(1405CE4E0)
STIRRED(140604A00)
STIRRED(140608180)
STIRRED(1406192D0)
STIRRED(14061B660)
STIRRED(14061F940)
STIRRED(140620590)
STIRRED(140620900)
STIRRED(1406216A0)
STIRRED(1406228E0)
STIRRED(140622A80)
STIRRED(140625A70)
STIRRED(140625B60)
STIRRED(140625E00)
STIRRED(1406276B0)
STIRRED(14062C400)
STIRRED(14063FDC0)
STIRRED(1406405C0)
STIRRED(140653EA0)
STIRRED(14066DAD0)
STIRRED(140676530)
STIRRED(140676B50)
STIRRED(140697560)
STIRRED(1406B17A0)
STIRRED(1406B1B50)
STIRRED(1406B1BD0)
STIRRED(1406B1C20)
STIRRED(1406B2030)
STIRRED(1406B4E70)
STIRRED(1406B4EA0)
STIRRED(1406B8E40)
STIRRED(1406D9010)
STIRRED(1409246A0)
STIRRED(1409266E0)
STIRRED(140927D50)
STIRRED(14092D580)
STIRRED(14096F9A0)
STIRRED(140972870)
STIRRED(1409F5260)
STIRRED(1409F8870)
STIRRED(140A39A80)
STIRRED(140A40110)
STIRRED(140A4D350)
STIRRED(140A4E7C0)
STIRRED(140A50E00)
STIRRED(140A51D50)
STIRRED(140A53690)
// The pads of a side, half the time with something left in the high half of the side's register.
MADE_UP_AT(140A55D40, 140A55D40) {
  Stir(c);
  if (c.Chance(0.5)) c.s.gpr[2] |= uint64_t(c.Int(1, 1000)) << 32;
  c.CallAsGiven();
}
STIRRED(140A72FB0)
STIRRED(140A74DB0)
STIRRED(140A76440)
STIRRED(140A77000)
STIRRED(14210E200)
STIRRED(14211C610)
STIRRED(14212C0F0)
STIRRED(14212CB30)
STIRRED(142135EE0)
STIRRED(142136330)
STIRRED(142136F00)
STIRRED(142137180)
STIRRED(142137460)
STIRRED(142138FF0)

// The feint's first way, half the time with the ball coming to him and low, or at a height that is no number.
void pes_fn_140A57800(PesState& s);
MADE_UP_AT(14212C2C0, 14212C2C0) {
  Stir(c);
  const uint64_t senses = At<uint64_t>(c.Arg(3) + 0x20);
  const uint64_t ball = pes::CallFromPesFrame<uint64_t>(c.s, pes_fn_140A57800, At<uint64_t>(c.Main() + 0x40));
  if (c.Chance(0.5)) {
    c.Poke(senses + 0x6C, uint8_t(1));
    c.Poke(ball + 4, c.Chance(0.5) ? __builtin_nanf("") : c.Float(0, 0.5f));
  }
  c.CallAsGiven();
}
