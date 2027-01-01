// Between PES's match and list.hpp: 0x1421224C0, (the list) -> the list.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "list.hpp"

namespace {

enum { RAX = 0, RCX = 1 };

void EmptyTheList(PesState& s) {
  pes::empty_ten::Empty(pes::At<pes::empty_ten::List>(s.gpr[RCX]));
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE_ANSWERS(1421224C0, EmptyTheList, 8, {s.gpr[RCX], sizeof(pes::empty_ten::List)})
