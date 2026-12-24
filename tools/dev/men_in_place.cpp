// men_in_place < FRAMES: does every man of the match stand where PES has him? Reads the frames pes_match sends. In PES the hips are over the man's
// place to the centimetre (capture seq28042); a ragdoll whose bodies stay behind drags them metres away while the match goes on moving him.
// Says for each stretch who, when and how far, and leaves with 1 if there is one.
//   g++ -O2 -std=c++20 -Isrc tools/dev/men_in_place.cpp -o men_in_place
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "pes/match_frame.hpp"

namespace {
constexpr int kHips = 8, kPlayers = 22;
constexpr float kAway_m = 0.5f;  // more than a stumble moves the hips off the place; the fault reached 18.7 m
constexpr unsigned kFrames = 3;  // in a row: one frame can be a change of scene

struct Stretch {
  unsigned id = 0, from = 0, frames = 0;
  float most_m = 0, ball_m = INFINITY;
};
}  // namespace

int main() {
  static pes::MatchFrame frame;
  Stretch away[kPlayers];
  unsigned frames = 0, found = 0;
  const auto end = [&](int place) {
    Stretch& s = away[place];
    if (s.frames >= kFrames) {
      ++found;
      std::printf("place %2d id %u frames %u-%u: hips up to %.1f m from his place, ball %.1f m\n", place, s.id, s.from, s.from + s.frames - 1, s.most_m, s.ball_m);
    }
    s = {};
  };
  while (std::fread(&frame, sizeof frame, 1, stdin) == 1) {
    if (frame.magic != pes::kMatchFrameMagic) return std::fprintf(stderr, "another build's frames\n"), 2;
    ++frames;
    for (int i = 0; i < kPlayers; ++i) {
      const pes::MatchMan& man = frame.men[i];
      const float off_m = std::hypot(man.joint[kHips][0], man.joint[kHips][2]);
      if (away[i].id != man.id || !man.present || off_m <= kAway_m) end(i);
      if (!man.present || off_m <= kAway_m) continue;
      if (!away[i].frames) away[i].id = man.id, away[i].from = frame.number;
      ++away[i].frames;
      away[i].most_m = std::max(away[i].most_m, off_m);
      away[i].ball_m = std::min(away[i].ball_m, std::hypot(man.position[0] - frame.ball[0], man.position[2] - frame.ball[2]));
    }
  }
  for (int i = 0; i < kPlayers; ++i) end(i);
  std::printf("%u frames, %u stretches\n", frames, found);
  return !frames ? 2 : found != 0;
}
