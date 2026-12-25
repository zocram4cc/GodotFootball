// What PES puts right for single clips: a header while falling always goes too high, a heel backwards never.
#include <algorithm>
#include <iterator>

#include "error.hpp"

namespace pes::kick_error {
namespace {

using kick::Direction;
constexpr const Numbers::ByClip& n = kPes.by_clip;

bool Among(const auto& clips, int clip) { return std::find(std::begin(clips), std::end(clips), clip) != std::end(clips); }

float HeaderGoesHigh(const Kick& kick, float share) {
  constexpr int kWithTheShoulder = 22;
  if (Among(n.always_high_headers, kick.clip)) return 1;
  if (Among(n.often_high_headers, kick.clip)) return (share + 1) * n.often_high;
  if (kick::IsBackwardKind(kick.chosen.kind) || kick.chosen.kind == kWithTheShoulder) return 1;
  const float hampered = Hampered(kick);
  const float kept = Fall(hampered * hampered, n.hampered) * n.high_when_hampered + n.high_when_hampered;
  return kept * share + (1 - kept);
}

float FootGoesHigh(const Kick& kick, float share) {
  if (kick.part == kick::Part::kOverhead || kick.part == kick::Part::kHighVolley)
    share = kick.clears_acrobatically ? 1 : kick.strikes_acrobatically ? n.high_acrobat : n.high_in_the_air;
  if (Among(n.always_high, kick.clip)) return 1;
  if (Among(n.always_low, kick.clip)) return 0;
  if (Among(n.sliding, kick.clip)) return share * n.sliding_part + n.sliding_least;
  if (kick.clip == n.volley_across) return share * n.volley_part + n.volley_least;
  return share;
}

float FootGoesAside(const Kick& kick, float share) {
  if (kick.clip == n.inside_volley_backwards) return kick.with_left ? 1 : -1;
  if (Among(n.inside_across, kick.clip) && kick.direction_chosen == Direction::kPlus135) return kick.with_left ? 1 : 0;
  return share;
}

}  // namespace

void PutRightByClip(const Kick& kick, Errors& errors) {
  if (!kick.is_open_play) {
    errors.speed.most = errors.speed.most * n.not_a_kick_speed;
    errors.speed.plus_share = 0.5f;
  } else if (!kick.is_header_in_clip) {
    errors.elevation.plus_share = FootGoesHigh(kick, errors.elevation.plus_share);
    errors.bearing.plus_share = FootGoesAside(kick, errors.bearing.plus_share);
  } else if (kick::IsVeryLateKick(kick.chosen.kind)) {
    errors.bearing.most = errors.bearing.most * n.late_header_bearing;
    errors.elevation.most = errors.elevation.most * n.late_header_rest;
    errors.speed.most = errors.speed.most * n.late_header_rest;
  } else {
    errors.elevation.plus_share = HeaderGoesHigh(kick, errors.elevation.plus_share);
  }
  if (kick.is_manual) errors.bearing.most = 0;  // where a user aims by hand, it goes
}

}  // namespace pes::kick_error
