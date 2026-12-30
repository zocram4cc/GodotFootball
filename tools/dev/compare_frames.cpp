// compare_frames.cpp: two recordings of pes_match (stdout, pes::MatchFrame after pes::MatchFrame), field by field: for each part of the frame the first
// frame that differs and how many do. The time a frame took and the commit are left out: they differ between two runs of one match.
// FIRST-LAST leaves out B's frames of those numbers, as a replay opened in B's match has them, and "replays" every frame of both in which PES shows a
// replay (its owner's state 0x11), whose length is not the match's. With either the numbers differ, and are left out too.
//
//   g++ -std=c++20 -O2 -Isrc tools/dev/compare_frames.cpp -o compare_frames && ./compare_frames A.bin B.bin [replays] [FIRST-LAST ...]
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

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
  std::FILE* a = argc >= 3 ? std::fopen(argv[1], "rb") : nullptr;
  std::FILE* b = argc >= 3 ? std::fopen(argv[2], "rb") : nullptr;
  std::vector<std::pair<unsigned, unsigned>> gaps;
  bool replays_left_out = false;
  for (int i = 3; i < argc; ++i)
    if (unsigned first, last; std::sscanf(argv[i], "%u-%u", &first, &last) == 2) gaps.emplace_back(first, last);
    else if (!std::strcmp(argv[i], "replays")) replays_left_out = true;
    else a = nullptr;
  if (!a || !b) return std::fprintf(stderr, "usage: compare_frames A B [replays] [FIRST-LAST ...]\n"), 2;
  const auto left_out = [&](const MatchFrame& f, bool of_b) {
    if (replays_left_out && f.debug.owner_state == pes::kOwnerReplays) return true;
    for (const auto& [first, last] : gaps)
      if (of_b && f.number >= first && f.number <= last) return true;
    return false;
  };
  // the stream's next frame that counts
  const auto next = [&](std::FILE* from, MatchFrame& f) {
    while (std::fread(&f, sizeof f, 1, from) == 1)
      if (!left_out(f, from == b)) return true;
    return false;
  };
  Part parts[] = {PART(magic),   PART(number),        PART(ball),     PART(ball_shown), PART(men),     PART(hud),     PART(people),
                  PART(camera),  PART(hands),         PART(popups),   PART(coach),      PART(report),  PART(objects), PART(moved),
                  PART(debug),   PART(stadium),       PART(at_break), PART(over),       PART(ball_id), PART(ball_rotation),
                  PART(nets),    PART(cuts),          PART(cues),     PART(referee_props),            PART(screens)};
  auto x = std::make_unique<MatchFrame>(), y = std::make_unique<MatchFrame>();
  long frames = 0, differing = 0;
  while (next(a, *x) && next(b, *y)) {
    for (MatchFrame* f : {x.get(), y.get()}) f->debug.frame_ms = 0, std::memset(f->debug.commit, 0, sizeof f->debug.commit);
    if (!gaps.empty() || replays_left_out) x->number = y->number = 0;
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
