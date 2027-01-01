// Two questions about a kind (INF of what): PES's sets of numbers.
#pragma once

namespace pes::small_records {

inline bool IsKind1Or18(int kind) { return kind == 1 || kind == 18; }
inline bool IsKindOfTheSet(int kind) { return (kind >= 2 && kind <= 13) || kind == 15 || kind == 20 || kind == 21; }

}  // namespace pes::small_records
