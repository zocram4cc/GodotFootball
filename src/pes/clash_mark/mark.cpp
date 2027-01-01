#include "mark.hpp"

namespace pes::clash_mark {
namespace {

struct His {
  int points;
  bool full;     // a full action
  bool thirteen; // action 13 with its bit
  bool by_44;    // graded by his +0x44
};

bool Bit(uint32_t bits, int n) { return (bits >> n) & 1; }

His ForHisAction(Asks& ask, int action, const Numbers& numbers) {
  switch (action) {
    case 13:
      if (Bit(ask.HisBits(), 6)) return {numbers.his_13, false, true, false};
      break;
    case 8:
    case 9:
    case 10:
      if (ask.His3C() == 7) return {numbers.his_full, true, false, false};
      break;
    case 14:
      if (Bit(ask.HisBits(), 7)) return {numbers.his_full, true, false, false};
      break;
    case 11:
    case 12:
    case 56:
    case 61:
      return {numbers.his_full, true, false, false};
    default:
      break;
  }
  if (action != 13 && !Bit(ask.HisBits(), 16)) return {0, false, false, false};
  const int kind = ask.His44();
  if (kind == 2) return {numbers.by_44_two, false, false, true};
  if (kind == 3) return {numbers.by_44_three, false, false, true};
  return {numbers.by_44_other, false, false, false};
}

// 0 up to `from`, 1 from `to` on.
float Share(float value, float from, float to, float span) {
  if (!(from < value)) return 0.0f;
  return value < to ? (value - from) / span : 1.0f;
}

uint8_t ForHisTurn(Asks& ask, const Numbers& numbers) {
  const float ball = Share(ask.HisTurnFromBall_deg(), numbers.ball_from_deg, numbers.ball_to_deg, numbers.ball_from_deg);
  const uint8_t points = uint8_t(int64_t(ball * numbers.turned));
  if (points != 0) return points;
  const float me = Share(ask.HisTurnFromMe_deg(), numbers.me_from_deg, numbers.me_to_deg, numbers.me_span_deg);
  return uint8_t(int64_t(me * numbers.turned));
}

}  // namespace

uint8_t Mark(Asks& ask, const Numbers& numbers) {
  const int action = ask.HisAction();
  const His his = ForHisAction(ask, action, numbers);
  uint8_t mark = uint8_t(his.points);

  const int mine = ask.MyAction();
  const bool seventeen = mine == 17;
  if (seventeen) {
    mark += uint8_t(his.full ? numbers.mine_17_full : his.thirteen ? numbers.mine_17_13 : his.by_44 ? numbers.mine_17_44 : numbers.mine_17_else);
  } else if (mine == 16 && Bit(ask.MyBits(), 30)) {
    const bool graded = action == 13 || Bit(ask.HisBits(), 16);
    if (!graded || ask.His44() != 3) mark += uint8_t(numbers.mine_16);
  }

  ask.AskBeforeTheHold();
  if ((ask.PadAnswers() || his.full) && ask.IsHeld() && seventeen) mark += uint8_t(numbers.held);
  if (!his.by_44) return mark;

  uint8_t turned = 0;
  if (ask.IsMyEvent6Or7()) turned = ForHisTurn(ask, numbers);
  if (uint8_t(action - 16) > 1) mark += seventeen ? turned : uint8_t(turned >> 1);  // his action, not mine
  if (ask.His44() != 3) return mark;

  const float apart = ask.HisPlaceToBall_m();
  float far = 0.0f;
  if (!(numbers.ball_from_m >= apart)) far = !(apart >= numbers.ball_to_m) ? apart - numbers.ball_from_m : 1.0f;
  return uint8_t(int64_t(far * numbers.far_from_ball + float(mark)));
}

}  // namespace pes::clash_mark
