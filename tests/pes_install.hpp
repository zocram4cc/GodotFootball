#pragma once

#include <gtest/gtest.h>

#include <cstdlib>
#include <optional>
#include <string>

#include "pes/exe.hpp"
#include "pes/vfs.hpp"

namespace pestest {

// The user's PES2021.exe under PES21_ROOT, opened once per program. The caller has checked that an install is set.
inline const std::optional<pes::PeImage>& InstallExe(std::string* error) {
  static std::string why;
  static const std::optional<pes::PeImage> exe = pes::PeImage::Open(std::string(std::getenv("PES21_ROOT")) + "/PES2021.exe", &why);
  *error = why;
  return exe;
}

}  // namespace pestest

// The set-up of a test that reads the user's install. Each declares `root` and `err` for what the test loads next, skips with `why`
// when no install is set, and fails with the loader's message when a part of it does not open.

#define REQUIRE_INSTALL_ROOT(why)               \
  const char* root = std::getenv("PES21_ROOT"); \
  if (!root) GTEST_SKIP() << why;               \
  std::string err

// The exe, as `exe`.
#define REQUIRE_INSTALL_EXE(exe, why)          \
  REQUIRE_INSTALL_ROOT(why);                   \
  const auto& exe = pestest::InstallExe(&err); \
  ASSERT_TRUE(exe.has_value()) << err

// The mounted archives, as `vfs`.
#define REQUIRE_INSTALL_VFS(why) \
  REQUIRE_INSTALL_ROOT(why);     \
  pes::PesVfs vfs;               \
  ASSERT_TRUE(vfs.Mount(root, &err)) << err

// Both.
#define REQUIRE_INSTALL(exe, why) \
  REQUIRE_INSTALL_EXE(exe, why);  \
  pes::PesVfs vfs;                \
  ASSERT_TRUE(vfs.Mount(root, &err)) << err
