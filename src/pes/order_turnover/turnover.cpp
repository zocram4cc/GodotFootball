#include "turnover.hpp"

namespace pes::order_turnover {
namespace {

void TakeIn(Asks& ask, const Numbers& numbers) {
  ask.TakeTheNewOne();
  const int kind = ask.Kind();
  if (kind == numbers.kind_by_angle) {
    float angle = ask.AngleOfKind(false);
    if (!(0.0f <= angle)) angle = angle + 360.0f;
    else if (angle >= 360.0f) angle = angle - 360.0f;
    ask.AimFromTheMan(angle, numbers.aim_m, false);
  } else if (kind == numbers.kind_by_angle_2) {
    ask.AimFromTheMan(ask.AngleOfKind(true), numbers.aim_m, true);
  }

  // Without a slot, or with its byte set, the mark is off.
  const bool clear = ask.HasASlot() && !ask.SlotByteSet();
  ask.MarkTheSlot(clear);
  if (!clear) return;
  if (!(0.0f > ask.SourceFloat898())) return;
  if (ask.BodyAction() == numbers.action_that_keeps_its_target && ask.ActionAnswers320()) ask.AimAtHisTarget();
}

}  // namespace

void Turn(Asks& ask, const Numbers& numbers) {
  ask.KeepTheOldOne();
  if (ask.SourceHasAnAction()) TakeIn(ask, numbers);
  ask.CarryTheRecords();
  ask.CarryTheLast(ask.ChooseTheLast());
  ask.Finish();
}

}  // namespace pes::order_turnover
