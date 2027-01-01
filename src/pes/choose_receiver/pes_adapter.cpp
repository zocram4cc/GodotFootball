// Between PES's match and the choice of the team-mate to play to (0x142127FF0, asked by 0x14212A700): of those fit for it, ahead no further
// than the line asked for, inside a cone round the way asked for and without three opponents at their spot, the last one PES looks at whose
// distance from the middle of the pitch differs from that of the one held.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(140A48A10) X(140A489F0) X(140A48A30) X(14124DAD0) X(14063E960) X(142118D20) X(142118D40) X(142124CC0) X(140439EF0)          \
  X(140477130) X(140481B00) X(140456EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;
using pes::choose_receiver::kPes;

enum Register { RAX = 0, RCX = 1, RSP = 4 };

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

uint32_t Choose(PesState& s, uint64_t context) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const auto passer = [&] { return At<uint32_t>(At<uint64_t>(context)); };
  const uint32_t first_man = passer();
  uint32_t side = int32_t(first_man) >= 11 && int32_t(first_man) < 22;
  const uint64_t teams = At<uint64_t>(context + 8);
  const uint64_t field = At<uint64_t>(main() + kMainField);
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), first_man);
  CallFromPesFrame(s, pes_fn_140A489F0, main(), first_man);
  CallFromPesFrame(s, pes_fn_140A48A30, main(), side);
  const uint64_t gifts = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main(), passer()));
  uint8_t ability = At<uint8_t>(gifts + 0x1B);
  if (CallFromPesFrame<bool>(s, pes_fn_14063E960, teams, passer(), kPes.skill)) ability = uint8_t(ability + kPes.skill_adds);

  uint32_t chosen = kNobody;
  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t man = side * 11 + k;
    const auto records = [&] { return At<uint64_t>(context + 0x28) + 0xB6C; };
    if (CallFromPesFrame<int32_t>(s, pes_fn_142118D20, records(), k) != kPes.fit_is) continue;
    const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
    const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_142118D40, records(), k);
    if (!CallFromPesFrame<bool>(s, pes_fn_142124CC0, context, man, 1, 0)) continue;
    const float value = At<float>(record + 0xEC);
    if (kPes.least > value) continue;
    float most = kPes.most;
    if (At<float>(record + 0xE8) > kPes.near_goal_over && At<int32_t>(record) <= kPes.near_goal_kind) most = kPes.most_near_goal;
    if (value > most) continue;

    const float forward = At<float>(At<uint64_t>(context) + 0x14);
    const float ahead = forward * At<float>(record + 0xC);
    if (ahead > forward * At<float>(At<uint64_t>(context + 0x28) + 0xBA0)) continue;
    if (ahead > At<float>(field + 0x18)) continue;
    const float dz = At<float>(me + kMotionPosition + 8) - At<float>(record + 0x14), dx = At<float>(me + kMotionPosition) - At<float>(record + 0xC);
    const float distance = std::sqrt(dz * dz + dx * dx);
    const float direction = CallFromPesFrame<float>(s, pes_fn_140439EF0, me + kMotionPosition, record + 0xC);
    float cone = kPes.cone_deg;
    if (CallFromPesFrame<float>(s, pes_fn_140477130, me) > kPes.pressed_over) {
      cone = kPes.cone_pressed_deg;
    } else if (kPes.close_m > distance ||
               (kPes.middling_m > distance && At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0 && ability > kPes.ability_high)) {
      cone = kPes.cone_wide_deg;
    }
    if (CallFromPesFrame<float>(s, pes_fn_140481B00, At<uint64_t>(context + 0x20) + 56, direction) >= cone) continue;  // no number passes

    // The opponents by their distance to the spot: nearest first, then each man's place in that list.
    const int64_t theirs = CallFromPesFrame<int32_t>(s, pes_fn_140456EA0, AddressOf(side));
    const uint64_t list = record + 0x18;
    const uint32_t nearest = uint32_t(At<int32_t>(theirs < 2 ? list + uint64_t(theirs * 88) : list));
    if (nearest <= 21) {
      float mine = 0.0f;
      if (man <= 21) mine = At<float>(list + uint64_t((man >= 11 ? 11 : 0) + At<uint8_t>(list + man + 0xB2)) * 8 + 4);
      const float his = At<float>(list + uint64_t((nearest >= 11 ? 11 : 0) + At<uint8_t>(list + nearest + 0xB2)) * 8 + 4);
      if (kPes.marker_least_m2 > his) continue;
      if (mine > his - kPes.marker_slack_m2) continue;
      uint32_t crowd = 0;
      for (uint32_t n = 0;; ++n) {
        const uint32_t count = theirs < 2 ? At<uint8_t>(record + uint64_t(theirs) + 0xC8) : 0;
        if (n >= count) break;
        const uint64_t entry = theirs < 2 && n < 11 ? list + uint64_t(theirs * 11 + n) * 8 : list;
        if (At<uint32_t>(entry) > 21 || At<float>(entry + 4) > kPes.crowd_within_m2) break;
        ++crowd;
      }
      if (crowd >= kPes.crowd) continue;
    }

    if (chosen > 21) {
      chosen = man;
      continue;
    }
    const uint64_t held = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), chosen);
    const float held_wide = std::fabs(At<float>(held + kMotionPosition + 8)), wide = std::fabs(At<float>(him + kMotionPosition + 8));
    if (wide > held_wide || held_wide > wide) chosen = man;  // PES: wider or narrower, either takes over
  }
  return chosen;
}
// (context) -> man
void AskChoose(PesState& s) {
  constexpr uint64_t kBelow = 0x108;  // seven registers and 208 bytes
  const uint64_t context = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const uint32_t chosen = Choose(s, context);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = chosen;
}

}  // namespace

PES_REPLACE_ANSWERS(142127FF0, AskChoose, 4)
