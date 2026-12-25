#include <gtest/gtest.h>
#include <sys/mman.h>
#include <unistd.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

#include "pes_match_coach.hpp"
#include "pes_state.hpp"

void team_tick(PesState& s) __asm__("__wrap__Z16pes_fn_1404F6C30R8PesState");  // what PES calls

namespace {

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };  // PesState::gpr
uint64_t g_order_at = 0;  // where PES's tick looks for its coach's order
std::vector<std::array<int, 2>> g_seen;
std::vector<std::array<uint32_t, 3>> g_queued;

template <class T>
T& Word(uint64_t at) { return *reinterpret_cast<T*>(at); }

}  // namespace

// PES's own: the team's tick, and the queue of changes (queue, kind, on, off).
void pes_fn_1404F6C30(PesState&) {
  if (Word<uint8_t>(g_order_at)) g_seen.push_back({Word<uint8_t>(g_order_at), Word<uint8_t>(g_order_at + 4)});
}
void pes_fn_140A3EFA0(PesState& s) {
  const uint64_t queue = s.gpr[RCX], entry = queue + 4 + 12 * Word<uint32_t>(queue)++;
  g_queued.push_back({uint32_t(s.gpr[RDX]), uint32_t(s.gpr[R8]), uint32_t(s.gpr[R9])});
  Word<uint32_t>(entry) = uint32_t(s.gpr[RDX]), Word<uint32_t>(entry + 4) = uint32_t(s.gpr[R9]), Word<uint32_t>(entry + 8) = uint32_t(s.gpr[R8]);
}

namespace {

// The orders of all tests, read once: each test has frames of its own.
const bool g_log = [] {
  char path[] = "/tmp/pes_match_coach_test_XXXXXX";
  const int file = mkstemp(path);
  const std::string text =
      "10 2 level up\n11 1 nonsense 3\n11 1 tactic 5\n"
      "20 1 change 7 21\n21 1 change 7 22\n22 1 change 8 23\n23 1 change 8 22\n24 1 change 9 24\n"
      "30 1 slider line 9\n30 1 swap 1 2\n30 2 instruction 3 13\n30 2 instruction 1 8\n"
      "40 match 701 702\n41 match 701 702 stadium 29 ball 4 season 1\n42 match 701 702 moon 1\n43 match 701 702 ball\n44 match 0 702 ball 4\n";
  const bool written = write(file, text.data(), text.size()) == ssize_t(text.size());
  close(file);
  setenv("PES_COACH_PLAY", path, 1);
  return written;
}();

constexpr uint64_t kGamePage = 0x1436F3000, kGameSlot = 0x1436F3DC8, kPlanSlot = 0x1436F38A0, kOwnerPage = 0x1437F8000, kOwnerSlot = 0x1437F89E0,
                   kDataPage = 0x143705000, kDataSlot = 0x143705E10, kShown = 0x35960 + 0x1308 + 0x38, kShownStride = 0x188;
constexpr uint64_t kPads = 0x74, kCommands = 0xB4, kMan = 0x128;

// Two sides in PES's memory: pads 0 and 1 are their coaches'; man number n of a squad wears shirt n + 1, but stands at place n ^ 1.
class Coach : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(g_log);
    for (uint64_t page : {kGamePage, kOwnerPage, kDataPage})
      ASSERT_EQ(mmap(reinterpret_cast<void*>(page), 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0),
                reinterpret_cast<void*>(page));
    game_ = New(0x2000), pads_ = New(24 * kPads), commands_ = New(24 * kCommands), owner_ = New(0x200), plan_ = New(0x1200), stack_ = New(0x400);
    Word<uint64_t>(kGameSlot) = game_, Word<uint64_t>(kOwnerSlot) = owner_, Word<uint64_t>(kPlanSlot) = plan_;
    Word<uint64_t>(game_ + 0x180) = pads_;
    shown_ = New(kShown + 80 * kShownStride), Word<uint64_t>(kDataSlot) = New(0x58), Word<uint64_t>(Word<uint64_t>(kDataSlot) + 0x50) = shown_;
    for (uint64_t side = 0; side < 2; ++side) {
      Word<uint8_t>(pads_ + kPads * side) = uint8_t(2 * side), Word<uint8_t>(pads_ + kPads * side + 6) = 1;
      squad_[side] = Entry(0x1978 + 0x28 * side, 8, 0x3000), team_[side] = Entry(0x1928 + 0x28 * side, 4, 0xC200);
      Word<uint32_t>(squad_[side] + 0x2EE8) = 23, Word<uint8_t>(team_[side] + 0x8D) = 3;
      for (uint32_t n = 0; n < 23; ++n) {
        Word<uint32_t>(squad_[side] + 4 + 4 * uint64_t(n ^ 1)) = n;  // 22 has place 23, which no squad of 23 has: nobody
        const uint64_t man = squad_[side] + 0xA8 + kMan * n;
        Word<uint16_t>(man + 0xB6) = uint16_t(n + 1), Word<uint8_t>(man + 0x8C) = 1;
        if (n < 11) Word<uint8_t>(plan_ + 0x14 + 0x248 * side + 0x1E4 + (n ^ 1)) = uint8_t(n);
      }
    }
    g_seen.clear(), g_queued.clear();
  }
  void TearDown() override {
    for (uint64_t page : {kGamePage, kOwnerPage, kDataPage}) munmap(reinterpret_cast<void*>(page), 0x1000);
  }
  uint64_t New(size_t bytes) { return reinterpret_cast<uint64_t>(blocks_.emplace_back(bytes / 8 + 1).data()); }
  // A registry entry: its Copy, whose data begin `head` bytes in, and the reference beside it, bound as while a frame runs.
  uint64_t Entry(uint64_t at, uint64_t head, size_t bytes) {
    const uint64_t copy = New(0x20), data = New(bytes + head);
    Word<uint64_t>(copy + 0x10) = data, Word<uint64_t>(game_ + at - 8) = copy, Word<uint64_t>(game_ + at) = data + head;
    return data + head;
  }
  void Tick(uint32_t side) {
    static PesState s;
    s.mem.flat = reinterpret_cast<uint8_t*>(1), s.mem.flat_base = 1, s.mem.flat_size = ~0ULL >> 1;
    const uint64_t brain = New(0x10), context = New(0x70);
    Word<uint32_t>(brain + 8) = side, Word<uint64_t>(context + 0x68) = commands_;
    s.gpr[RCX] = brain, s.gpr[RDX] = context, s.gpr[R8] = team_[side], s.gpr[RSP] = stack_ + 0x300;
    g_order_at = commands_ + kCommands * side + 0x70;
    team_tick(s);
    EXPECT_EQ(s.gpr[RCX], brain);
    EXPECT_EQ(s.gpr[RSP], stack_ + 0x300);
  }
  std::deque<std::vector<uint64_t>> blocks_;
  uint64_t game_, pads_, commands_, owner_, plan_, stack_, shown_, squad_[2], team_[2];
};

TEST_F(Coach, OneTickOfHisSideSeesAnOrder) {
  ReadCoach(9);
  Tick(1);
  EXPECT_TRUE(g_seen.empty());
  ReadCoach(10);
  Tick(0);
  EXPECT_TRUE(g_seen.empty());
  Word<uint8_t>(commands_ + kCommands + 0x70) = 0x31;  // what his pad asks for by itself is there again afterwards
  Tick(1);
  EXPECT_EQ(g_seen, (std::vector<std::array<int, 2>>{{0x6C, 1}}));
  EXPECT_EQ(Word<uint8_t>(commands_ + kCommands + 0x70), 0x31);
  ReadCoach(11);
  EXPECT_FALSE(CoachWaits()) << "a line that is no order leaves nothing behind";
}

TEST_F(Coach, AChangeIsAskedByTheMensNumbers) {
  Word<uint8_t>(squad_[0] + 0xA8 + kMan * 21 + 0x120) = 1;  // shirt 22 has gone off before
  const auto ask = [this](int frame) { ReadCoach(frame), Tick(0); };
  ask(20);
  EXPECT_EQ(g_queued, (std::vector<std::array<uint32_t, 3>>{{1, 20, 6}}));
  ask(21), ask(23);  // the man is already going; the other may not come on again
  EXPECT_EQ(g_queued.size(), 1u);
  Word<uint8_t>(team_[0] + 0x8D) = 1;
  ask(24);  // as many wait as the side has left
  EXPECT_EQ(g_queued.size(), 1u);
  std::strcpy(reinterpret_cast<char*>(shown_ + kShown + 20 * kShownStride), "NEW MAN");
  pes::MatchCoach board[2];
  ReadCoachBoard(board);
  EXPECT_EQ(board[0].waiting, 1);
  EXPECT_EQ(board[0].man[board[0].off[0]].shirt, 7);
  EXPECT_EQ(board[0].man[board[0].on[0]].shirt, 21);
  EXPECT_STREQ(board[0].man[board[0].on[0]].name, "NEW MAN");
  Word<uint64_t>(game_ + 0x1928 - 8) = 0;  // a match being made
  ReadCoachBoard(board);
  EXPECT_EQ(board[0].men, 0);
}

TEST_F(Coach, AMatchIsOrderedWithItsSettings) {
  ReadCoach(40);
  auto next = AskedMatch();
  ASSERT_TRUE(next);
  EXPECT_FALSE(next->settings.stadium) << "what is not named stays as it was";
  ReadCoach(41);
  next = AskedMatch();
  ASSERT_TRUE(next);
  EXPECT_EQ(next->away, 702u);
  EXPECT_EQ(next->settings.stadium, 29u);
  EXPECT_EQ(next->settings.ball, 4u);
  EXPECT_EQ(next->settings.season, 1u);
  EXPECT_FALSE(next->settings.minutes);
  for (int wrong : {42, 43, 44}) {
    ReadCoach(wrong);
    EXPECT_FALSE(AskedMatch()) << "frame " << wrong << ": no setting of that name, one without its value, no such team";
  }
}

TEST_F(Coach, AnEditGoesThroughPesGamePlan) {
  const uint64_t home = plan_ + 0x14, away = home + 0x248;
  ReadCoach(30);
  EXPECT_TRUE(CoachMessages().empty()) << "not while a scene runs";
  Word<uint8_t>(owner_ + 0x28) = 0x10, Word<uint8_t>(owner_ + 0x29) = 2, Word<uint8_t>(owner_ + 0xD7) = Word<uint8_t>(owner_ + 0xD9) = 1;
  ReadCoach(31);
  EXPECT_EQ(CoachMessages(), std::vector<uint32_t>{0x1050012});
  EXPECT_TRUE(CoachPlanOpen());
  EXPECT_EQ(Word<uint8_t>(home + 4 + 0x8C + 2), 0) << "PES fills the record first";
  Word<uint32_t>(owner_ + 0x110) = 2;
  ReadCoach(32);
  EXPECT_EQ(CoachMessages(), std::vector<uint32_t>{0x1050013});
  EXPECT_EQ(Word<uint8_t>(home + 4 + 0x8C + 2), 9);
  EXPECT_EQ(Word<uint8_t>(home + 0x1E4), 0) << "shirt 1 has shirt 2's place";
  EXPECT_EQ(Word<uint8_t>(home + 0x1E4 + 1), 1);
  EXPECT_EQ(Word<uint8_t>(away + 4 + 0x6C + 8 * 2), 13);
  EXPECT_EQ(Word<uint8_t>(away + 4 + 0x6C), 0) << "one man's instruction without the man";
  Word<uint32_t>(owner_ + 0x110) = 3;
  ReadCoach(33);
  EXPECT_EQ(CoachMessages(), std::vector<uint32_t>{0x1050015});
  EXPECT_TRUE(CoachWaits());
  Word<uint32_t>(owner_ + 0x110) = 0;
  ReadCoach(34);
  EXPECT_FALSE(CoachWaits());
}

}  // namespace
