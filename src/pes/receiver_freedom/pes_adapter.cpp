// Between PES's match and rules.hpp (0x142139080): (-, the side, a place, the list of defenders) -> how free the place is, 0 to 1.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "empty_list.hpp"
#include "rules.hpp"
#include "../windows_math.hpp"

#define PES_FUNCTIONS(X) X(140A8F890) X(140474C40) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::receiver_freedom;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xE8, kBearingAt = 0x60, kOtherBearingAt = 0x70;  // PES's stack below its caller's, and what it lends on it

uint64_t AddressOf(const Point& p) { return reinterpret_cast<uint64_t>(&p); }

float HowFree(PesState& s, uint64_t place, const List& list) {
  const Numbers& n = kPes;
  const auto squared = [&](uint64_t a, uint64_t b) { return CallFromPesFrame<float>(s, pes_fn_140A8F890, a, b); };
  const auto bearing = [&](uint64_t from, uint64_t to, uint64_t out) {
    return CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, from, out, to);
  };
  const float from_origin = squared(AddressOf(list.origin), place);
  if (from_origin > n.origin_farthest_squared) return 0.0f;
  const uint64_t other = bearing(place, AddressOf(list.other), s.gpr[RSP] + kBearingAt);
  const uint64_t one = bearing(place, AddressOf(list.one), s.gpr[RSP] + kOtherBearingAt);
  float open = OpennessOfTheAngle(At<float>(one), At<float>(other));
  if (0.0f >= open) return 0.0f;

  for (uint32_t i = 0; i < list.count; ++i) {
    const Defender& him = list.defender[i];
    if (!him.counts || him.reach * him.reach > from_origin) continue;
    const float towards = At<float>(bearing(AddressOf(him.at), place, s.gpr[RSP] + kBearingAt));
    const float from_him = squared(AddressOf(him.at), place);
    const float from_the_origin = squared(AddressOf(list.origin), place);
    const float off = std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, towards, him.bearing));
    const float distance_part = pes::windows::powf(DistancePart(from_him), n.distance_power);
    float free_of_him = 0.0f;
    if (!(from_the_origin <= him.reach * him.reach)) {
      const float in_cone = InHisCone(off, distance_part, him.flagged != 0);
      free_of_him = pes::windows::powf(1.0f - in_cone * (him.flagged ? n.weight_flagged : n.weight), n.answer_power);
    }
    const float left = free_of_him * open;
    open = left > 1.0f ? 1.0f : 0.0f > left ? 0.0f : left;
  }
  return CappedByDistance(open, from_origin);
}

// (a list of men) -> the same list, empty
void EmptyTheList(PesState& s) {
  Empty(At<Men>(s.gpr[RCX]));
  s.gpr[RAX] = s.gpr[RCX];
}

void AskedHowFree(PesState& s) {
  const uint64_t entry = s.gpr[RSP], place = s.gpr[R8];
  const List& list = At<List>(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const float free = HowFree(s, place, list);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, free);
}

}  // namespace

PES_REPLACE_ANSWERS(142139080, AskedHowFree, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1421376B0, EmptyTheList, 8, {s.gpr[RCX], sizeof(pes::receiver_freedom::Men)})
