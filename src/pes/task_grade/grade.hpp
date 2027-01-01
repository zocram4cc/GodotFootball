// A man's grade for a kind of task, held down while he is already noted for it (PES's rule). No address of PES's here.
#pragma once

namespace pes::task_grade {

inline constexpr int kHeldGrade = 2;

// PES's grade (0x140A40050); above 2 it is 2 while the team notes the same kind for him and the kind's flag is up.
template <class Man>
int GradeFor(Man& he, int kind) {
  const int grade = he.PlainGrade();
  if (grade <= kHeldGrade || he.NotedKind() != kind) return grade;
  if (kind == 1 && he.FlagOfKind1()) return kHeldGrade;
  if (kind == 0x22 && he.FlagOfKind34()) return kHeldGrade;
  return grade;
}

}  // namespace pes::task_grade
