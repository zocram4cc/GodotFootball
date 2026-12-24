#include "pes/match_frame.hpp"
#include <cmath>
#include <cstdio>
int main() { static pes::MatchFrame f; int c0 = -1, c1 = -1, h = -1, w = -1, men = -1; unsigned p = 99, still = 0, n = 0; float b[3] = {}; std::setvbuf(stdout, nullptr, _IOLBF, 0);
  while (std::fread(&f, sizeof f, 1, stdin) == 1) { ++n; int m = 0; for (int i = 0; i < 22; ++i) m += f.men[i].present && f.men[i].id;
    if (f.hud.cards[0] != c0 || f.hud.cards[1] != c1 || f.hud.period != p || f.hud.score[0] != h || f.hud.score[1] != w || (m != men && m >= 20)) std::printf("frame %u period %u clock %.0f: %d-%d, sent off %d %d, men %d\n", f.number, p = f.hud.period, f.hud.clock / 60, h = f.hud.score[0], w = f.hud.score[1], c0 = f.hud.cards[0], c1 = f.hud.cards[1], men = m);
    if (std::hypot(f.ball[0] - b[0], f.ball[1] - b[1], f.ball[2] - b[2]) < 1e-5f) ++still; else { if (still > 900) std::printf("frame %u: the ball had lain still for %u frames\n", f.number, still); still = 0; } b[0] = f.ball[0]; b[1] = f.ball[1]; b[2] = f.ball[2]; }
  std::printf("%u frames, last %u, ball still for the last %u\n", n, f.number, still); }
