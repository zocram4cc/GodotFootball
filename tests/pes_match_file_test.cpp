// The match file (src/pes/saves/match_file.hpp): what is written comes back, a file cut off plays up to there, the wrong image and state are
// refused, a repeat is told from another match, and only our own old files go.
#include <gtest/gtest.h>

#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pes/saves/match_file.hpp"
#include "pes/saves/team.hpp"

namespace {

using namespace pes::saves;
namespace fs = std::filesystem;

MatchFile Example() {
  MatchFile m;
  m.program = "1a2b3c4+";
  m.system = "linux glibc 2.42";
  m.image = 0x0123456789abcdef;
  m.start = {true, 647, 0x968e1, 0};
  m.seed = 18446744073709551615ull;
  m.officials = {1, 10, 23};
  m.settings = {{"minutes", 10}, {"stadium", 29}, {"home-condition", 5}};
  m.teams[0] = {false, "team 701 \"/3/\" short \"3\"\n# a comment # in it\n"};
  m.teams[1] = {true, "team 702 \"/a/\" short \"a\"\n\npreset 1\n"};
  return m;
}

std::string Whole(const MatchFile& m) {
  std::string text = MatchFileHead(m);
  for (const MatchOrder& o : m.orders) text += MatchFileLine(o);
  for (const MatchMark& c : m.checks) text += MatchFileLine(c);
  if (m.end) text += MatchFileLine(*m.end);
  return text;
}

TEST(MatchFile, ComesBackAsItWasWritten) {
  MatchFile m = Example();
  m.note = "a later match of one run: it may not repeat";
  m.orders = {{648, "camera 0 5 5 5"}, {648, "breaks wait"}, {900, "1 change #3 #15"}};
  m.checks = {{3000, 0xfeedfacecafebeefull}};
  m.end = MatchEnd{65000, {2, 1}, std::array<uint8_t, 2>{5, 4}, 7};
  std::string error;
  const auto read = ReadMatchFile(Whole(m), &error);
  ASSERT_TRUE(read) << error;
  EXPECT_EQ(read->orders, m.orders);
  EXPECT_EQ(read->checks, m.checks);
  EXPECT_EQ(read->end, m.end);
  EXPECT_EQ(*read, m);
  EXPECT_EQ(Whole(m).rfind("version  v1alpha1\nkind     match\n", 0), 0u);
}

TEST(MatchFile, ASavedStateAndAMatchWithoutAShootOutComeBack) {
  MatchFile m = Example();
  m.start = {false, 0, 0, 0xabcdef0123456789ull};
  m.end = MatchEnd{100, {0, 0}, std::nullopt, 1};
  std::string error;
  const auto read = ReadMatchFile(Whole(m), &error);
  ASSERT_TRUE(read) << error;
  EXPECT_EQ(*read, m);
}

TEST(MatchFile, SavedByAWindowsEditorReadsTheSame) {
  MatchFile m = Example();
  m.orders = {{648, "breaks wait"}};
  std::string windows;
  for (const char c : Whole(m)) windows += c == '\n' ? std::string("\r\n") : std::string(1, c);
  std::string error;
  const auto read = ReadMatchFile(windows, &error);
  ASSERT_TRUE(read) << error;
  EXPECT_EQ(*read, m);
}

TEST(MatchFile, CutOffPlaysUpToItsLastWholeLine) {
  MatchFile m = Example();
  m.orders = {{648, "breaks wait"}, {1234, "skip"}};
  const std::string text = Whole(m);
  std::string error;
  const auto cut = ReadMatchFile(text.substr(0, text.size() - 3), &error);  // "1234  sk"
  ASSERT_TRUE(cut) << error;
  ASSERT_EQ(cut->orders.size(), 1u);
  EXPECT_EQ(cut->orders[0], (MatchOrder{648, "breaks wait"}));
  EXPECT_FALSE(cut->end);
}

TEST(MatchFile, CutOffBeforeTheOrdersIsRefused) {
  const std::string head = MatchFileHead(Example());
  for (const size_t size : {size_t(0), size_t(20), head.size() / 2, head.size() - 1}) {
    std::string error;
    EXPECT_FALSE(ReadMatchFile(head.substr(0, size), &error)) << size;
    EXPECT_FALSE(error.empty());
  }
}

TEST(MatchFile, AnotherKindOrVersionIsRefused) {
  std::string text = MatchFileHead(Example());
  std::string error;
  std::string team = text;
  team.replace(team.find("match\n"), 5, "team");
  EXPECT_FALSE(ReadMatchFile(team, &error));
  std::string later = text;
  later.replace(later.find("v1alpha1"), 8, "v2");
  EXPECT_FALSE(ReadMatchFile(later, &error));
}

TEST(MatchFile, AWrongImageOrStateIsRefusedInOneLine) {
  const MatchFile m = Example();
  EXPECT_EQ(MatchRefusal(m, m.image, {true, 9999, 1, 0}), "");  // another of PES's own starts: its frame and clock come from the file
  const std::string image = MatchRefusal(m, m.image + 1, m.start);
  const std::string state = MatchRefusal(m, m.image, {false, 0, 0, 5});
  EXPECT_NE(image.find("image"), std::string::npos) << image;
  EXPECT_NE(state.find("state"), std::string::npos) << state;
  EXPECT_EQ(image.find('\n'), std::string::npos);
  EXPECT_EQ(state.find('\n'), std::string::npos);
  MatchFile saved = m;
  saved.start = {false, 0, 0, 5};
  EXPECT_EQ(MatchRefusal(saved, saved.image, {false, 0, 0, 5}), "");
  EXPECT_NE(MatchRefusal(saved, saved.image, {false, 0, 0, 6}), "");
  EXPECT_NE(MatchRefusal(saved, saved.image, {true, 647, 1, 0}), "");
}

TEST(MatchFile, AnotherProgramOrSystemIsToldButPlayed) {
  const MatchFile m = Example();
  EXPECT_TRUE(MatchNotes(m, m.program, m.system).empty());
  const auto notes = MatchNotes(m, "0000000", "windows");
  ASSERT_EQ(notes.size(), 2u);
  EXPECT_NE(notes[0].find(m.program), std::string::npos);
  EXPECT_NE(notes[1].find(m.system), std::string::npos);
  EXPECT_EQ(MatchRefusal(m, m.image, m.start), "");
}

TEST(MatchFile, TheRepeatIsToldFromAnotherMatch) {
  MatchFile m = Example();
  m.checks = {{3000, 11}, {6000, 22}};
  m.end = MatchEnd{9000, {2, 1}, std::nullopt, 33};
  const auto told = [&](std::vector<MatchEnd> here) {
    MatchComparison compare(m);
    std::vector<std::string> lines;
    for (const MatchEnd& mark : here)
      if (auto line = compare.At(mark)) lines.push_back(*line);
    return lines;
  };
  const auto same = told({{3000, {0, 0}, std::nullopt, 11}, {6000, {1, 0}, std::nullopt, 22}, {9000, {2, 1}, std::nullopt, 33}, {12000, {2, 1}, std::nullopt, 0}});
  ASSERT_EQ(same.size(), 1u);
  EXPECT_NE(same[0].find("the same match"), std::string::npos) << same[0];
  EXPECT_EQ(same[0].find("not"), std::string::npos) << same[0];

  const auto score = told({{9000, {1, 1}, std::nullopt, 33}});
  ASSERT_EQ(score.size(), 1u);
  EXPECT_NE(score[0].find("not the same match"), std::string::npos) << score[0];
  EXPECT_NE(score[0].find("1-1"), std::string::npos);
  EXPECT_NE(score[0].find("2-1"), std::string::npos);

  MatchComparison early(m);
  early.At({3000, {0, 0}, std::nullopt, 11});
  EXPECT_FALSE(early.Parted());
  early.At({6000, {1, 0}, std::nullopt, 23});
  EXPECT_TRUE(early.Parted());  // known at once, long before the end
  const auto places = told({{3000, {0, 0}, std::nullopt, 11}, {6000, {1, 0}, std::nullopt, 23}, {9000, {2, 1}, std::nullopt, 34}});
  ASSERT_EQ(places.size(), 1u);
  EXPECT_NE(places[0].find("not the same match"), std::string::npos) << places[0];
  EXPECT_NE(places[0].find("6000"), std::string::npos) << places[0];
}

TEST(MatchFile, AFileCutOffIsComparedAsFarAsItGoes) {
  MatchFile m = Example();
  m.orders = {{648, "breaks wait"}, {7000, "skip"}};
  m.checks = {{3000, 11}, {6000, 22}};
  MatchComparison compare(m);
  EXPECT_EQ(compare.LastFrame(), 7000);
  EXPECT_FALSE(compare.At({3000, {0, 0}, std::nullopt, 11}));
  const auto line = compare.At({6000, {0, 0}, std::nullopt, 22});
  ASSERT_TRUE(line);
  EXPECT_NE(line->find("the same match"), std::string::npos);
  EXPECT_NE(line->find("6000"), std::string::npos);
}

TEST(MatchFile, ATeamsAbilityChangedInTheFileIsTheAbilityRead) {
  Team team;
  team.number = 701;
  team.name = "Home", team.short_name = "HOM";
  team.players.resize(11);
  for (size_t i = 0; i < team.players.size(); ++i) {
    Player& man = team.players[i];
    man.id = 70101 + uint32_t(i), man.shirt = uint16_t(i + 1), man.name = "Man " + std::to_string(i);
    man.age = 20, man.height_cm = 180, man.weight_kg = 75;
    man.abilities.fill(77);
  }
  MatchFile m = Example();
  m.teams[0].text = MatchTeamText(team);
  std::string error;
  const auto read = ReadMatchFile(MatchFileHead(m), &error);
  ASSERT_TRUE(read) << error;
  EXPECT_EQ(read->teams[0].text, m.teams[0].text);
  std::string text = read->teams[0].text;
  text.replace(text.find("all 77", text.find(" 70101 ")), 6, "all 99");  // the first man's line; a comment before it says "all 77" too
  const auto changed = ReadMatchTeam(text, &error);
  ASSERT_TRUE(changed) << error;
  EXPECT_EQ(changed->players[0].abilities[kSpeed], 99);
  EXPECT_EQ(changed->players[1].abilities[kSpeed], 77);
}

class Folder : public ::testing::Test {
 protected:
  fs::path dir = fs::temp_directory_path() / ("gf_match_file_test_" + std::to_string(getpid()));
  void SetUp() override { fs::remove_all(dir), fs::create_directories(dir); }
  void TearDown() override { fs::remove_all(dir); }
  void Put(const fs::path& name, const std::string& text) { std::ofstream(dir / name, std::ios::binary) << text; }
};

TEST_F(Folder, KeepsTheNewestAndTouchesOnlyItsOwn) {
  const std::string own = MatchFileHead(Example());
  Put("match-20260101-000000.match", "version  v1alpha1\nkind     team\n");  // not a match file
  Put("derby.match", own);                                                  // renamed: the player's now
  Put("notes.txt", "x");
  for (int i = 1; i <= 25; ++i) {
    char stamp[24];
    std::snprintf(stamp, sizeof stamp, "20261230-1200%02d", i);
    const fs::path made = NewMatchFile(dir, stamp, 20);
    EXPECT_FALSE(fs::exists(made));
    std::ofstream(made) << own;
  }
  const fs::path twice = NewMatchFile(dir, "20261230-120025", 20);  // two matches in one second
  EXPECT_FALSE(fs::exists(twice));
  std::ofstream(twice) << own;
  size_t ours = 0;
  for (const auto& entry : fs::directory_iterator(dir)) {
    const std::string name = entry.path().filename().string();
    ours += name.rfind("match-20261230-", 0) == 0;
  }
  EXPECT_EQ(ours, 20u);
  EXPECT_TRUE(fs::exists(dir / "match-20261230-120025.match"));
  EXPECT_TRUE(fs::exists(twice));
  EXPECT_FALSE(fs::exists(dir / "match-20261230-120006.match"));
  EXPECT_TRUE(fs::exists(dir / "match-20261230-120007.match"));
  EXPECT_TRUE(fs::exists(dir / "match-20260101-000000.match"));
  EXPECT_TRUE(fs::exists(dir / "derby.match"));
  EXPECT_TRUE(fs::exists(dir / "notes.txt"));
}

// A dump of PES as far as ImageId reads it: its header and two sections.
std::vector<uint8_t> Image() {
  std::vector<uint8_t> image(0x4000);
  const auto put = [&](size_t at, uint32_t value) { std::memcpy(&image[at], &value, sizeof value); };
  image[0] = 'M', image[1] = 'Z';
  put(0x3C, 0x80);
  std::memcpy(&image[0x80], "PE\0\0", 4);
  image[0x86] = 3;                       // sections
  image[0x94] = 0x20;                    // the optional header's size
  const size_t table = 0x80 + 24 + 0x20;
  const char* names[] = {".trace", ".rdata", ".data"};
  for (int i = 0; i < 3; ++i) {
    std::memcpy(&image[table + 40 * i], names[i], std::strlen(names[i]));
    put(table + 40 * i + 8, 0x100);              // its size in memory
    put(table + 40 * i + 12, 0x1000 * (i + 1));  // where it lies: a flat dump holds it there
  }
  for (size_t i = 0x1000; i < image.size(); ++i) image[i] = uint8_t(i * 7);
  return image;
}

TEST_F(Folder, TheImageIsWhatItsStableSectionsHold) {
  const auto id = [&](const std::vector<uint8_t>& image) {
    Put("image.bin", std::string(image.begin(), image.end()));
    return ImageId(dir / "image.bin");
  };
  const std::vector<uint8_t> image = Image();
  const uint64_t stock = id(image);
  EXPECT_NE(stock, 0u);
  std::vector<uint8_t> live = image;
  live[0x3000] ^= 1;  // .data: the game's variables, another in every dump
  EXPECT_EQ(id(live), stock);
  std::vector<uint8_t> changed = image;
  changed[0x2010] ^= 1;  // .rdata: the game's constants
  EXPECT_NE(id(changed), stock);
  changed = image;
  changed[0x1010] ^= 1;
  EXPECT_NE(id(changed), stock);
  Put("image.bin", "nothing");
  EXPECT_EQ(ImageId(dir / "image.bin"), 0u);
}

TEST_F(Folder, AStateOfPesOwnStartOrASavedOne) {
  Put("start.txt", "frame 287\nown 968e1\n");
  Put("heap.txt", "1 2\n");
  Put("native_maps.txt", "3 4\n");
  const MatchStart saved = StateOf(dir);
  EXPECT_FALSE(saved.pes);
  EXPECT_EQ(StateOf(dir), saved);
  Put("heap.txt", "1 3\n");
  EXPECT_NE(StateOf(dir).state, saved.state);
  Put("imports.txt", "");
  EXPECT_TRUE(StateOf(dir).pes);
}

TEST(MatchFile, ThePlacesAreTheBallAndTheMen) {
  pes::MatchFrame frame;
  frame.ball[0] = 1;
  const uint64_t places = PlacesHash(frame);
  frame.number = 7, frame.hud.score[0] = 1;
  EXPECT_EQ(PlacesHash(frame), places);
  pes::MatchFrame moved = frame;
  moved.men[24].position[2] = 0.001f;
  EXPECT_NE(PlacesHash(moved), places);
  moved = frame;
  moved.ball[1] = 0.11f;
  EXPECT_NE(PlacesHash(moved), places);
}

}  // namespace
