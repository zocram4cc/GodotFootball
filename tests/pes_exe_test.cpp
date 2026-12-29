#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "os/file.hpp"
#include "pes/exe.hpp"
#include "pes/mtar.hpp"
#include "pes/strcode.hpp"
#include "pes/vfs.hpp"
#include "pes_install.hpp"

namespace {

template <typename T>
void Put(std::vector<uint8_t>& b, size_t at, T v) {
  if (b.size() < at + sizeof v) b.resize(at + sizeof v);
  std::memcpy(&b[at], &v, sizeof v);
}

// A PE with one section: file offset 0x400 holds virtual address base+0x1000.
std::vector<uint8_t> OneSectionPe(uint64_t imageBase) {
  std::vector<uint8_t> b(0x600, 0);
  b[0] = 'M', b[1] = 'Z';
  constexpr uint32_t PE_AT = 0x80;
  Put<uint32_t>(b, 0x3C, PE_AT);
  Put<uint32_t>(b, PE_AT, 0x00004550);           // "PE\0\0"
  Put<uint16_t>(b, PE_AT + 6, 1);                // one section
  Put<uint16_t>(b, PE_AT + 20, 0xF0);            // optional header size (PE32+)
  Put<uint16_t>(b, PE_AT + 24, 0x20B);           // PE32+ magic
  Put<uint64_t>(b, PE_AT + 24 + 24, imageBase);  // ImageBase
  const uint32_t sec = PE_AT + 24 + 0xF0;
  std::memcpy(&b[sec], ".rdata\0\0", 8);
  Put<uint32_t>(b, sec + 8, 0x200);   // virtual size
  Put<uint32_t>(b, sec + 12, 0x1000); // virtual address (RVA)
  Put<uint32_t>(b, sec + 16, 0x200);  // raw size
  Put<uint32_t>(b, sec + 20, 0x400);  // raw offset
  return b;
}

}  // namespace

TEST(PeImage, MapsVirtualAddressesThroughSections) {
  constexpr uint64_t BASE = 0x140000000;
  auto b = OneSectionPe(BASE);
  const uint64_t strVa = BASE + 0x1000 + 0x40;
  Put<uint64_t>(b, 0x400, strVa);  // a pointer at base+0x1000 to a string
  std::memcpy(&b[0x440], "run_3_3", 8);
  std::string err;
  auto pe = pes::PeImage::Parse(std::move(b), &err);
  ASSERT_TRUE(pe) << err;
  EXPECT_EQ(pe->ReadU64(BASE + 0x1000), strVa);
  EXPECT_EQ(pe->ReadCString(strVa), "run_3_3");
  EXPECT_FALSE(pe->ReadU64(BASE + 0x5000));  // outside every section
}

// The exe's file and the program in memory: a dump of the running game is the latter, and must come through unchanged.
TEST(PeImage, LaysTheExeOutAsInMemoryAndTakesADumpAsItIs) {
  auto exe = OneSectionPe(0x140000000);
  Put<uint32_t>(exe, 0x80 + 24 + 56, 0x2000);       // SizeOfImage
  Put<uint32_t>(exe, 0x80 + 24 + 60, 0x200);        // SizeOfHeaders
  Put<uint32_t>(exe, 0x80 + 24 + 0xF0 + 8, 0x100);  // the section: shorter in memory than in the file
  std::fill(exe.begin() + 0x400, exe.end(), uint8_t{0x5A});
  std::vector<uint8_t> in_memory(0x2000, 0);
  std::copy_n(exe.begin(), 0x200, in_memory.begin());
  std::fill_n(in_memory.begin() + 0x1000, 0x100, uint8_t{0x5A});

  const auto folder = std::filesystem::temp_directory_path() / ("pes_exe_test_" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  std::filesystem::create_directories(folder);
  for (const auto& content : {exe, in_memory}) {
    const std::string path = os::Utf8Of(folder / "image");
    std::ofstream(os::PathOf(path), std::ios::binary).write(reinterpret_cast<const char*>(content.data()), std::streamsize(content.size()));
    std::string err;
    std::FILE* const file = pes::OpenInMemory(path, &err);
    ASSERT_TRUE(file) << err;
    std::vector<uint8_t> got(size_t(os::FileSize(file)));
    ASSERT_TRUE(os::SeekFile(file, 0));
    EXPECT_EQ(std::fread(got.data(), 1, got.size(), file), got.size());
    std::fclose(file);
    EXPECT_EQ(got, in_memory);
  }
  std::filesystem::remove_all(folder);
}

TEST(PeImage, RejectsNonPe) {
  std::string err;
  EXPECT_FALSE(pes::PeImage::Parse(std::vector<uint8_t>(64, 0), &err));
}

// motionNo indexes the game's motion name table (docs/re/pes-re-animselect.md
// 1), read from the user's own PES2021.exe.
TEST(ExeInstall, MotionNamesNameEveryBodyClip) {
  REQUIRE_INSTALL(pe, "PES21_ROOT not set");
  auto names = pes::MotionNames(*pe, vfs, &err);
  ASSERT_TRUE(names) << err;
  ASSERT_FALSE(names->empty());
  EXPECT_EQ(names->front(), "assistant_3_0_090_flag_gk");
  std::unordered_set<uint32_t> clips;
  for (const auto& path : vfs.List("common/anime/FoxAnim/Body/"))
    if (path.ends_with(".mtar")) {
      auto blob = vfs.Read(path, &err);
      auto mtar = pes::ParseMtar(*blob, &err);
      for (const auto& e : mtar->entries) clips.insert(e.nameHash);
    }
  EXPECT_EQ(names->size(), clips.size());
  for (const auto& n : *names) EXPECT_TRUE(clips.count(pes::StrCode32(n))) << n;
}
