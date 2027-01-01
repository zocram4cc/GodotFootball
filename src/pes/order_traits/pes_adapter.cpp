// What PES's 94 orders (what a man is told to do) have in common: a table of properties, asked one or several at a time.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

namespace {

using pes::At;

constexpr uint64_t kTraits = 0x1426484F0;
constexpr int kOrders = 94;
constexpr uint32_t TraitsOf(int which) { return 1u << which; }
uint32_t TraitsOfOrder(int order) { return order < kOrders ? At<uint32_t>(kTraits + 4 * int64_t(order)) : 0; }

// Has the order one of these properties? (the order)
template <uint32_t kAny>
void Has(PesState& s) {
  s.gpr[0] = (s.gpr[0] & ~uint64_t{0xFF}) | uint64_t((TraitsOfOrder(int32_t(s.gpr[1])) & kAny) != 0);
}
// Property 13, which what he does now can also have by itself. (what he does now: the order is its second byte)
void HasThirteen(PesState& s) {
  constexpr uint64_t kOrder = 0x01, kOwn = 0x08;
  const uint64_t doing = s.gpr[1];
  const bool yes = ((At<uint32_t>(doing + kOwn) | TraitsOfOrder(At<int8_t>(doing + kOrder))) & TraitsOf(13)) != 0;
  s.gpr[0] = (s.gpr[0] & ~uint64_t{0xFF}) | uint64_t(yes);
}
// What an order needs, times a number (one factor for each). (which, -, the number second)
void TimesItsFactor(PesState& s) {
  constexpr uint64_t kFactors = 0x142648668;
  const float product = s.x_f32(1) * At<float>(kFactors + 4 * uint64_t(uint32_t(s.gpr[1])));
  s.xmm[0][0] = s.xmm[1][0], s.xmm[0][1] = s.xmm[1][1], s.set_x_f32(0, product);
}

}  // namespace

// OPEN what each property means; the number of the bit stands for it.
PES_REPLACE_ANSWERS(140A6E1E0, Has<1u << 0>, 1)
PES_REPLACE_ANSWERS(140A6E540, Has<1u << 2>, 1)
PES_REPLACE_ANSWERS(140A6E150, Has<1u << 3>, 1)
PES_REPLACE_ANSWERS(140A6E1C0, Has<1u << 4>, 1)
PES_REPLACE_ANSWERS(140A6E5E0, Has<1u << 5>, 1)
PES_REPLACE_ANSWERS(140A6E580, Has<1u << 6>, 1)
PES_REPLACE_ANSWERS(140A6E4B0, Has<1u << 7>, 1)
PES_REPLACE_ANSWERS(140A6E070, Has<1u << 8>, 1)
PES_REPLACE_ANSWERS(140A6E450, Has<1u << 9>, 1)
PES_REPLACE_ANSWERS(140A6E430, Has<1u << 10>, 1)
PES_REPLACE_ANSWERS(140A6E5A0, Has<1u << 11>, 1)
PES_REPLACE_ANSWERS(140A6E090, Has<1u << 12>, 1)
PES_REPLACE_ANSWERS(140A6E300, Has<1u << 15>, 1)
PES_REPLACE_ANSWERS(140A6E340, Has<1u << 16>, 1)
PES_REPLACE_ANSWERS(140A6E200, Has<1u << 19>, 1)
PES_REPLACE_ANSWERS(140A6E630, Has<1u << 20>, 1)
PES_REPLACE_ANSWERS(140A6E470, Has<1u << 25>, 1)
PES_REPLACE_ANSWERS(140A6E110, Has<1u << 27>, 1)
PES_REPLACE_ANSWERS(140A6E050, Has<212992>, 1)
PES_REPLACE_ANSWERS(140A6E0D0, Has<704>, 1)
PES_REPLACE_ANSWERS(140A6E0F0, Has<201326592>, 1)
PES_REPLACE_ANSWERS(140A6E130, Has<67108868>, 1)
PES_REPLACE_ANSWERS(140A6E320, Has<196608>, 1)
PES_REPLACE_ANSWERS(140A6E3F0, Has<101711931>, 1)
PES_REPLACE_ANSWERS(140A6E3C0, HasThirteen, 1)
PES_REPLACE_ANSWERS(140A6D400, TimesItsFactor, pes::kAnswersAFloat)
