// 0x140A62B30 (?, man) -> 0..13: his place in the formation, told apart into the two sides of the pitch by the across coordinate of his spot
// (of his partner's spot while two men have swapped). Asked by 0x140523390. PES's switch is a table in its program; it is read from there.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A41BE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::Call;

enum { RAX = 0, RDX = 2, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8, kPlan = 0xC48, kSpots = 0x3AA4, kPlaces = 0x3FB8, kSwappedFirst = 0x7D8C, kSwappedSecond = 0x7D90,
                   kSwapOff = 0x7D98, kSwitchTargets = 0x140A62CF0, kImage = 0x140000000;

// PES's cases by where its switch jumps. `plus`: one more on the positive side.
struct Case {
  uint32_t at;
  uint32_t code;
  bool plus;
};
constexpr Case kCases[] = {{10890285, 0, false}, {10890298, 1, false}, {10890314, 2, true},  {10890337, 4, false}, {10890353, 5, false},
                           {10890369, 6, true},  {10890392, 8, false}, {10890408, 11, false}, {10890424, 9, true},  {10890447, 12, false}};
constexpr uint32_t kOtherPlace = 13;

uint32_t Place(PesState& s, int32_t man) {
  const int side = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t slot = uint32_t(man) <= 21 ? uint32_t(man) % 11 : 0;
  const uint64_t plan = Call<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMain), side) + kPlan;
  const uint32_t role = At<uint32_t>(plan + kPlaces + 4 * slot);
  float across = At<float>(plan + kSpots + 12 * slot);
  if (Call<bool>(s, pes_fn_140A41BE0, plan) && At<uint8_t>(plan + kSwapOff) == 0) {
    const int32_t first = At<int32_t>(plan + kSwappedFirst);
    if (first == int32_t(slot))
      across = At<float>(plan + kSpots + 12 * int64_t(At<int32_t>(plan + kSwappedSecond)));
    else if (At<int32_t>(plan + kSwappedSecond) == int32_t(slot))
      across = At<float>(plan + kSpots + 12 * int64_t(first));
  }
  if (role > 9) return kOtherPlace;
  const uint32_t target = At<uint32_t>(kSwitchTargets + 4 * role);
  for (const Case& c : kCases)
    if (target == c.at) return c.code + (c.plus && across > 0.f ? 1 : 0);
  return kOtherPlace;
}

void AskedPlace(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // a register and 0x30 bytes
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const uint32_t place = Place(s, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = place;
}

}  // namespace

PES_REPLACE_ANSWERS(140A62B30, AskedPlace, 4, {s.gpr[RSP], 8})
