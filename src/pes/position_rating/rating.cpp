#include "rating.hpp"

namespace pes::position_rating {

namespace {

enum Line { kKeeper, kDefence, kMidfield, kAttack, kNone };
constexpr uint32_t kFirst[] = {0, 1, 4, 9}, kEnd[] = {1, 4, 9, 13};

Line LineOf(uint32_t position) { return position < 1 ? kKeeper : position < 4 ? kDefence : position < 9 ? kMidfield : kAttack; }

// The first position he has it at, from the keeper's up: its line.
template <typename Test>
Line FirstLine(Test test) {
  for (int line = kKeeper; line < kNone; ++line)
    for (uint32_t k = kFirst[line]; k < kEnd[line]; ++k)
      if (test(k)) return Line(line);
  return kNone;
}

// What the full rating's line is worth, by the line asked about; -1: nothing is written.
constexpr int kFullWorth[4][4] = {{4, 3, 2, 1}, {0, 3, 2, 1}, {0, 1, 2, 1}, {0, 1, 2, 3}};

}  // namespace

namespace {

void RateLines(Match& m, uint32_t position, const Answer& out) {
  const Line asked = LineOf(position);
  const auto full = [&](uint32_t k) { return m.FullAt(k); };
  const auto part = [&](uint32_t k) { return m.PartAt(k); };
  const Line at_home = FirstLine(full);
  if (at_home != kNone) out.full_line = uint8_t(kFullWorth[asked][at_home]);

  // The part rating: which positions PES asks, and in which order, is its own for each line asked about.
  const auto any = [&](uint32_t first, uint32_t last) {
    for (uint32_t k = first; k <= last; ++k)
      if (part(k)) return true;
    return false;
  };
  switch (asked) {
    case kKeeper:
      if (part(0)) {
        out.part_line = 3;
        break;
      }
      [[fallthrough]];  // a keeper who is none goes on as a defender is asked
    case kDefence:
      if (any(1, 3)) out.part_line = 2;
      else if (any(4, 6)) out.part_line = 1;
      else out.part_line = uint8_t(part(7));  // PES writes the last answer itself
      break;
    case kMidfield:
      if (any(4, 8)) out.part_line = 2;
      else if (any(9, 12)) out.part_line = 1;
      break;
    default:
      if (any(9, 12)) out.part_line = 2;
      else if (any(5, 7)) out.part_line = 1;
      else out.part_line = uint8_t(part(8));
      break;
  }
}

}  // namespace

void Rate(Match& m, uint32_t position, const Answer& out) {
  if (position < kPositions) RateLines(m, position, out);
  out.late = 0;
  if (m.Flag26()) out.late = uint32_t(m.MatchKind1168() - 3) <= 4 ? 1 : out.late;
}

}  // namespace pes::position_rating
