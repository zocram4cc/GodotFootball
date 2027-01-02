// The brain's thought of a kind: where it is, or nowhere for a number that is no kind.
#pragma once
#include "numbers.hpp"

namespace pes::thought_of_kind {

inline uint64_t ThoughtOfKind(uint64_t brain, uint32_t kind) { return kind < kKinds ? brain + kThoughtAt[kind] : 0; }

}  // namespace pes::thought_of_kind
