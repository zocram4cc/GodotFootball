// apps/pes_match_qsort.hpp against the order ucrtbase's own qsort leaves (run under Wine with PES's comparer, 0x140AA5FD0): where PES lists a line-up by
// position, two men of one position stand in that order.
#include <gtest/gtest.h>

#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "pes_match_qsort.hpp"

namespace {

// The places of `positions` (a digit a man) after the sort by position.
std::vector<int> Sorted(const std::string& positions) {
  std::vector<int> places(positions.size());
  std::iota(places.begin(), places.end(), 0);
  ucrt::Qsort(
      int64_t(places.size()), [&](int64_t a, int64_t b) { return positions[size_t(places[size_t(a)])] - positions[size_t(places[size_t(b)])]; },
      [&](int64_t a, int64_t b) { std::swap(places[size_t(a)], places[size_t(b)]); });
  return places;
}

TEST(PesMatchQsort, LeavesEqualsAsUcrtbaseDoes) {
  // an eleven, past the short stretches: men of one position change their order
  EXPECT_EQ(Sorted("02221133311"), (std::vector<int>{0, 9, 5, 4, 10, 2, 1, 3, 8, 7, 6}));
  // several partitions deep
  EXPECT_EQ(Sorted("0312031203120312031203120312031"),
            (std::vector<int>{0, 28, 12, 20, 4, 24, 8, 16, 26, 10, 18, 2, 22, 6, 14, 30, 23, 27, 11, 19, 3, 15, 7, 5, 25, 9, 17, 1, 29, 13, 21}));
}

}  // namespace
