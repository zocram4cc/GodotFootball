#include <gtest/gtest.h>

#include "pes/afp.hpp"

// PES's fonts key a character by its UTF-8 bytes, the last one lowest; the yen sign U+FFE5 is the last key of each (0xEFBFA5).
TEST(PesFont, ACharactersKeyReadsLikeItsBytes) {
  EXPECT_EQ(pes::afp::Font::Characters("9\xEF\xBC\x85\xC3\xA9"), (std::vector<uint32_t>{0x39, 0xEFBC85, 0xC3A9}));
}

// The names of a real squad: "\x11cfc94afFFPink Fluffy Leader". What only looks like a tag stays text.
TEST(PesFont, AColourTagColoursWhatFollows) {
  const auto runs = pes::afp::Runs("11  \x11" "cfc94afFFPink \x11" "c00ff0080Leader");
  ASSERT_EQ(runs.size(), 3u);
  EXPECT_FALSE(runs[0].colour);
  EXPECT_EQ(runs[1].text, "Pink ");
  EXPECT_FLOAT_EQ(runs[1].colour->r, 0xFC / 255.f);
  EXPECT_FLOAT_EQ(runs[1].colour->b, 0xAF / 255.f);
  EXPECT_FLOAT_EQ(runs[2].colour->a, 0x80 / 255.f);
  EXPECT_EQ(pes::afp::Plain("11  \x11" "cfc94afFFPink"), "11  Pink");
  EXPECT_EQ(pes::afp::Plain("\x11" "cfc94"), "\x11" "cfc94");
  EXPECT_EQ(pes::afp::Plain("\x11" "cfc94zzFFa"), "\x11" "cfc94zzFFa");
  EXPECT_EQ(pes::afp::Plain(""), "");
}

// A long name is narrowed into PES's room for it, never cut; a short one keeps its own width.
TEST(PesFont, ALongNameOverAManIsNarrowedIntoItsRoom) {
  EXPECT_EQ(pes::afp::NameTagRoom(90), 90);
  EXPECT_EQ(pes::afp::NameTagRoom(180), 162);  // over the narrow node, under the texture's 256 pixels
  EXPECT_EQ(pes::afp::NameTagRoom(250), 250);  // the wide node
  EXPECT_EQ(pes::afp::NameTagRoom(900), 324);
}
