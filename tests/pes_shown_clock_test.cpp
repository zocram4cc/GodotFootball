#include <gtest/gtest.h>

#include "pes/shown_clock.hpp"

namespace {

pes::MatchHud Hud(uint32_t period, float clock_s) {
  pes::MatchHud h;
  h.period = period;
  h.clock = clock_s * 60;  // the match clock counts sixtieths of a second
  return h;
}

// PES's captured match: its clock word 41902.5 while its scoreboard shows 11:38.
TEST(PesShownClock, SixtiethsBecomeMinutesAndSeconds) {
  pes::MatchHud h = Hud(1, 0);
  h.clock = 41902.5f;
  const pes::ShownClock c = pes::ShownClockOf(h);
  EXPECT_EQ(c.minute, 11);
  EXPECT_EQ(c.second, 38);
  EXPECT_EQ(c.added_min, -1);
}

TEST(PesShownClock, EachPeriodGoesOnFromTheLast) {
  EXPECT_EQ(pes::ShownClockOf(Hud(3, 61)).minute, 46);
  EXPECT_EQ(pes::ShownClockOf(Hud(3, 61)).second, 1);
  EXPECT_EQ(pes::ShownClockOf(Hud(5, 0)).minute, 90);
  EXPECT_EQ(pes::ShownClockOf(Hud(7, 59)).minute, 105);
}

TEST(PesShownClock, PastFullTimeItCountsFromTheEndOfTheHalf) {
  pes::MatchHud h = Hud(1, 45 * 60);
  h.is_over = 1;
  h.over = 95 * 60;
  h.added_shown = 1;
  h.added = 3 * 60 * 60;
  const pes::ShownClock c = pes::ShownClockOf(h);
  EXPECT_EQ(c.minute, 46);
  EXPECT_EQ(c.second, 35);
  EXPECT_EQ(c.added_min, 3);
  h.added = 12 * 60 * 60;  // one digit is all the scoreboard has
  EXPECT_EQ(pes::ShownClockOf(h).added_min, 9);
}

TEST(PesShownClock, ABreakShowsTheFullMinute) {
  const pes::ShownClock c = pes::ShownClockOf(Hud(2, 47 * 60));
  EXPECT_EQ(c.minute, 45);
  EXPECT_EQ(c.second, 0);
}

}  // namespace
