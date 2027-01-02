// The empty state of a larger record (OPEN what it is): most of it 0, "255" and "24" for nobody, 80 entries of 11.
#pragma once
#include <cstdint>
#include <cstring>

namespace pes::lanes {

inline void ClearBig(uint8_t* record) {
  const auto put = [&](uint32_t at, uint64_t value, uint32_t bytes) { std::memcpy(record + at, &value, bytes); };
  struct Store {
    uint16_t at;
    uint8_t bytes;
    uint64_t value;
  };
  static constexpr Store kStores[] = {
      {0x0C, 4, 255}, {0x10, 4, 255}, {0x14, 4, 24}, {0x20, 8, 0},  {0x28, 1, 0},  {0x18, 8, 24}, {0x2C, 8, 0},   {0x34, 8, 0},
      {0x3C, 4, 0},   {0x40, 1, 0},   {0x44, 4, 0},  {0x48, 4, 4},  {0x4C, 2, 0},  {0x50, 4, 255}, {0x54, 4, 255}, {0x58, 4, 24},
      {0x5C, 8, 24},  {0x64, 8, 0},   {0x6C, 1, 0},  {0x70, 8, 0},  {0x78, 8, 0},  {0x80, 4, 0},  {0x84, 1, 0},   {0x88, 4, 0},
      {0x8C, 4, 4},   {0x90, 2, 0},   {0x3A8, 2, 0}, {0x04, 8, 0},  {0x00, 1, 0},  {0x98, 8, 255}, {0xA0, 1, 0},  {0xA4, 4, 255},
      {0xA8, 4, 255}, {0xAC, 4, 24},  {0xB0, 8, 24}, {0xB8, 4, 0},  {0xBC, 1, 0},  {0x94, 1, 1},  {0xC0, 8, 0},   {0xC8, 8, 0},
      {0xD0, 8, 0}};
  for (const Store& store : kStores) put(store.at, store.value, store.bytes);
  for (uint32_t i = 0; i < 80; ++i) {
    put(0xD8 + i, 0, 1);
    put(0x128 + 4 * i, 0, 4);
    put(0x268 + 4 * i, 11, 4);
  }
}

}  // namespace pes::lanes
