#include <gtest/gtest.h>

#include "pes/afp.hpp"

// PES's fonts key a character by its UTF-8 bytes, the last one lowest; the yen sign U+FFE5 is the last key of each (0xEFBFA5).
TEST(PesFont, ACharactersKeyReadsLikeItsBytes) {
  EXPECT_EQ(pes::afp::Font::Characters("9\xEF\xBC\x85\xC3\xA9"), (std::vector<uint32_t>{0x39, 0xEFBC85, 0xC3A9}));
}
