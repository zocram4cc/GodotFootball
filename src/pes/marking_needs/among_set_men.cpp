#include "among_set_men.hpp"

namespace pes::marking_needs {

bool AmongTheSetMen(SetMenQuestions& q, const Numbers& n, bool marked_before) {
  if (q.NotThisRestart()) return false;
  q.ReadHim();
  if (q.HisOn() > (marked_before ? n.depth_past_marked_m : n.depth_past_m) + q.SecondDepth()) return false;

  float least = 100000.0f, most = -100000.0f;  // of the set men's places across the pitch
  uint8_t count = 0;
  for (uint32_t place = 0; place < 11; ++place) {
    if (!q.IsSetMan(place)) continue;
    const float z = q.PlaceZ(place);
    ++count;
    most = z > most ? z : most;
    least = z < least ? z : least;
  }
  if (count <= 1) return false;
  const float past = marked_before ? n.width_past_marked_m : n.width_past_m;
  if (q.HisZ() > past + most) return false;
  return !(least - past > q.HisZ());
}

}  // namespace pes::marking_needs
