// The emptying where PES asks it: (the table). It asks nothing of PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "clear.hpp"

namespace {

using namespace pes::man_plans_clear;
enum { RCX = 1 };

void ClearPlans(PesState& s) { Clear(*reinterpret_cast<Table*>(s.gpr[RCX]), Numbers{}); }

}  // namespace

PES_REPLACE(142118E00, ClearPlans, {s.gpr[RCX], sizeof(Table)})
