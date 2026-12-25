// PES's memory as every part of pes_match reads it: at the addresses it had in the game, in the layouts its compiler gave it.
#pragma once
#include <cstdint>
#include <cstring>
#include <string_view>

// PesState::gpr, in the CPU's order.
enum Register { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9 };

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}
template <class T>
void Store(uint64_t va, const T& v) {
  std::memcpy(reinterpret_cast<void*>(va), &v, sizeof v);
}
inline const char* Text(uint64_t va) { return reinterpret_cast<const char*>(va); }
inline uint8_t* Bytes(uint64_t va) { return reinterpret_cast<uint8_t*>(va); }

// What a std::string of MSVC's at `at` holds: the text in place while its capacity is below 16, else a pointer to it; then size and capacity.
inline std::string_view MsvcString(uint64_t at) {
  constexpr uint64_t kSize = 0x10, kCapacity = 0x18, kInPlaceBelow = 0x10;
  return {Text(At<uint64_t>(at + kCapacity) < kInPlaceBelow ? at : At<uint64_t>(at)), At<uint64_t>(at + kSize)};
}

// A node of MSVC's std::map: its links, whether it is the end, and where its key and value start.
constexpr uint64_t kNodeLeft = 0x00, kNodeParent = 0x08, kNodeRight = 0x10, kNodeIsNil = 0x19;
