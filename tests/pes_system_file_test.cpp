// system.conf: what a file says comes back in the game's terms, what cannot be taken is told and left at its default, and a change
// by the game leaves the user's lines, order and comments.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "pes/saves/format.hpp"
#include "pes/saves/system_file.hpp"

using pes::saves::SystemFile;

namespace {

const std::string kHeader = pes::saves::FileHeader("system");

std::vector<std::string> Lines(const std::string& text) {
  std::vector<std::string> out;
  for (size_t from = 0, end; from < text.size(); from = end + 1) {
    end = text.find('\n', from);
    out.push_back(text.substr(from, end - from));
  }
  return out;
}

TEST(SystemFile, ANewFileNamesEverySettingAndReadsBackWithoutAWord) {
  const std::string text = SystemFile::New().Text();
  std::vector<std::string> told;
  const SystemFile read = SystemFile::Read(text, &told);
  EXPECT_TRUE(told.empty()) << told.front();
  for (const pes::saves::SystemSetting& setting : pes::saves::SystemSettings()) {
    // Its line is there with the built-in value, or says "default".
    EXPECT_NE(text.find("  " + std::string(setting.name) + " "), std::string::npos) << setting.name;
    EXPECT_EQ(read.Value(setting.key).has_value(), setting.fallback != "default") << setting.name;
  }
  EXPECT_EQ(read.Text(), text);
}

TEST(SystemFile, WordsBecomeTheGamesNumbers) {
  const SystemFile file = SystemFile::Read(kHeader +
                                               "match\n  extra time  on\n  level   top player\n  home condition random\n"
                                               "camera\n  type  live broadcast   # mine\npaths\n  pes21  \"/a b/#1\"\ncontrols\n  team 1 up  Up\n",
                                           nullptr);
  EXPECT_EQ(file.Value("extra-time"), "1");
  EXPECT_EQ(file.Value("level"), "4");
  EXPECT_EQ(file.Value("home-condition"), "5");
  EXPECT_EQ(file.Value("camera"), "2");
  EXPECT_EQ(file.Value("pes21-root"), "/a b/#1");
  EXPECT_EQ(file.Value("key-1-up"), "Up");
  EXPECT_EQ(file.Value("minutes"), std::nullopt);
}

TEST(SystemFile, ASceneOfTheMenuIsThereAtTheNextStart) {
  SystemFile file = SystemFile::New();
  ASSERT_TRUE(file.Set("entrance-scene", "65576"));  // Copa Libertadores: Final
  ASSERT_TRUE(file.Set("ending-scene", "458770"));
  std::vector<std::string> told;
  const SystemFile next = SystemFile::Read(file.Text(), &told);
  EXPECT_TRUE(told.empty()) << told.front();
  EXPECT_EQ(next.Value("entrance-scene"), "65576");
  EXPECT_EQ(next.Value("ending-scene"), "458770");
}

TEST(SystemFile, WhatCannotBeTakenIsToldOnceAndLeftAtItsDefault) {
  std::vector<std::string> told;
  const SystemFile file = SystemFile::Read(
      kHeader + "match\n  minutes  90\n  minuets  5\n  injuries  on\nweather report\n  weather  rain\nsound\n  crowd  loud\n", &told);
  ASSERT_EQ(told.size(), 4u);
  EXPECT_NE(told[0].find("line 4: minutes takes 1 to 30"), std::string::npos) << told[0];
  EXPECT_NE(told[1].find("line 5: unknown setting"), std::string::npos) << told[1];
  EXPECT_NE(told[1].find("minutes"), std::string::npos) << "the nearest name: " << told[1];
  EXPECT_NE(told[2].find("line 7: unknown section"), std::string::npos) << told[2];
  EXPECT_NE(told[3].find("line 10: crowd takes 0 to 15"), std::string::npos) << told[3];
  EXPECT_EQ(file.Value("minutes"), std::nullopt);
  EXPECT_EQ(file.Value("injuries"), "1");
  EXPECT_EQ(file.Value("weather"), std::nullopt);  // under a section this game does not know
}

TEST(SystemFile, AFileWithoutItsVersionIsToldAndNeverWritten) {
  for (const std::string& text : {std::string("sound\n  crowd  3\n"), std::string("version  v2\nkind system\nsound\n  crowd  3\n"),
                                  pes::saves::FileHeader("team") + "sound\n  crowd  3\n"}) {
    std::vector<std::string> told;
    SystemFile file = SystemFile::Read(text, &told);
    ASSERT_EQ(told.size(), 1u) << text;
    EXPECT_EQ(file.Value("crowd"), std::nullopt) << text;
    EXPECT_FALSE(file.Set("crowd", "4")) << text;
    EXPECT_EQ(file.Text(), text);
  }
}

TEST(SystemFile, AChangeReplacesTheValueAlone) {
  const std::string text = kHeader +
                           "# my settings\ncamera\n  zoom      3     # close\n  type      wide\n\nsound   # quiet at night\n"
                           "  crowd     4   # neighbours\n  announcer    default\n";
  SystemFile file = SystemFile::Read(text, nullptr);
  ASSERT_TRUE(file.Set("camera-zoom", "10"));
  ASSERT_TRUE(file.Set("camera", "3"));
  ASSERT_TRUE(file.Set("announcer", "0"));
  std::vector<std::string> expected = Lines(text);
  expected[4] = "  zoom      10    # close";
  expected[5] = "  type      dynamic wide";
  expected[9] = "  announcer    0";
  EXPECT_EQ(Lines(file.Text()), expected);
  EXPECT_EQ(file.Value("camera-zoom"), "10");
  // Back to PES's own.
  ASSERT_TRUE(file.Set("crowd", ""));
  EXPECT_EQ(Lines(file.Text())[8], "  crowd     default # neighbours");
  EXPECT_EQ(file.Value("crowd"), std::nullopt);
  EXPECT_FALSE(file.Set("crowd", "16"));
  EXPECT_FALSE(file.Set("no such", "1"));
}

TEST(SystemFile, AMissingSettingGoesIntoItsSection) {
  SystemFile file = SystemFile::Read(kHeader + "sound\n  crowd  4\n\n# the rest\ncamera\n", nullptr);
  ASSERT_TRUE(file.Set("music", "7"));
  ASSERT_TRUE(file.Set("camera-zoom", "1"));
  ASSERT_TRUE(file.Set("radar", "0"));  // no such section yet
  const std::vector<std::string> lines = Lines(file.Text());
  EXPECT_EQ(lines[4].find("  music"), 0u) << file.Text();
  EXPECT_EQ(lines[5], "");
  EXPECT_EQ(lines[7], "camera");
  EXPECT_EQ(lines[8].find("  zoom"), 0u) << file.Text();
  std::vector<std::string> told;
  const SystemFile again = SystemFile::Read(file.Text(), &told);
  EXPECT_TRUE(told.empty()) << told.front();
  EXPECT_EQ(again.Value("music"), "7");
  EXPECT_EQ(again.Value("camera-zoom"), "1");
  EXPECT_EQ(again.Value("radar"), "0");
}

}  // namespace
