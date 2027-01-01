// The turn of a man's order (0x1409F4DB0): what was being built becomes what he did before, the new one is taken over from the source, and the
// records that go with it are brought along.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::order_turnover {

class Asks {
 public:
  virtual void KeepTheOldOne() = 0;   // the current block over the previous one, then 0x1409323D0 on the source
  virtual bool SourceHasAnAction() = 0;  // source +0x14
  virtual void TakeTheNewOne() = 0;   // source +0x10 into the current block
  virtual int Kind() = 0;             // current block +4
  virtual float AngleOfKind(bool second) = 0;  // +0xE48, or +0x10C0
  virtual void AimFromTheMan(float angle, float metres, bool second) = 0;
  virtual bool HasASlot() = 0;        // one of the 24 slots of [main +0x180] names the man
  virtual bool SlotByteSet() = 0;     // that slot's byte +0xD
  virtual void MarkTheSlot(bool clear) = 0;  // source +0x890
  virtual float SourceFloat898() = 0;
  virtual int BodyAction() = 0;
  virtual bool ActionAnswers320() = 0;
  virtual void AimAtHisTarget() = 0;  // 0x140A76240 into source +0x894
  virtual void CarryTheRecords() = 0;
  virtual bool ChooseTheLast() = 0;   // 0x140A06DD0, with the copies around it
  virtual void CarryTheLast(bool choose) = 0;
  virtual void Finish() = 0;          // 0x1409322D0
};

void Turn(Asks& ask, const Numbers& numbers);

}  // namespace pes::order_turnover
