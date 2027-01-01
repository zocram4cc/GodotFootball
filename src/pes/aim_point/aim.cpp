#include "aim.hpp"

#include <cmath>

namespace pes::aim_point {
namespace {

float Wrapped(float angle) {
  if (0.0f <= angle) return angle >= 360.0f ? angle - 360.0f : angle;
  return angle + 360.0f;
}

bool Same(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

// The actions that have their own point. True: nothing more is to be aimed.
bool AimByAction(Asks& ask, Order& order, const Numbers& numbers) {
  if (order.action == 5) {
    order.aim = {ask.Forward() * ask.PitchX0(), 0.0f, 0.0f};
    return true;
  }
  if (order.action == 35) {
    order.mark = ask.Mine();
    ask.Along(order.mark, Wrapped(ask.Facing()), numbers.short_m);
    return true;
  }
  if (order.action == 55) {
    order.aim = {0.0f, 0.0f, ask.Mine().z};
    return true;
  }
  if (order.situation == 7 && ask.ByteAnswers3F0() && ask.MatchWord(Match::kWaits) != 2) {
    if (order.kind != 78) order.aim = {0.0f, 0.0f, 0.0f};
    return true;
  }
  if (order.kind == 78) return true;
  const int keeper = ask.KeepersNumber();
  const int man = ask.Man();
  return keeper == (uint32_t(man) <= 21 ? man % 11 : 0) && !ask.TeamByte255() && ask.MatchWord(Match::kWaits) == 6;
}

// While the match waits for a thing of kind 4: turned from the ball toward the partner's man.
void AimForKind4(Asks& ask, Order& order, const Numbers& numbers) {
  if (!ask.AnswersF4B30()) return;
  const int man = ask.Man();
  const int number = uint32_t(man) <= 21 ? man % 11 : 0;
  const int partner = ask.PartnersMan(number);
  if (uint32_t(partner) > 21) return;
  const Point his = ask.PlaceOf(partner), ball = ask.Ball();
  const float to_ball = ask.Bearing(ask.Mine(), ball);
  const float to_him = ask.Bearing(ask.Mine(), his);
  const float apart = std::fabs(ask.Difference(to_ball, to_him));
  float angle = ask.Toward(to_ball, to_him, apart * numbers.turn_share);
  const float middle = 0.0f < ask.Spot().z ? 0.0f : 180.0f;
  if (std::fabs(ask.Difference(middle, angle)) > numbers.widest_deg) angle = ask.Toward(middle, angle, numbers.widest_deg);
  order.aim = ask.Mine();
  ask.Along2(order.aim, angle, numbers.step_m);
}

// The taker's aim while the match waits for a thing of kind 2.
void AimForKind2(Asks& ask, Order& order, const Numbers& numbers) {
  if (ask.MatchWord(Match::kTaker) == ask.Man()) {
    const bool clock = ask.MatchWord(Match::kClock) == 3;
    Point at = ask.Mine();
    if (!clock || ask.MatchWord(Match::kPlay) == 3) ask.Along(at, ask.Direction(), numbers.step_m);
    else at = ask.Ball();
    order.aim = at;
  }
  if (ask.MatchWord(Match::kTaker) != ask.Man()) return;
  if (order.action != 26 && ask.MatchByte11B0() > numbers.match_byte_high &&
      (ask.MatchWord(Match::kClock) != 3 || ask.MatchWord(Match::kPlay) != 3))
    return;
  if (ask.RecordByte() == 29) {
    order.aim = ask.Spot();
    const Point from = ask.Spot(), to{from.x, 0.0f, 0.0f};
    ask.Along2(order.aim, ask.BearingOf(from, to), numbers.step_m);
    order.aim_too = order.aim;
  } else {
    float angle = 0.0f;
    if (ask.InputNamesADirection(angle)) {
      ask.Along(order.aim, angle, numbers.step_m);
    } else {
      const bool bit = ask.RecordByte() == 26 && ask.RecordBit0();
      if (ask.MatchByte11B0() > numbers.match_byte_high && !bit) {
        angle = ask.Bearing(ask.Mine(), ask.SecondPlace());
      } else {
        const int awaited = ask.Awaited();
        if (uint32_t(awaited) <= 21) {
          const Point predicted = ask.Predicted(awaited, numbers.pace);
          angle = ask.BearingOf(ask.Spot(), predicted);
        } else {
          const Point from = ask.Spot(), to{from.x, 0.0f, 0.0f};
          angle = ask.BearingOf(from, to);
        }
      }
      Point at = ask.Mine();
      ask.Along(at, Wrapped(angle), numbers.short_m);
      order.aim = at;
    }
  }
  ask.BearingOf(ask.Mine(), order.aim);  // PES asks for it and uses nothing of it
}

// Where nothing above moved the point.
void AimByWay(Asks& ask, Order& order, const Numbers& numbers) {
  int way = order.way;
  if (ask.MatchWord(Match::kPlay) == 2 && ask.ManOnTheBall() != ask.Man()) {
    way = 0;
    order.way_set = 0;
  }
  if (way == 1) {
    order.way = 1;
    order.way_set = 1;
    order.aim = ask.Mine();
    ask.Along(order.aim, ask.Facing(), numbers.step_m);
    return;
  }
  if (way == 2) {
    order.way = 2;
    order.way_set = 1;
    if (ask.ManOnTheBall() == ask.Man()) {
      const float angle = ask.TurnOf2820();
      order.aim = ask.Mine();
      ask.Along2(order.aim, angle, numbers.long_m);
    } else {
      order.aim = ask.BallAhead(10);
      if (ask.ActionAnswers1E0(order.action)) order.action = 3;
    }
    return;
  }
  if (ask.BodyAction() == 51) {
    const int named = ask.NamedManOfTheOtherSide();
    if (uint32_t(named) <= 21) {
      const Point his = ask.PlaceOf(named);
      order.aim = ask.OwnTarget();
      ask.Along(order.aim, ask.BearingOf(order.aim, his), numbers.step_m);
      return;
    }
  }
  if (!(0.0f > order.aim.y)) return;  // the float at +0x18
  const Point step = ask.Step(numbers.piece / ask.FramesASecond());
  const Point me = ask.Mine();
  const float x = step.x * numbers.pieces + me.x, z = step.z * numbers.pieces + me.z;
  const Point ball = ask.BallAhead(6);
  float angle = 0.0f;
  if (ball.z != z || ball.x != x) {
    angle = ask.Atan(ball.x - x, ball.z - z);
    if (0.0f > angle) angle += 6.2831854820251465f;
    angle *= 57.2957763671875f;
  }
  order.aim = ask.Mine();
  ask.Along2(order.aim, angle, numbers.long_m);
}

}  // namespace

void Aim(Asks& ask, Order& order, const Numbers& numbers) {
  const bool done = AimByAction(ask, order, numbers);
  const int mode = ask.Mode();
  if (mode == 23) {
    order.aim = ask.Mine();
    ask.Along(order.aim, Wrapped(ask.Facing()), numbers.step_m);
    order.aim_too = order.aim;
    return;
  }
  if (mode == 24) return;
  if (mode == 11) {
    order.aim = ask.BallAhead(1);
    order.aim_too = ask.BallAhead(1);
    return;
  }
  if (done) return;

  const Point before = order.aim;
  if (ask.MatchWord(Match::kPlay) != 1) {
    const int waits = ask.MatchWord(Match::kWaits);
    if (waits == 4) AimForKind4(ask, order, numbers);
    else if (waits == 2) AimForKind2(ask, order, numbers);
  }
  if (!Same(before, order.aim) || ask.OffsetBytes5E4() != 0.0f) return;
  AimByWay(ask, order, numbers);
}

}  // namespace pes::aim_point
