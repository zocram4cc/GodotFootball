#include "pes/usm.hpp"

#include <cstring>

namespace pes {
namespace {
constexpr size_t kChunkHead = 8;  // the name and the size, which does not count them
constexpr size_t kChunkFields = 8;
constexpr uint8_t kStreamData = 0;
uint32_t Be(const uint8_t* p, int n) {
  uint32_t v = 0;
  for (int i = 0; i < n; ++i) v = v << 8 | p[i];
  return v;
}
}  // namespace

std::optional<UsmVideo> ParseUsm(std::span<const uint8_t> file, std::string* error) {
  UsmVideo out;
  if (file.size() < kChunkHead || std::memcmp(file.data(), "CRID", 4) != 0) {
    *error = "not a USM file";
    return std::nullopt;
  }
  for (size_t at = 0; at + kChunkHead <= file.size();) {
    const uint8_t* chunk = file.data() + at;
    const size_t size = Be(chunk + 4, 4);
    if (size > file.size() - at - kChunkHead) {
      *error = "USM: a chunk runs past the end of the file";
      return std::nullopt;
    }
    const uint8_t* body = chunk + kChunkHead;
    std::vector<uint8_t>* to = !std::memcmp(chunk, "@SFV", 4) ? &out.picture : !std::memcmp(chunk, "@ALP", 4) ? &out.alpha : nullptr;
    if (to && size >= kChunkFields && body[7] == kStreamData) {
      const size_t from = body[1], padding = Be(body + 2, 2);
      if (from + padding > size) {
        *error = "USM: a chunk's data runs past its end";
        return std::nullopt;
      }
      to->insert(to->end(), body + from, body + size - padding);
    }
    at += kChunkHead + size;
  }
  return out;
}

}  // namespace pes
