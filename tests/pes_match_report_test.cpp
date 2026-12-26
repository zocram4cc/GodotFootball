#include "pes/match_report.hpp"

#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

namespace {

// A record as PES lays it out (the addresses are in match_report.cpp), with nothing in it but what a test writes.
struct Record {
  std::vector<uint8_t> bytes = std::vector<uint8_t>(0x10B600), names = std::vector<uint8_t>(0x188 * 80), shirts = std::vector<uint8_t>(2 * 80),
                       squads = std::vector<uint8_t>(2 * 0x2EE8);
  static constexpr float kSteps[] = {0.0001f, 0.01071f, 0.01428f, 0.03333f, 1.0f};
  // A man who has been on: from which minute to which, whether he began, at which position.
  void On(int side, int man, int from, int to, bool began, int position) {
    const size_t at = 0x59650 * side + 0x64D8 + 0x2134 * man;
    Set(at + 0x18EC, uint8_t(from)), Set(at + 0x18ED, uint8_t(to)), Set(at + 0x1933, uint8_t(began)), Set(at + 0x18F8, position);
  }
  void NobodyOn() {
    for (int side = 0; side < 2; ++side)
      for (int man = 0; man < 40; ++man) Set(0x59650 * side + 0x64D8 + 0x2134 * man + 0x18EC, uint8_t(0xFF));
  }

  template <class T>
  void Set(size_t at, T value) { std::memcpy(&bytes[at], &value, sizeof value); }
  void Count(int side, int man, int kind, int stretch, int n) { Set(0x59650 * side + 0x64D8 + 0x2134 * man + 8 + 0x24 * kind + 4 * stretch, n); }
  void Event(size_t at, int kind, int side, int period, int minute, int order, int man, int other) {
    Set(at, kind), Set(at + 4, side), Set(at + 8, period), Set(at + 0xC, uint8_t(minute)), Set(at + 0x10, order), Set(at + 0x14, man), Set(at + 0x18, other);
  }
  void Name(int side, int man, const char* name) { std::strcpy(reinterpret_cast<char*>(&names[0x188 * (40 * side + man) + 0x38]), name); }
  pes::MatchReport Read() const {
    pes::MatchReport out;
    pes::ReportTeams teams{names.data(), {shirts.data(), shirts.data() + 80}, {squads.data(), squads.data() + 0x2EE8}, kSteps};
    pes::ReadMatchReport(bytes.data(), teams, out);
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

TEST(MatchReport, AManIsListedAsPesListsHimWithHisOwnCounts) {
  Record record;
  record.NobodyOn();
  record.On(0, 4, 0, 90, true, 12), record.On(0, 7, 0, 60, true, 0), record.On(0, 22, 75, 90, false, 1), record.On(0, 30, 60, 90, false, 8);
  record.Name(0, 4, "FORWARD"), record.Set(0x59650 * 0 + 0x64D8 + 0x2134 * 4 + 0x1934, 7.5f);
  record.shirts[2 * 4] = 9;
  record.Count(0, 4, 0x06, 2, 3), record.Count(0, 4, 0x11, 6, 2), record.Count(0, 4, 0x85, 0, 4);
  // The man of the match: the squad's man with the record's key.
  record.Set(0x108DA4, uint16_t(5)), record.Set(0x108DA8, 1234u);
  const size_t key = 0xA8 + 0x128 * 4 + 0x30;
  record.squads[key] = 5, record.squads[key + 4] = 1234 & 0xFF, record.squads[key + 5] = 1234 >> 8;
  // Half his time in the cell before his own goal, the rest nowhere the grid holds.
  const size_t area = 0x64D8 + 0x2134 * 4 + 0x1938;
  record.Set(area + 4 * 4, 1u), record.Set(area + 0x230, 2u);
  const pes::MatchReport r = record.Read();
  ASSERT_EQ(r.men[0], 4);
  EXPECT_EQ(r.men[1], 0);
  EXPECT_EQ(r.man[0][0].position, 0);
  EXPECT_EQ(r.man[0][1].position, 12);
  EXPECT_EQ(r.man[0][2].position, 8);  // of those who came on, the one who came first
  EXPECT_EQ(r.man[0][3].position, 1);
  const pes::ManRecord& he = r.man[0][1];
  EXPECT_STREQ(he.name, "FORWARD");
  EXPECT_EQ(he.shirt, 9);
  EXPECT_EQ(he.minutes, 90);
  EXPECT_FLOAT_EQ(he.rating, 7.5f);
  EXPECT_EQ(he.man_of_the_match, 1);
  EXPECT_EQ(r.man[0][0].man_of_the_match, 0);
  EXPECT_EQ(he.value[4], 3);
  EXPECT_EQ(he.of[4], 2);
  EXPECT_EQ(he.value[18], 0);      // saves are a keeper's
  EXPECT_EQ(he.area[134], 4);      // the lowest row is his own goal line's
  EXPECT_EQ(he.area[4], 0);
}

TEST(MatchReport, AttacksAreSharedToAHundredAndBallWinsComeFromTheRing) {
  Record record;
  record.NobodyOn();
  const auto cell = [&](int side, int period, int row, int column, uint16_t n) {
    record.Set(0x59650 * side + 0xAE8 + 0x11A0 * period + 4 * (column + 10 * row), n);
  };
  cell(0, 0, 9, 0, 1), cell(0, 4, 13, 5, 1), cell(0, 1, 10, 9, 1);
  cell(0, 0, 8, 1, 100);  // behind the attacking rows: not counted
  record.Set(0x59650 + 0x6308, 2u), record.Set(0x59650 + 0x630C, 1u);  // two wins, the next goes into slot 1
  record.Set(0x59650 + 0x6310, 0.25f), record.Set(0x59650 + 0x6390, 0.75f);
  record.Set(0x59650 + 0x6310 + 4 * 31, 0.5f), record.Set(0x59650 + 0x6390 + 4 * 31, 0.1f);
  const pes::MatchReport r = record.Read();
  EXPECT_EQ(r.attack[0][0], 34);
  EXPECT_EQ(r.attack[0][1], 33);
  EXPECT_EQ(r.attack[0][2], 33);
  EXPECT_EQ(r.attack[1][0] + r.attack[1][1] + r.attack[1][2], 0);
  ASSERT_EQ(r.wins[1], 2);
  EXPECT_FLOAT_EQ(r.won[1][0].along, 0.25f);
  EXPECT_FLOAT_EQ(r.won[1][1].across, 0.1f);
  EXPECT_EQ(r.wins[0], 0);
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
