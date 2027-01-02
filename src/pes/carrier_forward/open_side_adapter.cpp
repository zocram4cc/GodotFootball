// PES's 0x142124CC0: (the carrier's thought, a mate, which of two places of his) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "open_side.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(142118D40) X(142118C90) X(140A63950) X(140A8F890) X(142124FB0) X(140474C40) X(140470D60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::carrier_forward;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kThoughtMan = 0x00, kThoughtTeams = 0x08, kThoughtSituation = 0x20, kThoughtMates = 0x28;
constexpr uint64_t kManHeading = 0x10, kMates = 0xB6C, kPlaceOfMate = 0x0C, kSpot = 0x40;
constexpr int kAskedOrder = 6, kAnySubject = 255;  // of the coach's (OPEN which)
constexpr uint64_t kBearingAt = 0xA8;              // in the caller's room, where PES keeps it

bool OnThatSide(PesState& s, uint64_t thought, uint32_t mate, uint8_t second) {
  const uint64_t man_at = At<uint64_t>(thought + kThoughtMan);
  const int carrier = At<int32_t>(man_at);
  const int side = carrier >= 11 && carrier < 22 ? 1 : 0;
  CallFromPesFrame(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  if (mate > 21 || mate == uint32_t(carrier)) return false;
  const uint64_t mates = At<uint64_t>(thought + kThoughtMates) + kMates;
  const uint64_t entry = second ? CallFromPesFrame<uint64_t>(s, pes_fn_142118D40, mates, mate % 11)
                                : CallFromPesFrame<uint64_t>(s, pes_fn_142118C90, mates, mate % 11);
  const uint64_t place = entry + kPlaceOfMate;
  const bool asked = CallFromPesFrame<bool>(s, pes_fn_140A63950, At<uint64_t>(thought + kThoughtTeams), side, kAskedOrder, kAnySubject);
  const float nearest = asked ? kNearestWhenAsked_m : kNearest_m;
  const uint64_t spot = At<uint64_t>(thought + kThoughtSituation) + kSpot;
  const float away = CallFromPesFrame<float>(s, pes_fn_140A8F890, spot, place);
  if (nearest * nearest > away || away > kFarthestSquared) return false;

  const uint64_t bearing = s.gpr[RSP] + kBearingAt;
  At<float>(bearing) = 0.0f;
  uint64_t other_at = bearing;
  if (second)
    At<float>(bearing) = At<float>(man_at + kManHeading);
  else
    other_at = CallFromPesFrame<uint64_t>(s, pes_fn_142124FB0, bearing, thought);
  const float other = At<float>(other_at);
  CallFromPesFrame(s, pes_fn_140474C40, At<uint64_t>(thought + kThoughtSituation) + kSpot, bearing, place);
  const uint64_t heading_at = At<uint64_t>(thought + kThoughtMan) + kManHeading;
  const float to_place = At<float>(bearing), heading = At<float>(heading_at);
  if (Within180(to_place - heading) > kPositiveSideMost) return false;
  CallFromPesFrame(s, pes_fn_140470D60, heading_at, bearing, Turn(Within180(other - heading)));
  float off = to_place - At<float>(bearing);
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(off) > kWithin);
}

void PlaceOnOpenSide(PesState& s) {
  const uint64_t thought = s.gpr[RCX];
  const uint32_t mate = uint32_t(s.gpr[RDX]);
  const uint8_t second = uint8_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x98;
  const bool yes = OnThatSide(s, thought, mate, second);
  s.gpr[RSP] += 0x98;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(142124CC0, PlaceOnOpenSide, 1)
