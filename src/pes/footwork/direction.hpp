// Which way a man has to turn, as PES 2021 sorts it: ten directions, each with motions of its own. Nothing here knows PES's memory;
// pes_adapter.cpp does.
#pragma once
#include <cstdint>

namespace pes::footwork {

// PES's names, MOVEANGLE_L00 to MOVEANGLE_R180 (0x1425DD5C0). Left is a positive angle. Straight on and right about have a left and a right too, for
// the foot he does it with.
enum class Direction : int32_t { kLeft0, kLeft45, kLeft90, kLeft135, kLeft180, kRight0, kRight45, kRight90, kRight135, kRight180, kNone };

// Degrees.
struct Numbers {
  static constexpr int kSectors = 10;
  // Where each direction begins and ends, from right about over the right side to left about.
  float wide[kSectors + 1] = {-180, -157.5f, -112.5f, -67.5f, -22.5f, 0, 22.5f, 67.5f, 112.5f, 157.5f, 180};
  float narrow[kSectors + 1] = {-180, -170, -112.5f, -67.5f, -10, 0, 10, 67.5f, 112.5f, 170, 180};  // straight on and right about only if nearly so
  Direction of_sector[kSectors] = {Direction::kRight180, Direction::kRight135, Direction::kRight90,  Direction::kRight45, Direction::kRight0,
                                   Direction::kLeft0,    Direction::kLeft45,   Direction::kLeft90,   Direction::kLeft135, Direction::kLeft180};
  float holds_on = 5;  // so far beyond its ends he keeps the direction he has, so that he does not waver
};
inline constexpr Numbers kPes;

// turn from -180 to 180.
Direction DirectionOf(float turn, Direction now, bool narrow, const Numbers& = kPes);

// The gait of an order: PES counts from 1 there, and 5 and everything else is none.
int GaitOfOrder(int ordered);

}  // namespace pes::footwork
