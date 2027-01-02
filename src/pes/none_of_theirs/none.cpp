#include "none.hpp"

namespace pes::none_of_theirs {

bool FindsNone(Search& search, const Numbers& numbers) {
  List list{numbers.nobody, 0, {}};
  for (Found& entry : list.entries) entry = {numbers.nobody, 0.0f};
  search.Fill(list);
  return list.count == 0;
}

}  // namespace pes::none_of_theirs
