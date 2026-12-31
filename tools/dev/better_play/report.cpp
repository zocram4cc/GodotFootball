// report < frames: PES's own record of a match, at its end: the sides' counts, and of every man his 19 figures, abilities and skills. A line each, tabs.
#include <cstdio>
#include <memory>

#include "pes/match_frame.hpp"

using namespace pes;

int main() {
  const auto frame = std::make_unique<MatchFrame>();
  const auto best = std::make_unique<MatchReport>();
  const auto coach = std::make_unique<MatchCoach[]>(2);
  unsigned period = 0, score[2] = {}, frames = 0, level[2] = {};
  while (std::fread(frame.get(), sizeof(MatchFrame), 1, stdin) == 1) {
    ++frames;
    if (frame->magic != kMatchFrameMagic) return std::fprintf(stderr, "report: built for another frame\n"), 1;
    if (frame->hud.period) period = frame->hud.period, score[0] = frame->hud.score[0], score[1] = frame->hud.score[1];
    if (frame->hud.period == 1) level[0] = frame->hud.attack_level[0], level[1] = frame->hud.attack_level[1];
    if (frame->report.men[0]) *best = frame->report;
    for (int side = 0; side < 2; ++side)
      if (frame->coach[side].men) coach[side] = frame->coach[side];
  }
  std::printf("match\t%u\t%u\t%u\t%u", frames, period, score[0], score[1]);
  for (int side = 0; side < 2; ++side) {
    std::printf("\t%d", best->possession[side]);
    for (const uint16_t count : best->count[side]) std::printf("\t%d", count);
  }
  std::printf("\n");
  for (int e = 0; e < best->events; ++e) {
    const MatchEvent& event = best->event[e];
    std::printf("event\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n", int(event.kind), event.side, event.minute, event.added, event.own_goal, event.red, event.name, event.other);
  }
  for (int side = 0; side < 2; ++side) {
    for (int m = 0; m < best->men[side]; ++m) {
      const ManRecord& man = best->man[side][m];
      std::printf("record\t%d\t%d\t%d\t%d\t%d\t%.2f\t%.0f\t%.2f", side, man.shirt, man.position, man.man_of_the_match, man.minutes, man.rating, man.dribbled_m, man.speed_kmh);
      for (int row = 0; row < kRecordRows; ++row) std::printf("\t%d\t%d", man.value[row], man.of[row]);
      std::printf("\t%s\n", man.name);
    }
    std::printf("tactics\t%d", side);
    for (const uint8_t slider : coach[side].slider) std::printf("\t%d", slider);
    for (const uint8_t style : coach[side].style) std::printf("\t%d", style);
    for (int k = 0; k < kInstructions; ++k) std::printf("\t%d", coach[side].instruction_on[k] ? coach[side].instruction[k] : 0);
    std::printf("\t%d\n", level[side]);
    for (int m = 0; m < coach[side].men; ++m) {
      const CoachMan& man = coach[side].man[m];
      std::printf("squad\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%llu", side, man.id, man.shirt, man.position, man.own_position, man.condition, man.details.playing_style,
                  static_cast<unsigned long long>(man.details.skills));
      for (const uint8_t ability : man.details.ability) std::printf("\t%d", ability);
      std::printf("\t%s\n", man.name);
    }
  }
}
