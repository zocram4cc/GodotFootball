// A team's own kit in the place of PES's dummy kit (src/pes/packed_makers/own_kits.hpp).
#include <gtest/gtest.h>

#include <cstring>
#include <string>

#include "pes/packed_makers/own_kits.hpp"

using namespace pes::own_kits;

namespace {

constexpr char kPattern[] = "kits/dummy/???/";

TEST(PesOwnKits, NamesTheTeamOfAFolder) {
  EXPECT_EQ(TeamNamed("kits/dummy/712/shirt", kPattern), 712);
  EXPECT_EQ(TeamNamed("kits/dummy/007/", kPattern), 7);
  EXPECT_EQ(TeamNamed("kits/dummy/71", kPattern), -1);
  EXPECT_EQ(TeamNamed("kits/dummy/7a2/shirt", kPattern), -1);
  EXPECT_EQ(TeamNamed("kits/other/712/shirt", kPattern), -1);
}

TEST(PesOwnKits, PutsTeamAndKitIntoTheNameAndKeepsTheRest) {
  char name[] = "kits/dummy/712/shirt.ftex";
  const char* const end = Rename(name, std::strlen(kPattern), "u0???p!/", 712, 8);
  EXPECT_STREQ(name, "u0712p9/shirt.ftex");
  EXPECT_EQ(end, name + std::strlen(name));
  char first[] = "kits/dummy/007/";
  Rename(first, std::strlen(kPattern), "u0???p!", 7, 0);
  EXPECT_STREQ(first, "u0007p1");
}

}  // namespace
