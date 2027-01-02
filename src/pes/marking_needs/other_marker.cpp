#include "other_marker.hpp"

namespace pes::marking_needs {

namespace {

constexpr uint32_t kTeam = 11, kMen = 22;

// A man's place in his own team; 0 for a number that is no man.
uint32_t Place(uint32_t number) { return number < kMen ? number % kTeam : 0; }

// What a verdict not yet reached comes to.
bool Judged(Questions& q, uint32_t other) {
  if (!q.HeIsAThreat() && q.MayTakeFrom(other)) return true;
  if (q.HeIsAThreat()) return false;  // asked again, as PES does
  return q.Swap(other);
}

}  // namespace

uint32_t OtherMarker(Questions& q, const Numbers& n, uint32_t man, uint32_t his, bool ask_zone) {
  if (q.HeIsWideOutlet()) return kNobody;
  const float mans = q.SquaredFromManToHim();
  const uint32_t his_place = Place(his), man_place = Place(man);
  const bool exclusions = q.ExcludedAreRead();

  for (int rank = 0; rank < int(kTeam); ++rank) {
    const Near near = q.Nearest(rank);
    const uint32_t other = near.man;
    if (other >= kMen) continue;
    const uint32_t other_place = other % kTeam;
    if (near.squared_m2 - mans > n.farther_squared_m2) break;
    if (other == man || !q.OnThePitch(other)) continue;

    const int32_t task = q.TaskOf(other_place);
    if (task == n.free_task_a || task == n.free_task_b || q.TaskLetsHimMark(task, other)) {
      if (!q.MayBeGiven(other_place)) continue;
      if (exclusions && q.Excluded(other_place)) continue;
      // Without the zone question, or with it answered yes, the verdicts below decide; answered no, he is refused.
      if (ask_zone && !q.ZoneAllows(other)) {
        q.Judge(man_place, his_place, other_place, false);
        continue;
      }
    } else {
      q.Judge(man_place, his_place, other_place, false);
      continue;
    }

    if (q.Verdict(man_place, his_place, other_place) != 0xFF) {
      if (q.Verdict(man_place, his_place, other_place) != 0) return other;
      continue;
    }
    // A back man down at the back line does not hand his opponent to a man from farther up.
    const bool kept = !q.OfTheBackLine(other_place) && q.OfTheBackLine(man_place) && q.HeIsDownAtTheBackLine(other);
    const bool may = !kept && Judged(q, other);
    q.Judge(man_place, his_place, other_place, may);
    if (may) return other;
  }
  return kNobody;
}

}  // namespace pes::marking_needs
