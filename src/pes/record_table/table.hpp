// A table of 4389 records of 912 bytes (OPEN what they are; 0x1406AF... asks it). Each record counts its own lists and points at their entries.
// No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::record_table {

inline constexpr uint32_t kRecords = 4389;
inline constexpr uint64_t kRecordBytes = 912;
inline constexpr float kWholeSpeed = 1.0f, kFramesPerSecondOfData = 60.0f;

// Frames for a way of n, there and back, at a speed (1 when none is given).
inline uint32_t Frames(int32_t n, float speed, float fps) {
  float x = float(n);
  x += x;
  x /= speed;
  x *= fps / kFramesPerSecondOfData;
  x += 0.5f;
  return uint32_t(int32_t(x));  // OPEN: cvttss2si's answer for what does not fit
}

}  // namespace pes::record_table
