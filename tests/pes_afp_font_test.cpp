#include <gtest/gtest.h>

#include <array>

#include "pes/afp.hpp"

// PES's fonts key a character by its UTF-8 bytes, the last one lowest; the yen sign U+FFE5 is the last key of each (0xEFBFA5).
TEST(PesFont, ACharactersKeyReadsLikeItsBytes) {
  EXPECT_EQ(pes::afp::Font::Characters("9\xEF\xBC\x85\xC3\xA9"), (std::vector<uint32_t>{0x39, 0xEFBC85, 0xC3A9}));
}

// Four bits a pixel, the left one in the byte's high half: the halves swapped fray every letter's edge.
TEST(PesFont, AGlyphsLeftPixelIsTheByteUpperHalf) {
  std::vector<uint8_t> file(16 + 50, 0);
  const auto put = [&](size_t at, uint32_t v) {
    for (int i = 0; i < 4; ++i) file[at + size_t(i)] = uint8_t(v >> (8 * i));
  };
  put(8, 16);                                  // the font's place in the file
  put(16, 0x544E4657);                         // "WFNT"
  file[16 + 8] = 4;                            // bits a pixel
  put(16 + 12, 1), put(16 + 20, 32);           // one glyph record, and where
  put(16 + 32, 'a'), put(16 + 32 + 12, 48);    // its character and pixels
  file[16 + 32 + 6] = 3, file[16 + 32 + 7] = 1;  // three wide, one high
  file[16 + 48] = 0x1F, file[16 + 49] = 0x80;
  std::string error;
  const auto font = pes::afp::Font::Load(file, &error);
  ASSERT_TRUE(font) << error;
  EXPECT_EQ(font->Find('a')->coverage, (std::vector<uint8_t>{0x11, 0xFF, 0x88}));
}

// The replay bar's "Jump to Start/End" keys: PES writes each button as a tag, and the glyphs are ext_fnt.bin's Y, LB and RB.
TEST(PesFont, AButtonTagIsThePadsGlyph) {
  EXPECT_EQ(pes::afp::Plain("\x11" "jc + \x11" "jg/\x11" "jh"), "\uE002 + \uE006/\uE004");
  EXPECT_EQ(pes::afp::Plain("\x11" "j"), "\x11" "j");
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

// A mask of 30 x 10 at (5, 20) that reaches to depth 3: the clip at 3 lies in it, the one at 4 does not.
TEST(PesFilm, AMaskCutsWhatLiesAboveItUpToItsDepth) {
  using namespace pes::afp;
  Movie movie;
  movie.shapes[1] = {.width = 10, .height = 10};
  movie.clips[2].frames = {{{.depth = 1, .source = 1}}};
  movie.root.frames = {{{.cuts_to = 3, .depth = 2, .source = 2, .matrix = Matrix{.a = 3, .tx = 5, .ty = 20}},
                        {.depth = 3, .source = 2, .name = "inside"},
                        {.depth = 4, .source = 2, .name = "above"}}};
  int seen = 0;
  for (const Player::Drawn& d : Player(movie).Draw()) {
    if (d.path.empty()) continue;
    ++seen;
    if (*d.path.back() == "above") {
      EXPECT_FALSE(d.window);
      continue;
    }
    ASSERT_TRUE(d.window);
    EXPECT_EQ((std::array{d.window->left, d.window->top, d.window->right, d.window->bottom}), (std::array{5.f, 20.f, 35.f, 30.f}));
  }
  EXPECT_EQ(seen, 2);
}
