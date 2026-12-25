// Checked reads of PES's menu files, and the WESYS shell around them: shared by the readers of afp.hpp.
#pragma once

#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "pes/inflate.hpp"

namespace pes::afp {

// Every read is checked: the files are the user's, and packs replace them.
struct Bytes {
  std::span<const uint8_t> b;
  bool big = false;
  template <class T>
  T At(size_t o) const {
    if (o > b.size() || sizeof(T) > b.size() - o) throw std::runtime_error("an offset lies outside the file");
    T v = 0;
    for (size_t i = 0; i < sizeof(T); ++i) v = T(v | T(T(b[o + i]) << (8 * (big ? sizeof(T) - 1 - i : i))));
    return v;
  }
  uint8_t u8(size_t o) const { return At<uint8_t>(o); }
  uint16_t u16(size_t o) const { return At<uint16_t>(o); }
  uint32_t u32(size_t o) const { return At<uint32_t>(o); }
  std::span<const uint8_t> Cut(size_t o, size_t n) const {
    if (o > b.size() || n > b.size() - o) throw std::runtime_error("a block lies outside the file");
    return b.subspan(o, n);
  }
  std::string Text(size_t o) const {
    std::string s;
    for (; u8(o); ++o) s += char(u8(o));
    return s;
  }
};

// The object inside the file: WESYS-packed or plain, its offset at +8.
constexpr size_t kWesysBytes = 16;
inline std::vector<uint8_t> Unpack(std::span<const uint8_t> file) {
  std::vector<uint8_t> raw(file.begin(), file.end());
  if (file.size() > kWesysBytes && std::memcmp(file.data() + 3, WESYS_TAG, sizeof WESYS_TAG) == 0) {
    raw.clear();
    if (!Inflate(file.data() + kWesysBytes, file.size() - kWesysBytes, &raw)) throw std::runtime_error("the WESYS block is corrupt");
  }
  const uint32_t at = Bytes{raw}.u32(8);
  if (at > raw.size()) throw std::runtime_error("the object lies outside the file");
  raw.erase(raw.begin(), raw.begin() + at);
  return raw;
}

}  // namespace pes::afp
