#pragma once

namespace pes::spread_place {

struct Numbers {
  float parts = 20.f;       // the table's first number is cut into so many parts
  float half = 0.5f;        // and centred
  float further = 2.5f;     // added to the table's second number
};

}  // namespace pes::spread_place
