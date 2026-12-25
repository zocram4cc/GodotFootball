#include "pes/match_frame.hpp"
#include <cstdio>
int main() { static pes::MatchFrame f; int h = -1, w = -1; unsigned p = 99, n = 0; std::setvbuf(stdout, nullptr, _IOLBF, 0);
  while (std::fread(&f, sizeof f, 1, stdin) == 1) { ++n; if (int(f.hud.score[0]) != h || int(f.hud.score[1]) != w || f.hud.period != p) { h = f.hud.score[0], w = f.hud.score[1], p = f.hud.period; std::printf("frame %u period %u clock %.0f: %d-%d\n", f.number, p, f.hud.clock / 60, h, w); } }
  std::printf("%u frames, last %u\n", n, f.number); }
