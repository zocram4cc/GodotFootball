#include "pes/match_report.hpp"

#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

namespace {

// A record as PES lays it out (the addresses are in match_report.cpp), with nothing in it but what a test writes.
struct Record {
  std::vector<uint8_t> bytes = std::vector<uint8_t>(0x10B600), names = std::vector<uint8_t>(0x188 * 80);

  template <class T>
  void Set(size_t at, T value) { std::memcpy(&bytes[at], &value, sizeof value); }
  void Count(int side, int man, int kind, int stretch, int n) { Set(0x59650 * side + 0x64D8 + 0x2134 * man + 8 + 0x24 * kind + 4 * stretch, n); }
  void Event(size_t at, int kind, int side, int period, int minute, int order, int man, int other) {
    Set(at, kind), Set(at + 4, side), Set(at + 8, period), Set(at + 0xC, uint8_t(minute)), Set(at + 0x10, order), Set(at + 0x14, man), Set(at + 0x18, other);
  }
  void Name(int side, int man, const char* name) { std::strcpy(reinterpret_cast<char*>(&names[0x188 * (40 * side + man) + 0x38]), name); }
  pes::MatchReport Read() const {
    pes::MatchReport out;
    pes::ReadMatchReport(bytes.data(), names.data(), out);
    return out;
  }
};

int Of(const pes::MatchReport& r, int side, pes::Count what) { return r.count[side][int(what)]; }

TEST(MatchReport, AddsAllMenAndStretchesButNotTheShootOut) {
  Record record;
  record.Count(0, 3, 0x06, 0, 2);
  record.Count(0, 39, 0x06, 7, 1);
  record.Count(0, 3, 0x06, 8, 5);
  record.Count(1, 10, 0x11, 4, 4);
  const pes::MatchReport r = record.Read();
  EXPECT_EQ(Of(r, 0, pes::Count::kShots), 3);
  EXPECT_EQ(Of(r, 1, pes::Count::kShots), 0);
  EXPECT_EQ(Of(r, 1, pes::Count::kShotsOnTarget), 4);
}

TEST(MatchReport, PossessionIsRoundedAsPesRoundsIt) {
  Record record;
  EXPECT_EQ(record.Read().possession[0], 0);
  record.Set(0x2C, 61.3f);
  record.Set(0x5967C + 4 * 118, 38.7f);
  EXPECT_EQ(record.Read().possession[0], 61);
  EXPECT_EQ(record.Read().possession[1], 39);
}

TEST(MatchReport, EventsComeInTheirOrderWithNamesAndMinutes) {
  Record record;
  record.Name(0, 9, "NINE"), record.Name(0, 7, "SEVEN"), record.Name(1, 2, "TWO"), record.Name(1, 12, "TWELVE");
  record.Event(0x108DBC, 0, 0, 0, 12, 5, 9, 7);
  record.Event(0x108DBC + 0x28, 0, 1, 1, 47, 30, 2, 40);
  record.Set(0x108DBC + 0x28 + 0x20, uint8_t(1));
  record.Set(0x10ACAF, uint8_t(2));
  record.Event(0x10ACB0, 1, 1, 0, 47, 9, 2, 0);
  record.Set(0x10B2F0, uint8_t(1));
  record.Event(0x10B2F4, 2, 1, 1, 15, 20, 2, 12);
  record.Set(0x10B4D4, uint8_t(1));
  const pes::MatchReport r = record.Read();
  ASSERT_EQ(r.events, 4);
  EXPECT_EQ(r.event[0].kind, pes::MatchEventKind::kGoal);
  EXPECT_EQ(std::string(r.event[0].name) + " " + r.event[0].other, "NINE SEVEN");
  EXPECT_EQ(r.event[0].minute, 12);
  EXPECT_EQ(r.event[1].kind, pes::MatchEventKind::kCard);
  EXPECT_EQ(r.event[1].red, 1);
  EXPECT_EQ(r.event[1].minute, 45);
  EXPECT_EQ(r.event[1].added, 2);
  EXPECT_EQ(std::string(r.event[2].name) + " " + r.event[2].other, "TWO TWELVE");
  EXPECT_EQ(r.event[2].minute, 60);
  EXPECT_EQ(r.event[3].own_goal, 1);
  EXPECT_EQ(std::string(r.event[3].other), "");
  EXPECT_EQ(r.event[3].added, 2);
}

TEST(MatchReport, ShootOut) {
  Record record;
  record.Count(1, 8, 0, 8, 1);
  EXPECT_EQ(record.Read().shoot_out, 0);
  record.Set(0x108DAC, uint8_t(1 << 4));
  EXPECT_EQ(record.Read().shoot_out, 1);
  EXPECT_EQ(record.Read().shoot_out_goals[1], 1);
}

}  // namespace
