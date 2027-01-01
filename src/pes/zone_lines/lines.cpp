#include "lines.hpp"

#include <cmath>

namespace pes::zone_lines {

void ZoneLines(Match& m, Lines& out, const Numbers& n) {
  for (int zone = 0; zone < kZones; ++zone) {
    out.first[zone] = m.TableFirst(zone);
    out.second[zone] = m.TableSecond(zone);
  }
  const float line0 = m.Line(0);
  m.Line(1);
  if (!m.InPlay() || m.TeamHolds()) return;

  const float f = m.Forward();
  float line = f * (m.IsPushed() ? n.pushed : n.plain) + line0;
  const float point = m.PointUp(), behind = f * n.behind;
  if (!m.IsBeyond(line, point - behind)) line = point - behind;
  const float held = m.TableSecond(0);
  if (f * line > n.least_depth) line = f * n.least_depth;
  if (m.IsBeyond(line, f * held)) return;

  const float depth = f * line, moved = std::fabs(depth - held);
  out.second[0] = depth;
  out.first[0] = m.TableFirst(0) + moved;
  out.second[1] = m.TableSecond(1) + moved;
  out.first[1] = m.TableFirst(1) + moved;
  out.first[2] = m.TableFirst(2) + moved;
  out.second[2] = m.TableSecond(2) + moved;
}

}  // namespace pes::zone_lines
