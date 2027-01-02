// The functions of Windows' C library as PES's match calls them (src/pes/windows_math.hpp), at arguments where Linux' own give another last bit, and where there is
// no value. What the library itself answers was read off it with tools/dev/windows_math, which holds every argument beside it.
#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstdint>

#include "pes/windows_math.hpp"

namespace windows = pes::windows;

namespace {

uint32_t Bits(float x) { return std::bit_cast<uint32_t>(x); }

TEST(PesWindowsMath, LastBitIsTheLibrarys) {
  const struct { float (*function)(float); float of, is; } known[] = {
      {windows::sinf, 0x1.07f15p-3f, 0x1.07366ap-3f},
      {windows::sinf, -0x1.4a427p-3f, -0x1.48d47ap-3f},
      {windows::sinf, 0x1.a5365ap+1f, -0x1.3048dp-3f},
      {windows::sinf, -0x1.abfea6p+1f, 0x1.9b1f0ap-3f},
      {windows::cosf, 0x1.528c94p-3f, 0x1.f90534p-1f},
      {windows::cosf, -0x1.3a2108p-1f, 0x1.a29eeep-1f},
      {windows::cosf, 0x1.f75ad6p+1f, -0x1.680daap-1f},
      {windows::cosf, -0x1.fb7fe8p+1f, -0x1.5c1456p-1f},
      {windows::tanf, 0x1.c03084p+2f, 0x1.c0db14p-1f},
      {windows::tanf, -0x1.3de372p+4f, -0x1.9f60a6p+0f},
      {windows::tanf, 0x1.7389bap+8f, 0x1.17f408p+0f},
      {windows::tanf, -0x1.cfaf3ep+19f, -0x1.9f109p+0f},
      {windows::asinf, 0x1.3042a2p-3f, 0x1.31640ap-3f},
      {windows::asinf, -0x1.eca91ap-3f, -0x1.f18a4cp-3f},
      {windows::asinf, 0x1.264fap-2f, 0x1.2a858p-2f},
      {windows::asinf, -0x1.319d74p-2f, -0x1.36582p-2f},
      {windows::acosf, 0x1.6b43fap-2f, 0x1.354932p+0f},
      {windows::acosf, -0x1.bac53cp-2f, 0x1.024be8p+1f},
      {windows::acosf, 0x1.007a82p-1f, 0x1.0bce62p+0f},
      {windows::acosf, -0x1.043f1ep-1f, 0x1.0d4fd8p+1f},
      {windows::logf, 0x1.0acdfap-2f, -0x1.584efcp+0f},
      {windows::logf, 0x1.377dcep-1f, -0x1.fce132p-2f},
      {windows::logf, 0x1.58f238p+2f, 0x1.af3bbep+0f},
      {windows::logf, 0x1.72f206p+2f, 0x1.c1d602p+0f},
  };
  for (const auto& k : known) EXPECT_EQ(Bits(k.function(k.of)), Bits(k.is)) << (&k - known) << ": of " << k.of;
  const struct { float (*function)(float, float); float of, with, is; } pairs[] = {
      {windows::atan2f, 0x1.8df5c2p-4f, 0x1.a9638p+0f, 0x1.de7124p-5f},
      {windows::atan2f, 0x1.644966p+4f, -0x1.4a3bp+0f, 0x1.a0efeap+0f},
      {windows::atan2f, 0x1.e0598cp+3f, -0x1.cea2p-1f, 0x1.a183ep+0f},
      {windows::atan2f, 0x1.14ee86p+4f, -0x1.0d828p+0f, 0x1.a1ad06p+0f},
      {windows::powf, 0x1.936deap+5f, -0x1.5f2f4p+0f, 0x1.2e7f5ep-8f},
      {windows::powf, 0x1.240c7p+7f, 0x1.40268p+0f, 0x1.fd198ap+8f},
      {windows::powf, 0x1.ffd28ap+7f, -0x1.16798p-1f, 0x1.917554p-5f},
      {windows::powf, 0x1.20375ep+6f, -0x1.f95cp-4f, 0x1.2e0cp-1f},
  };
  for (const auto& k : pairs) EXPECT_EQ(Bits(k.function(k.of, k.with)), Bits(k.is)) << (&k - pairs) << ": of " << k.of << ", " << k.with;
}

TEST(PesWindowsMath, EdgesAndNoNumbers) {
  const float none = NAN, endless = INFINITY;
  for (float (*function)(float) : {windows::sinf, windows::cosf, windows::tanf, windows::asinf, windows::acosf, windows::atanf, windows::logf})
    EXPECT_TRUE(std::isnan(function(none)));
  for (float (*function)(float) : {windows::sinf, windows::cosf, windows::tanf}) EXPECT_TRUE(std::isnan(function(endless)));
  EXPECT_TRUE(std::isnan(windows::asinf(1.5f)) && std::isnan(windows::acosf(-1.5f)) && std::isnan(windows::logf(-1)));
  EXPECT_EQ(windows::logf(0), -endless);
  EXPECT_EQ(windows::acosf(1), 0);
  EXPECT_EQ(Bits(windows::atan2f(-0.0f, 1)), Bits(-0.0f));
  EXPECT_EQ(windows::atan2f(-0.0f, -1), -std::bit_cast<float>(0x40490FDBu));
  EXPECT_EQ(windows::powf(0, 0), 1);
  EXPECT_EQ(windows::powf(-2, 3), -8);
  EXPECT_TRUE(std::isnan(windows::powf(-2, 0.5f)));
  EXPECT_EQ(windows::powf(2, 128), endless);
  EXPECT_EQ(windows::powf(2, -200), 0);
}

}  // namespace
