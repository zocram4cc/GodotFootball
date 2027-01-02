// PES 0x14062FF60 (asked by 0x14062D9A0 in covering; INF: is this man's cover still wanted). For a record of kind 1 the side's per-man
// count can end it; else the analysis' line of his side against its spot decides, or the record's own flag.
#pragma once

#include "numbers.hpp"

namespace pes::cover_still_due {

// x are measured along the side's way.
template <class Record>
bool IsDue(const Record& record, int ask) {
  if (kNumbers.own_end_margin - record.FieldDeep() > record.Direction() * record.X()) return false;
  if (record.Kind() == kNumbers.record_kind_1) {
    const int count = record.MansCount();
    if (count == 0 && ask == kNumbers.ask_0) return false;
    if (record.SidesCount() - 1 == count && ask == kNumbers.ask_1) return false;
  }
  if (!(record.Line() > record.Spot())) return true;
  return record.Flag();
}

}  // namespace pes::cover_still_due
