#pragma once

// The user's PES2021.exe, read as a PE image: virtual address -> file bytes
// through the section table. Tables the game keeps in code are read from it at
// run time (docs/re: addresses), never transcribed.

#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "pes/vfs.hpp"

namespace pes {

class PeImage {
 public:
  static std::optional<PeImage> Parse(std::vector<uint8_t> file, std::string* error);
  static std::optional<PeImage> Open(const std::string& path, std::string* error);
  std::optional<uint64_t> ReadU64(uint64_t va) const;
  std::string ReadCString(uint64_t va) const;  // empty when unmapped
  bool ReadVa(uint64_t va, size_t n, uint8_t* out) const;
  uint64_t ImageBytes() const { return image_bytes_; }  // SizeOfImage: what the program takes in memory
  // The program as it lies in memory: the headers and each section at its address, zero where the file holds nothing.
  bool WriteAsInMemory(std::FILE* to) const;

 private:
  struct Section { uint64_t va, size, raw, room; };  // size: the bytes in the file; room: the bytes in memory
  // Reads n bytes at a file offset; a buffer in tests, the file on disk otherwise
  // (the exe is ~460 MB; a table needs a few KB of it).
  using Reader = std::function<bool(uint64_t offset, size_t n, uint8_t* out)>;
  static std::optional<PeImage> FromReader(Reader read, std::string* error);
  Reader read_;
  std::vector<Section> sections_;
  uint64_t base_ = 0, image_bytes_ = 0, header_bytes_ = 0;
};

// The program as it lies in memory (file offset = address - 0x140000000), from PES2021.exe as it is on disk, or from a dump of the running game
// (tools/pes21_import/dump_image.py), which is that already: it has the exe's headers and is SizeOfImage long, which the exe's file is not.
// tools/pes21_import/pes_image.py reads both by the same rule. nullptr with `error`: it is neither.
std::FILE* OpenInMemory(const std::string& path, std::string* error);

// The motion name table: entry motionNo names that body clip. Its length is the
// number of body clips in the install's mtars.
std::optional<std::vector<std::string>> MotionNames(const PeImage& exe, const PesVfs& vfs, std::string* error);

}  // namespace pes
