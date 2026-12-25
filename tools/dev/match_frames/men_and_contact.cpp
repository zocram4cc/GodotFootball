// contact < FRAMES: when a man's hips leave his place, how near is the next man? Against how near men are at any time.
#include "pes/match_frame.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
constexpr float kOff_m = 0.5f, kBack_m = 0.2f, kTouch_m = 1.2f; constexpr int kLook = 30;  // frames before he left
int main(int c, char**) {
  static pes::MatchFrame f; static bool off[pes::kMatchPlayers]; static unsigned since[pes::kMatchPlayers], ids[pes::kMatchPlayers]; static float seen[pes::kMatchPlayers][kLook], most[pes::kMatchPlayers], start[pes::kMatchPlayers];
  unsigned time_in[5] = {}, left_in[5] = {}; unsigned n = 0, left = 0, near = 0, away = 0, close = 0, all = 0; for (auto& s : seen) std::fill(s, s + kLook, 99.f);
  while (std::fread(&f, sizeof f, 1, stdin) == 1) {
    if (f.magic != pes::kMatchFrameMagic) return std::puts("another build"), 1;
    ++n; if (!(f.hud.period & 1) || !f.hud.radar_shown || f.hud.period > 7) { std::fill(off, off + pes::kMatchPlayers, false); continue; }
    for (int i = 0; i < pes::kMatchPlayers; ++i) {
      const auto& m = f.men[i]; if (!m.present) continue; float d = 99;
      for (int k = 0; k < pes::kMatchPlayers; ++k) if (k != i && f.men[k].present) d = std::min(d, std::hypot(m.position[0] - f.men[k].position[0], m.position[2] - f.men[k].position[2]));
      seen[i][n % kLook] = d; const float nearest = *std::min_element(seen[i], seen[i] + kLook); ++all; close += nearest < kTouch_m; const int b = nearest < 0.8f ? 0 : nearest < 1.2f ? 1 : nearest < 2 ? 2 : nearest < 4 ? 3 : 4; ++time_in[b];
      const float o = std::hypot(m.joint[0][0], m.joint[0][2]); away += o > kOff_m;
      if (!off[i] && o > kOff_m) { off[i] = true; ++left; near += nearest < kTouch_m; since[i] = f.number; ids[i] = m.id; most[i] = o; start[i] = nearest; ++left_in[b]; }
      if (off[i]) { most[i] = std::max(most[i], o); if (o < kBack_m) { off[i] = false; if (c > 1) std::printf("man %u frames %u-%u, up to %.1f m off, next man %.2f m\n", ids[i], since[i], f.number, most[i], start[i]); } }
    }
  }
  const char* names[] = {"under 0.8", "0.8 to 1.2", "1.2 to 2", "2 to 4", "over 4"};
  for (int b = 0; b < 5; ++b) std::printf("next man %s m: left %u times, %.2f times a minute of a man's time\n", names[b], left_in[b], left_in[b] / std::max(time_in[b] / 3600.f, 0.01f));
  std::printf("%u frames; men left their place %u times, %u of them (%.0f %%) within half a second of another man closer than %.1f m; men are that close %.0f %% of all time; off their place %.1f %% of all time\n", n, left, near, left ? 100.f * near / left : 0, kTouch_m, 100.f * close / std::max(all, 1u), 100.f * away / std::max(all, 1u));
}
