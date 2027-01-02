// Between PES's match and square.hpp: 0x1405A65A0(match ai, player, spot, asked).
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "square.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140439EF0) X(14043A0A0) X(140456EA0) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::square_ball;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kContextAnalysis = 0x18, kAnalysisBallHere = 0x2482C, kTeamWay = 0x250;
constexpr uint64_t kBodyPosition = 0x55C, kBodySpeedUp = 0x574, kBodySpeedAcross = 0x57C;

Spot SpotAt(uint64_t place) { return {At<float>(place), At<float>(place + 8)}; }

bool MayPlayIt(PesState& s, uint64_t context, uint32_t player, uint64_t spot, uint8_t asked) {
  if (asked >= kPes.asked_below) return false;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int side = (int(player) >= 11 && int(player) < 22) ? 1 : 0;
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const uint64_t side_slot = s.gpr[RSP] + 0xB8;  // in PES's stack frame
  At<int32_t>(side_slot) = side;
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t ball = analysis + kAnalysisBallHere;
  if (!SameSideOf(SpotAt(me + kBodyPosition).across, SpotAt(ball).across, SpotAt(spot).across)) return false;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float way = At<float>(team + kTeamWay);
  const auto off_the_way = [&](uint64_t to) {
    const float bearing = CallFromPesFrame<float>(s, pes_fn_140439EF0, ball, to);
    return float(std::abs(double(CallFromPesFrame<float>(s, pes_fn_14043A0A0, way, bearing))));
  };
  if (kPes.pass_off_way > off_the_way(spot)) return false;

  const int theirs = CallFromPesFrame<int>(s, pes_fn_140456EA0, side_slot);
  float nearest = 1e6f;  // m²: nobody
  uint32_t who = 0xFF;
  for (int k = 0; k < 11; ++k) {
    const uint32_t man = uint32_t(theirs * 11 + k);
    if (man > 21 || At<uint8_t>(match + kMatchOnThePitch + int64_t(theirs * 11) + k) == 0) continue;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
    const float squared = Squared(SpotAt(body + kBodyPosition), SpotAt(spot));
    if (nearest > squared) nearest = squared, who = man;
  }
  if (who > 21) return false;
  const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who);
  const float his_across = SpotAt(him + kBodyPosition).across;
  if (SameSideOf(his_across, SpotAt(spot).across, SpotAt(ball).across)) return false;  // he has to be between the ball and the spot

  const unsigned frames = LookAhead(CallFromPesFrame<float>(s, pes_fn_141E532D0));
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who);
  const float ahead = float(frames);
  const Spot later{ahead * At<float>(again + kBodySpeedUp) + At<float>(again + kBodyPosition),
                   ahead * At<float>(again + kBodySpeedAcross) + At<float>(again + kBodyPosition + 8)};
  const float his = Squared(later, SpotAt(spot));
  if (kPes.their_clear_squared > his) return false;
  if (Squared(SpotAt(me + kBodyPosition), SpotAt(spot)) > his) return false;
  return !(kPes.his_off_way > off_the_way(him + kBodyPosition));  // PES's side for a number that is not one
}

void PlaysItSquare(PesState& s) {
  const uint64_t context = s.gpr[RCX], spot = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint8_t asked = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x98;  // PES's stack at its calls
  const bool answer = MayPlayIt(s, context, player, spot, asked);
  s.gpr[RSP] += 0x98;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(1405A65A0, PlaysItSquare, 1, {s.gpr[R8], 12})
