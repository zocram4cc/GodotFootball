#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pes {

struct FpkEntry {
  std::string path;  // '/'-separated, drive prefix and leading '/' stripped
  uint32_t offset = 0, size = 0;
};

// Fox .fpk / .fpkd pack, parsed over an in-memory blob.
struct FpkArchive {
  std::vector<FpkEntry> entries;
  static std::optional<FpkArchive> Parse(std::span<const uint8_t> blob, std::string* error);
  // The .fox2 payload of an .fpkd, out of the blob it was parsed from: the member whose path ends ".fox2".
  std::optional<std::span<const uint8_t>> Fox2Member(std::span<const uint8_t> blob, std::string* error) const;
};

struct PackedFile {
  std::string path;
  std::vector<uint8_t> bytes;
};
// An .fpk of these, as Parse reads it.
std::vector<uint8_t> PackFpk(const std::vector<PackedFile>& members);

}  // namespace pes
