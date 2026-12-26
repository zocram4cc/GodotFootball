// pes_match_program.hpp: the user's PES2021.exe laid into the process as the program PES runs.
#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pes_match_program.hpp"

namespace {

constexpr uint64_t kHeaders = 0x140000000, kCameraSettings = 0x14259CB98, kData = 0x14339B000, kDataFileBytes = 0x334800;
constexpr uint64_t kCounterSlot = 0x14252F428, kCounterSlotCopy = 0x15B960D10;  // kernel32's QueryPerformanceFrequency in both import tables

std::string Exe() {
  const char* root = std::getenv("PES21_ROOT");
  return root ? std::string(root) + "/PES2021.exe" : std::string();
}

template <typename T>
T At(uint64_t va) {
  T value;
  std::memcpy(&value, reinterpret_cast<const void*>(va), sizeof value);
  return value;
}

std::string Refusal(const std::string& path) {
  std::string why;
  EXPECT_FALSE(OpenProgram(path, why));
  return why;
}

std::string Written(const std::string& name, const std::vector<char>& bytes) {
  const std::string path = (std::filesystem::temp_directory_path() / name).string();
  std::ofstream(path, std::ios::binary).write(bytes.data(), std::streamsize(bytes.size()));
  return path;
}

TEST(PesMatchProgram, SaysThatTheFileIsMissing) {
  EXPECT_NE(Refusal("/nowhere/PES2021.exe").find("cannot be opened"), std::string::npos);
}

TEST(PesMatchProgram, SaysThatAFileIsNoProgram) {
  EXPECT_NE(Refusal(Written("pes_match_program_text", std::vector<char>(0x1000, 'x'))).find("is not a Windows program"), std::string::npos);
}

TEST(PesMatchProgram, RefusesAnotherVersion) {
  if (Exe().empty()) GTEST_SKIP() << "PES21_ROOT is not set";
  std::vector<char> head(0x1000);
  std::ifstream(Exe(), std::ios::binary).read(head.data(), std::streamsize(head.size()));
  uint32_t pe;
  std::memcpy(&pe, head.data() + 0x3C, sizeof pe);
  head[pe + 8] ^= 1;  // the build's time stamp
  EXPECT_NE(Refusal(Written("pes_match_program_other", head)).find("another version"), std::string::npos);
}

TEST(PesMatchProgram, LaysTheSectionsAtTheirAddressesAndBindsBothImportTables) {
  if (Exe().empty()) GTEST_SKIP() << "PES21_ROOT is not set";
  std::string why;
  ASSERT_TRUE(OpenProgram(Exe(), why)) << why;
  ASSERT_TRUE(MapProgram(kHeaders, ProgramBytes()));

  EXPECT_EQ(At<uint16_t>(kHeaders), 0x5A4D);  // MZ
  EXPECT_STREQ(reinterpret_cast<const char*>(kCameraSettings), "CAMERASETTINGS");
  EXPECT_EQ(At<uint64_t>(kData + kDataFileBytes), 0u);  // past what the file holds, Windows lays zeros
  *reinterpret_cast<uint32_t*>(kData) = 7;              // the program's variables are the process's own
  EXPECT_EQ(At<uint32_t>(kData), 7u);

  *reinterpret_cast<uint64_t*>(kCounterSlotCopy) = 0x6FFFFFEC1234;  // as a captured state brings it: the address Windows gave
  const std::vector<Import> imports = BindImports();
  const uint64_t mine = At<uint64_t>(kCounterSlot), copy = At<uint64_t>(kCounterSlotCopy);
  EXPECT_NE(mine, copy);
  std::vector<std::string> names_of_mine, names_of_copy, names_of_old;
  for (const Import& i : imports) {
    if (i.address == mine) names_of_mine.push_back(i.name);
    if (i.address == copy) names_of_copy.push_back(i.name);
    if (i.address == 0x6FFFFFEC1234) names_of_old.push_back(i.name);
  }
  const std::vector<std::string> counter{"QueryPerformanceFrequency"};
  EXPECT_EQ(names_of_mine, counter);
  EXPECT_EQ(names_of_copy, counter);
  EXPECT_EQ(names_of_old, counter);
}

}  // namespace
