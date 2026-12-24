#include <gtest/gtest.h>
#include <sys/mman.h>

#include <cstring>
#include <deque>
#include <string>
#include <vector>

#include "pes_match_popups.hpp"
#include "pes_state.hpp"

// What PES calls: the reader's functions in front of PES's two.
void play(PesState& s) __asm__("__wrap__Z16pes_fn_140E5A870R8PesState");
void play_in(PesState& s) __asm__("__wrap__Z16pes_fn_140E8FAF0R8PesState");
// PES's own.
void pes_fn_140E5A870(PesState&) {}
void pes_fn_140E8FAF0(PesState&) {}
void pes_fn_140E508C0(PesState&) {}
void pes_fn_140E534E0(PesState&) {}
void pes_fn_140E8E920(PesState&) {}

namespace {

enum { RCX = 1, RDX = 2 };  // PesState::gpr
constexpr uint64_t kMenuPage = 0x1436F9000, kMenuSlot = 0xB38;

// A menu system of PES's with one screen, laid out as in its memory.
class Popups : public testing::Test {
 protected:
  using Block = std::vector<uint64_t>;
  void SetUp() override {
    void* page = mmap(reinterpret_cast<void*>(kMenuPage), 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    ASSERT_EQ(page, reinterpret_cast<void*>(kMenuPage));
    menu_ = New(0x100), screens_ = New(0x1400), screen_ = New(0x40);
    Set(kMenuPage + kMenuSlot, menu_);
    Set(menu_ + 0x58, screens_);
    Set(screens_ + 0x1130, screen_);
  }
  void TearDown() override { munmap(reinterpret_cast<void*>(kMenuPage), 0x1000); }

  uint64_t New(size_t bytes) { return reinterpret_cast<uint64_t>(blocks_.emplace_back(bytes / 8 + 1).data()); }
  static void Set(uint64_t at, uint64_t v) { std::memcpy(reinterpret_cast<void*>(at), &v, 8); }
  const char* Keep(const std::string& text) { return texts_.emplace_back(text).c_str(); }
  void Name(uint64_t at, const std::string& text) {
    const char* kept = Keep(text);
    if (text.size() < 16) std::memcpy(reinterpret_cast<void*>(at), kept, text.size());
    else Set(at, reinterpret_cast<uint64_t>(kept));
    Set(at + 0x10, text.size());
    Set(at + 0x18, text.size() < 16 ? 15 : text.size());
  }
  uint64_t Holder(uint64_t type, const std::string& name) {
    const uint64_t node = New(0x180);  // to the end of a container's children (+0x178)
    Set(node, type);
    Name(node + 0x18, name);
    return node;
  }
  uint64_t Root(const std::string& movie) { return Holder(0x1427BAE88, movie); }
  uint64_t Duplicate(const std::string& name) { return Holder(0x1427CBE98, name); }
  uint64_t Text(const std::string& name, const std::string& text) {
    const uint64_t node = Holder(0x1427B5260, name), style = New(0x40), drawn = New(0x110);
    Set(node + 0x98, style), Set(node + 0xA8, drawn);
    Set(drawn + 0x38, reinterpret_cast<uint64_t>(Keep(text)));
    std::memcpy(reinterpret_cast<void*>(drawn + 0xAC), "\x0A\xF0\xFF\xFF", 4);
    return node;
  }
  // The only entry of a map: its head's parent, with the head as both children.
  void Put(uint64_t holder, uint64_t map, uint64_t node) {
    const uint64_t head = New(0x48), entry = New(0x48);
    *reinterpret_cast<uint8_t*>(head + 0x19) = 1;
    Set(head + 8, entry), Set(entry, head), Set(entry + 0x10, head), Set(entry + 0x40, node);
    Set(holder + map, head);
  }
  void Show(uint64_t root, uint32_t state) { Set(screen_ + 8, state), Set(screen_ + 0x10, root); }
  static void Play(void (*with)(PesState&), uint64_t node, const char* label) {
    static PesState s;
    s.gpr[RCX] = node, s.gpr[RDX] = reinterpret_cast<uint64_t>(label);
    with(s);
  }

  uint64_t menu_ = 0, screens_ = 0, screen_ = 0;
  std::deque<Block> blocks_;
  std::deque<std::string> texts_;
  pes::MatchPopups out_;
};

TEST_F(Popups, ATextInARepeatedClipSaysWhichOne) {
  const uint64_t root = Root("game2d_scoreDemo"), scorer = Duplicate("d_scoreAway");
  Put(root, 0x110, Text("score_away_0", "1"));
  Put(root, 0x120, scorer);
  Put(scorer, 0x110, Text("scorePlayer_str", "MESSI"));
  Show(root, 2);
  ReadPopups(out_);
  ASSERT_EQ(out_.screens, 1);
  ASSERT_EQ(out_.fields, 2);
  EXPECT_STREQ(out_.screen[0].movie, "game2d_scoreDemo");
  EXPECT_STREQ(out_.field[0].in, "");
  EXPECT_STREQ(out_.field[1].in, "d_scoreAway");
  EXPECT_STREQ(out_.field[1].name, "scorePlayer_str");
  EXPECT_STREQ(out_.field[1].text, "MESSI");
  EXPECT_EQ(std::vector<uint8_t>(out_.field[1].colour, out_.field[1].colour + 4), (std::vector<uint8_t>{0x0A, 0xF0, 0xFF, 0xFF}));
}

TEST_F(Popups, AScreenThatIsOffIsNotSent) {
  Show(Root("game2d_goal"), 1);
  ReadPopups(out_);
  EXPECT_EQ(out_.screens, 0);
}

TEST_F(Popups, LabelsKeepTheirOrderAndTheClipTheyWereMeantFor) {
  const uint64_t root = Root("game2d_card"), icon = Duplicate("d_icon");
  Put(root, 0x120, icon);
  Show(root, 2);
  SetPopupFrame(7);
  Play(play, root, "show");
  Play(play, root, "status_none");
  SetPopupFrame(9);
  Play(play_in, icon, "on");
  Play(play, root, "show");
  ReadPopups(out_);
  ASSERT_EQ(out_.screen[0].labels, 3u);
  EXPECT_STREQ(out_.screen[0].label[0].label, "status_none");
  EXPECT_STREQ(out_.screen[0].label[1].in, "d_icon");
  EXPECT_STREQ(out_.screen[0].label[2].label, "show");
  EXPECT_EQ(out_.screen[0].label[2].frame, 9u);
}

// PES puts the title of the replay where the goal's box was, in the same frame.
TEST_F(Popups, AMovieAtAnotherOnesAddressStartsWithoutItsLabels) {
  const uint64_t root = Root("game2d_goal");
  Show(root, 4);
  Play(play, root, "hide");
  ReadPopups(out_);
  Name(root + 0x18, "game2d_demoTitle");
  Show(root, 2);
  Play(play, root, "show");
  ReadPopups(out_);
  ASSERT_EQ(out_.screen[0].labels, 1u);
  EXPECT_STREQ(out_.screen[0].label[0].label, "show");
}

TEST_F(Popups, ALongTextIsCutBetweenCharacters) {
  const uint64_t root = Root("game2d_message");
  Put(root, 0x110, Text("message_str", std::string(62, 'a') + "\xC3\xA9"));  // the 63 bytes that fit would end inside the last one
  Show(root, 3);
  ReadPopups(out_);
  EXPECT_EQ(std::string(out_.field[0].text), std::string(62, 'a'));
}

}  // namespace
