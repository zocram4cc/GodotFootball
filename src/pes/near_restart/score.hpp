// `0x140621550`: how much a man counts for being near the spot of one kind of restart deep in his half. PES's own values, metres.
#pragma once

namespace pes::near_restart {

struct Numbers {
  int restart = 2;                        // OPEN which
  float full_from_box = 2, none_from_box = 13;  // along our attack, the spot against minus the box line
  float near = 12, far = 16;              // from the spot: full within, nothing beyond
  float most = 100;
};

inline constexpr Numbers kPes{};

// 1 deep in our half, falling to 0; `forward` is the spot along our attack.
inline float ByDepth(float forward, float box_line) {
  const float none = kPes.none_from_box - box_line, full = kPes.full_from_box - box_line;
  if (!(full < forward)) return 1.0f;
  return forward < none ? (forward - none) / (full - none) : 0.0f;
}

inline float ByDistance(float metres) {
  if (kPes.near >= metres) return 1.0f;
  return metres < kPes.far ? (metres - kPes.far) * -0.25f : 0.0f;
}

}  // namespace pes::near_restart
