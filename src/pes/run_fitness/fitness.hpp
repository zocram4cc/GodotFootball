// Whether a man is one for a run of a kind (PES's table). No address of PES's here; `Man` answers PES's questions of him by their numbers.
#pragma once

namespace pes::run_fitness {

// PES's questions of a man (0x140A64030); what each asks is OPEN.
enum Question : int { kQ0 = 0, kQ1 = 1, kQ9 = 9, kQ10 = 10, kQ12 = 12, kQ15 = 15, kQ16 = 16 };
struct Numbers {
  float behind_by = -10;  // what the second look of a chance run is asked with (OPEN unit)
};
inline constexpr Numbers kPes;

// `kind` is what he would do, by PES's numbers (pes_names.hpp).
template <class Man>
bool IsOneFor(Man& he, int kind, const Numbers& n = kPes) {
  switch (kind) {
    case 29:  // second line
    case 31:  // counter
      return he.Answers(kQ9);
    case 30:  // chance
      return he.Answers(kQ0) || (he.Answers(kQ9) && !he.IsRuledOut(n.behind_by));
    case 32:  // line break
    case 47: return he.Answers(kQ0);
    case 33: return he.Answers(kQ1);  // diagonal
    case 39: return he.Answers(kQ16);
    case 40: return he.Answers(kQ15);
    case 48:
    case 52: return he.Answers(kQ12);
    case 58: return he.Answers(kQ10);
    default: return false;
  }
}

}  // namespace pes::run_fitness
