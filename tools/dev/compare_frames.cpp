// compare_frames.cpp: two recordings of pes_match (stdout, pes::MatchFrame after pes::MatchFrame), field by field: for each part of the frame the first
// frame that differs and how many do. The time a frame took and the commit are left out: they differ between two runs of one match.
//
//   g++ -std=c++20 -O2 -Isrc tools/dev/compare_frames.cpp -o compare_frames && ./compare_frames A.bin B.bin
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <memory>

#include "pes/match_frame.hpp"

using pes::MatchFrame;

struct Part {
  const char* name;
  size_t at, size;
  long first = -1, count = 0;
  size_t byte = 0;
};

#define PART(field) {#field, offsetof(MatchFrame, field), sizeof(MatchFrame::field)}

int main(int argc, char** argv) {
  std::FILE* a = argc == 3 ? std::fopen(argv[1], "rb") : nullptr;
  std::FILE* b = argc == 3 ? std::fopen(argv[2], "rb") : nullptr;
  if (!a || !b) return std::fprintf(stderr, "usage: compare_frames A B\n"), 2;
  Part parts[] = {PART(magic), PART(number), PART(ball), PART(men), PART(hud), PART(people), PART(camera), PART(sound), PART(hands), PART(popups),
                  PART(coach), PART(objects), PART(debug), PART(stadium), PART(ball_rotation)};
  auto x = std::make_unique<MatchFrame>(), y = std::make_unique<MatchFrame>();
  long frames = 0, differing = 0;
  while (std::fread(x.get(), sizeof *x, 1, a) == 1 && std::fread(y.get(), sizeof *y, 1, b) == 1) {
    for (MatchFrame* f : {x.get(), y.get()}) f->debug.frame_ms = 0, std::memset(f->debug.commit, 0, sizeof f->debug.commit);
    bool differs = false;
    for (Part& p : parts) {
      const char *u = reinterpret_cast<const char*>(x.get()) + p.at, *v = reinterpret_cast<const char*>(y.get()) + p.at;
      if (!std::memcmp(u, v, p.size)) continue;
      if (p.first < 0) {
        p.first = frames;
        while (u[p.byte] == v[p.byte]) ++p.byte;
      }
      ++p.count, differs = true;
    }
    differing += differs, ++frames;
  }
  std::printf("%ld frames compared, %ld differ; the last: number %u and %u, clock %.2f and %.2f, ball %.4f m apart\n", frames, differing, x->number, y->number,
              x->hud.clock, y->hud.clock, std::hypot(x->ball[0] - y->ball[0], x->ball[1] - y->ball[1], x->ball[2] - y->ball[2]));
  for (const Part& p : parts)
    if (p.count) std::printf("%-14s %ld frames, first %ld, at its byte %zu of %zu\n", p.name, p.count, p.first, p.byte, p.size);
  return differing != 0;
}
