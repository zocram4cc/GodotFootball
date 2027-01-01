// The asker's search for a man, by the kind of asking. True: the asker himself is answered, as a player of his side.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::mate_by_kind {

template <typename He>
bool Finds(He& he, Search search) {
  switch (search) {
    case kFirst: return he.Search1();
    case kSecond: return he.Search2();
    case kThird: return he.Search3();
    case kFirstOrSecond:
      // A flag of the asker's chooses which goes first.
      if (!he.FirstGoesFirst()) return he.Search2() || he.Search1();
      return he.Search1() || he.Search2();
    default: return false;
  }
}

template <typename He>
bool AskForAMan(He& he) {
  if (he.IsShut()) return false;
  if (he.Man() == kNobody) return false;
  if (he.Flag() - kFlagFrom > kFlagSpan) return false;
  const int32_t kind = he.Kind();
  if (uint32_t(kind) >= uint32_t(kKinds)) return false;
  if (!Finds(he, kSearchOfKind[kind])) return false;
  he.Answer();
  return true;
}

}  // namespace pes::mate_by_kind
