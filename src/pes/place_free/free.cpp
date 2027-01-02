// See free.hpp.
#include "free.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::place_free {

bool IsFree(Match& match, uint32_t man, int side, int64_t named, int64_t kept, const Vec3& mine, const Vec3& place) {
  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = uint32_t(side * 11 + k);
    if (mate > 21 || !match.OnPitch(mate) || mate == man || int64_t(mate) == named || int64_t(mate) == kept) continue;
    if (!match.MayGo(k)) continue;
    const RunPart part = match.Part(k);
    if (uint32_t(part.to - part.from) > match.TicksPerSecond() * kPartSeconds) continue;
    const Vec3 his = match.Position(mate);
    if (std::fabs(mine.z - his.z) > kSameLine_m) continue;
    const float dx = place.x - his.x, dz = place.z - his.z;
    if (dz * dz + dx * dx <= kTakenWithin2) return false;
  }
  return true;
}

}  // namespace pes::place_free
