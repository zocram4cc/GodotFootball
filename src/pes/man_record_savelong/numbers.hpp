// Every number of 0x140927470.
#pragma once

namespace pes::man_record {

struct Numbers {
  int places = 24;                 // of the table at main + 0x180, 0x74 bytes each
  int kind_with_3 = 3, kind_with_4 = 4, kind_with_7 = 7, kind_with_9 = 9, kind_with_10 = 10;  // record kinds that name a man
  int live_mode = 2, other_live_mode = 3;  // the word at the clock's +0x11D4
  int first_code = 10, codes = 82;         // the record codes PES's switch covers
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::man_record
