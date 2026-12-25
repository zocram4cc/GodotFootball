// jumps < FRAMES: a man's pose that jumps from one frame to the next, against the movement just before and after; and poses that go back.
#include "pes/match_frame.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
constexpr float kJump_deg = 25, kTimesTheRest = 4, kNear_m = 3;
float Turn(const float* a, const float* b) { float d = 0; for (int k = 0; k < 4; ++k) d += a[k] * b[k]; return 2 * 57.29578f * std::acos(std::min(1.0f, std::fabs(d))); }
struct Step { float most = 0; int joint = 0; };
Step Between(const pes::MatchMan& a, const pes::MatchMan& b) { Step s; for (int j = 0; j < pes::kMatchJoints; ++j) if (float t = Turn(a.rotation[j], b.rotation[j]); t > s.most) s = {t, j}; return s; }
int main() {
  static pes::MatchFrame f; static pes::MatchMan p1[pes::kMatchMen], p2[pes::kMatchMen]; static Step s1[pes::kMatchMen], s2[pes::kMatchMen];
  unsigned n = 0, jumps = 0, back = 0, near = 0; float ball[3] = {};
  while (std::fread(&f, sizeof f, 1, stdin) == 1) {
    if (f.magic != pes::kMatchFrameMagic) return 1;
    for (int i = 0; i < pes::kMatchMen; ++i) {
      const auto& m = f.men[i]; const bool same = n > 2 && m.present && p1[i].present && p2[i].present && m.id == p1[i].id && m.id == p2[i].id;
      const Step s = same ? Between(p1[i], m) : Step{};
      if (same && s1[i].most > kJump_deg && s1[i].most > kTimesTheRest * std::max(s.most, s2[i].most)) {  // the step before this one stands out
        ++jumps; const float d = std::hypot(m.position[0] - f.ball[0], m.position[2] - f.ball[2]); near += d < kNear_m;
        const bool returns = Between(p2[i], m).most < s1[i].most / 3; back += returns;
        std::printf("JUMP place %2d id %u frame %u joint %d %.0f deg (before %.1f, after %.1f) ball %.1f m%s\n", i, m.id, f.number - 1, s1[i].joint, s1[i].most, s2[i].most, s.most, d, returns ? " AND BACK" : "");
      }
      s2[i] = s1[i]; s1[i] = s; p2[i] = p1[i]; p1[i] = m;
    }
    ++n;
  }
  std::printf("%u frames, %u jumps, %u near the ball, %u there and back\n", n, jumps, near, back);
}
