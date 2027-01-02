// 0x140A6DE20 is (height in cm, rating, part) -> metres.
#include "../pes_replace.hpp"
#include "reach.hpp"

namespace {

enum { R8 = 8 };

void Run(PesState& s) {
  const float height = s.x_f32(0), rating = s.x_f32(1);
  const int32_t part = int32_t(s.gpr[R8]);
  s.set_x_f32(0, pes::head_reach::Reach(height, rating, part));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A6DE20, Run)
