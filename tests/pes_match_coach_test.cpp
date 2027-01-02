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
#include "pes_match_pads.hpp"
#include "pes_match_teams.hpp"
#include "pes_state.hpp"

void team_tick(PesState& s) __asm__("__wrap__Z16pes_fn_1404F6C30R8PesState");  // what PES calls

namespace {

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };  // PesState::gpr
uint64_t g_order_at = 0;  // where PES's tick looks for its coach's order
std::vector<std::array<int, 2>> g_seen;
int g_input = -1;  // the writing end of the program's standard input
std::vector<std::array<uint32_t, 3>> g_queued;
std::vector<uint64_t> g_pad_calls;  // PES's functions about the pads, as they were called
uint64_t g_root = 0;                // PES's own root object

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

// PES's functions that only freehand's formations ask for, when the game plan is given back: the match program's own runs cover them.
bool BesideReal() { return false; }
void pes_fn_141FC1590(PesState&) {}
void pes_fn_140A3B000(PesState&) {}
void pes_fn_14051B3F0(PesState&) {}

// PES's functions the coach asks for: a man's values, a listed formation, the presets as the team brought them.
[[noreturn]] void Die(const char* what, unsigned long long) { std::abort(); }
uint64_t CallPes(uint64_t va, std::initializer_list<uint64_t> arguments) {
  const uint64_t* const a = arguments.begin();
  if (va == 0x141523430) Word<uint8_t>(a[0] + 0x21 * a[2] + 1) = uint8_t(100 + a[1]);
  if (va == 0x14149A470) return g_root;
  if (va == 0x141B5DFA0) g_pad_calls.push_back(va);
  return 0;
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
      "40 match 701 702\n41 match 701 702 stadium 29 ball 4 season 1\n42 match 701 702 moon 1\n43 match 701 702 ball\n44 match 0 702 ball 4\n"
      "50 1 captain 5\n50 1 taker 3 #2\n50 1 join 2 9\n50 1 join 1 none\n50 1 auto level on\n50 1 auto changes 3\n50 1 taker 6 5\n50 1 captain 77\n"
      "50 1 in 3 fluid on\n50 1 in 3 place 4 5 20 30 attack\n50 1 mark 3 6\n50 1 mark #0 21\n50 2 formation 4 defence\n50 2 in 2 formation 0\n"
      "50 2 copy 2 3\n50 2 in 2 captain 5\n"
      "90 match 701 702\n90 1 swap 4 21\n90 1 plan 2\n90 1 slider line 7\n"
      "80 1 mark 2 9\n80 1 mark 3 9\n80 1 mark 4 9\n80 1 mark 5 9\n80 1 mark 5 9\n80 1 captain 21\n"
      "70 match 701 702\n70 1 captain 5\n"
      "60 1 slider line 3\n60 1 plan 2\n60 1 slider line 4\n"
      "100 1 place #0 12 40 10\n100 1 place #1 0 30 50\n";
  const bool written = write(file, text.data(), text.size()) == ssize_t(text.size());
  close(file);
  setenv("PES_COACH_PLAY", path, 1);
  // Orders that come in while a match runs: the tests write them here.
  int in[2];
  if (pipe(in) || dup2(in[0], STDIN_FILENO) != STDIN_FILENO) return false;
  g_input = in[1];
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
    Word<uint8_t>(owner_ + 0x28) = 0x11;  // a match runs, and shows a replay
  }
  void TearDown() override {
    Word<uint8_t>(owner_ + 0x28) = 0, ReadCoach(0);  // the match is over: the next test's is another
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

TEST_F(Coach, AReplayAloneSeesTheController) {
  constexpr uint64_t kDevicesPage = 0x1437F0000, kDevicesSlot = 0x1437F0AF8, kRead = 0x141B5DFA0;
  constexpr uint16_t kX = 0x4000;
  ASSERT_EQ(mmap(reinterpret_cast<void*>(kDevicesPage), 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0),
            reinterpret_cast<void*>(kDevicesPage));
  const uint64_t replay = New(0x10);
  g_root = New(0x200), Word<uint64_t>(kDevicesSlot) = New(0x300), Word<uint64_t>(owner_ + 0x138) = replay;
  Word<uint8_t>(replay + 9) = 1;  // the away team scored
  g_pad_calls.clear();

  FeedReplay();
  EXPECT_TRUE(g_pad_calls.empty()) << "nobody has given an order";
  for (const char* wrong : {"pad", "pad 1 2 3", "pad 65536 0 0 0 0 0 0", "pad 0 256 0 0 0 0 0", "pad 0 0 0 40000 0 0 0", "pad 0 0 0 0 0 0 0 0", "pad x 0 0 0 0 0 0"})
    EXPECT_FALSE(TakePadOrder(wrong)) << wrong;
  FeedReplay();
  EXPECT_TRUE(g_pad_calls.empty()) << "a line that is no order";

  ASSERT_TRUE(TakePadOrder("pad 16384 0 255 -32768 32767 0 1"));
  Word<uint8_t>(owner_ + 0x28) = 0x10;  // play
  FeedReplay();
  EXPECT_TRUE(g_pad_calls.empty());
  EXPECT_EQ(PadShown(0).pad, PadInput{}) << "in play it is no coach's press";

  Word<uint8_t>(owner_ + 0x28) = 0x11, Word<uint8_t>(owner_ + 0x2D) = 2;
  FeedReplay();
  EXPECT_TRUE(g_pad_calls.empty()) << "the highlights have orders of their own";

  Word<uint8_t>(owner_ + 0x2D) = 0;
  FeedReplay();
  EXPECT_EQ(g_pad_calls, std::vector<uint64_t>{kRead});
  EXPECT_EQ(Word<uint8_t>(g_root + 0xB8), 1) << "PES takes no input while its window is behind";
  const PadState held = PadShown(1);
  EXPECT_EQ(held.pad, (PadInput{kX, {0, 255}, {-32768, 32767, 0, 1}}));
  EXPECT_EQ(PadShown(0).pad, PadInput{}) << "the other coach's stays at rest";
  FeedReplay();
  EXPECT_EQ(PadShown(1).packet, held.packet) << "nothing changed";

  Word<uint8_t>(owner_ + 0x28) = 0x10;
  g_pad_calls.clear();
  FeedReplay();
  EXPECT_EQ(g_pad_calls, std::vector<uint64_t>{kRead}) << "PES hears once that everything is let go";
  EXPECT_EQ(Word<uint8_t>(g_root + 0xB8), 0);
  EXPECT_EQ(PadShown(1).pad, PadInput{});
  EXPECT_NE(PadShown(1).packet, held.packet);
  FeedReplay();
  EXPECT_EQ(g_pad_calls.size(), 1u);
  munmap(reinterpret_cast<void*>(kDevicesPage), 0x1000);
}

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

TEST_F(Coach, ARepeatTakesItsOwnOrdersAndNoneThatComeIn) {
  const auto come_in = [](const char* line) { ASSERT_EQ(write(g_input, line, strlen(line)), ssize_t(strlen(line))); };
  RepeatOrders({{1000, "breaks wait"}, {1002, "skip"}}, 1002);
  come_in("continue\n");
  EXPECT_EQ(ReadCoach(1000), std::vector<std::string>{"breaks wait"});
  come_in("continue\n");
  EXPECT_TRUE(ReadCoach(1001).empty());
  EXPECT_EQ(ReadCoach(1002), std::vector<std::string>{"skip"});
  EXPECT_FALSE(AskedContinue());
  EXPECT_TRUE(AskedSkip());
  come_in("continue\n");
  EXPECT_EQ(ReadCoach(1003), std::vector<std::string>{"continue"});  // past the file's end the match is played again
  EXPECT_TRUE(AskedContinue());
}

// Once a repeat is another match, a break may come when the file's "continue" is long gone: the player's must count again.
TEST_F(Coach, ARepeatThatPartedTakesThePlayersOrdersToo) {
  RepeatOrders({{2001, "skip"}}, 9000);
  ReleaseRepeat();
  ASSERT_EQ(write(g_input, "continue\n", 9), 9);
  EXPECT_EQ(ReadCoach(2000), std::vector<std::string>{"continue"});
  EXPECT_EQ(ReadCoach(2001), std::vector<std::string>{"skip"});  // the file's are still given
  EXPECT_TRUE(AskedContinue());
  EXPECT_TRUE(AskedSkip());
}

TEST_F(Coach, AMatchIsOrderedWithItsSettings) {
  const auto order = [](int frame) { ReadCoach(frame), ReadCoach(0); };  // it waits for a frame without another line
  order(40);
  auto next = AskedMatch();
  ASSERT_TRUE(next);
  EXPECT_FALSE(next->settings.stadium) << "what is not named stays as it was";
  order(41);
  next = AskedMatch();
  ASSERT_TRUE(next);
  EXPECT_EQ(next->away, 702u);
  EXPECT_EQ(next->settings.stadium, 29u);
  EXPECT_EQ(next->settings.ball, 4u);
  EXPECT_EQ(next->settings.season, 1u);
  EXPECT_FALSE(next->settings.minutes);
  for (int wrong : {42, 43, 44}) {
    order(wrong);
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

class CoachPlan : public Coach {
 protected:
  void SetUp() override {
    Coach::SetUp();
    Word<uint8_t>(owner_ + 0x28) = 0x10, Word<uint8_t>(owner_ + 0x29) = 2, Word<uint8_t>(owner_ + 0xD7) = Word<uint8_t>(owner_ + 0xD9) = 1;
  }
  // PES's game plan once open and shut again, `frame` being the one the orders come in.
  void Through(int frame) {
    for (uint32_t step : {0, 2, 3, 0}) Word<uint32_t>(owner_ + 0x110) = step, ReadCoach(frame++), CoachMessages();
  }
};

TEST_F(CoachPlan, TheSidesDutiesGoIntoTheRecordByNumber) {
  const uint64_t home = plan_ + 0x14;
  std::memset(reinterpret_cast<void*>(home + 0x20C), 0x77, 0x0F);
  Through(50);
  EXPECT_EQ(Word<uint8_t>(home + 0x215), 4) << "shirt 5; a shirt nobody has changes nothing";
  EXPECT_EQ(Word<uint8_t>(home + 0x20C + 3), 3) << "place 2 is number 3's";
  EXPECT_EQ(Word<uint8_t>(home + 0x212), 0xFF);
  EXPECT_EQ(Word<uint8_t>(home + 0x213), 8);
  EXPECT_EQ(Word<uint8_t>(home + 0x21A), 1);
  EXPECT_EQ(Word<uint8_t>(home + 0x216), 3);
  Tick(0);
  EXPECT_EQ(Word<uint32_t>(team_[0] + 0x8E08 + 0x1460), 3u) << "and the tick keeps the computer's changes so";
  Tick(1);
  EXPECT_EQ(Word<uint32_t>(team_[1] + 0x8E08 + 0x1460), 1u);
  SetComputerChanges(0, 1);
}

TEST_F(CoachPlan, APresetIsChangedWhetherItIsInUseOrNot) {
  const uint64_t home = plan_ + 0x14 + 4, away = home + 0x248, preset = 0xA0, phase = 0x21;
  std::memset(reinterpret_cast<void*>(home + 0x91), 0xFF, 11);
  std::memset(reinterpret_cast<void*>(shown_ + 0x35960 + 0x138 + 0x460 + 0x690 + 0xA0), 0x51, 0xA0);  // the away side's second default
  Through(50);
  EXPECT_EQ(Word<uint8_t>(home + 2 * preset + 0x9C), 1);
  EXPECT_EQ(Word<uint8_t>(home + 0x9C), 0) << "only preset 3";
  EXPECT_EQ(Word<uint8_t>(home + 2 * preset + phase + 2), 5) << "shirt 4 has place 2";
  EXPECT_EQ(Word<uint8_t>(home + 2 * preset + 2), 0) << "not at the kick-off";
  EXPECT_EQ(Word<uint8_t>(home + 0x91 + 3), 4) << "shirt 3, place 3, marks shirt 6, place 4";
  EXPECT_EQ(Word<uint8_t>(home + 0x91), 0xFF) << "nobody marks a man on the bench";
  EXPECT_EQ(Word<uint8_t>(away + 2 * phase + 1), 103);
  EXPECT_EQ(Word<uint8_t>(away + 1), 0) << "of PES's list only the phase asked for";
  EXPECT_EQ(Word<uint8_t>(away + preset), 0x51) << "the team's own second preset";
  EXPECT_EQ(Word<uint8_t>(away + 2 * preset), 0x51) << "copied after that";
  SetComputerChanges(0, 1);
}

TEST_F(CoachPlan, AtMostThreeMarkOneOpponent) {
  const uint64_t home = plan_ + 0x14, marks = home + 4 + 0x91;
  std::memset(reinterpret_cast<void*>(marks), 0xFF, 11);
  Through(80);
  const auto marking = [&](int place) { return Word<uint8_t>(marks + uint64_t(place)) == 9; };  // shirt 9 has place 9
  EXPECT_TRUE(marking(0) && marking(2) && marking(5)) << "shirts 2, 4 and the fourth to come, 5";
  EXPECT_FALSE(marking(3)) << "the last place among the three before him";
  EXPECT_EQ(Word<uint8_t>(home + 0x215), 0) << "no captain from the bench";
}

// Line 100 makes the man in place 0 a centre-forward up the pitch and a field man goalkeeper: PES's page allows neither.
TEST_F(CoachPlan, AFieldManInGoalAndTheFirstManUpFrontOnlyInFreehand) {
  const uint64_t first = plan_ + 0x14 + 4;  // preset 1 of the home side, at kick-off: the positions by place, then the places
  const auto position = [&](int place) { return int(Word<uint8_t>(first + uint64_t(place))); };
  const auto spot = [&](int place) {
    return std::array<int, 2>{Word<uint8_t>(first + 0x0B + 2 * uint64_t(place)), Word<uint8_t>(first + 0x0B + 2 * uint64_t(place) + 1)};
  };
  Word<uint8_t>(first + 1) = 1;
  Through(100);
  EXPECT_EQ(position(0), 0) << "PES's rules: the first man stays in goal";
  EXPECT_EQ(spot(0), (std::array<int, 2>{0, 0})) << "and where he stands";
  EXPECT_EQ(position(1), 1) << "and no field man goes in goal";
  EXPECT_EQ(spot(1), (std::array<int, 2>{0, 0}));
  SetFreehand(true);
  Through(100);
  SetFreehand(false);
  EXPECT_EQ(position(0), 12);
  EXPECT_EQ(spot(0), (std::array<int, 2>{40, 10}));
  EXPECT_EQ(position(1), 0);
  EXPECT_EQ(spot(1), (std::array<int, 2>{30, 50}));
}

TEST_F(CoachPlan, OrdersForTheNextMatchWaitForIt) {
  const uint64_t home = plan_ + 0x14;
  Through(70);
  EXPECT_EQ(Word<uint8_t>(home + 0x215), 0) << "the old match still runs";
  Word<uint8_t>(owner_ + 0x28) = 0;
  ReadCoach(74);
  Word<uint8_t>(owner_ + 0x28) = 0x10;
  Through(75);
  EXPECT_EQ(Word<uint8_t>(home + 0x215), 4);
  AskedMatch();
}

TEST_F(CoachPlan, OrdersInTimeGoIntoTheTeamsThemselves) {
  const uint64_t home = shown_ + 0x35960 + 0xE58 + 0x3C, shirts = shown_ + 0x35960 + 0x138 + 0x29A;
  for (uint32_t n = 0; n < 23; ++n) {
    Word<uint8_t>(home + 0x1E4 + n) = uint8_t(n), Word<uint16_t>(shirts + 2 * n) = uint16_t(n + 1);
    Word<uint32_t>(shown_ + 0x35960 + 0x1308 + kShownStride * n + 0x30) = 100 + n;
  }
  Word<uint8_t>(home + 0x215) = 3;
  Word<uint8_t>(owner_ + 0x28) = 0;
  ReadCoach(90);
  EXPECT_FALSE(AskedMatch()) << "more lines may follow";
  ReadCoach(0);
  EXPECT_TRUE(AskedMatch());
  OrdersIntoTheTeams();
  EXPECT_EQ(Word<uint8_t>(home + 0x1E4 + 3), 20) << "shirt 21 from the bench, without a change of men";
  EXPECT_EQ(Word<uint8_t>(home + 0x1E4 + 20), 3);
  EXPECT_NE(Word<uint8_t>(home + 0x215), 3) << "the captain has left the pitch";
  EXPECT_EQ(Word<uint8_t>(home + 4 + 0xA0 + 0x8C + 2), 7) << "of the preset chosen before";
  Word<uint8_t>(owner_ + 0x28) = 0x10;
  ReadCoach(0);
  Tick(0);
  EXPECT_EQ(g_seen, (std::vector<std::array<int, 2>>{{0x2E, 1}}));
  EXPECT_TRUE(g_queued.empty());
}

TEST_F(CoachPlan, OrdersOfBothKindsArriveInTheirOrder) {
  const uint64_t line = plan_ + 0x14 + 4 + 0x8C + 2;
  Through(60);
  EXPECT_EQ(Word<uint8_t>(line), 3) << "the second slider waits for the preset between them";
  EXPECT_TRUE(CoachWaits());
  Tick(0);
  ASSERT_EQ(g_seen.size(), 1u);
  EXPECT_EQ(g_seen[0], (std::array<int, 2>{0x2E, 1}));
  Word<uint32_t>(plan_ + 0xB34) = 1;  // what PES does with it
  Through(64);
  EXPECT_EQ(Word<uint8_t>(line + 0xA0), 4);
  EXPECT_FALSE(CoachWaits());
}

}  // namespace
