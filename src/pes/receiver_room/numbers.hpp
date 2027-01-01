// The numbers of the table of receivers (0x14069A500), each PES's own.
#pragma once

namespace pes::receiver_room {

struct Numbers {
  float least_lead_s = 0.2f;      // how far ahead everybody is carried on by his movement, at least
  float room_least_m = 2.0f;      // the nearest ring around a receiver, near one end; twice this near the other
  float second_ring = 1.3f;       // the second ring: the first and 1.3 times it more
  float third_of_half = 3.0f;     // the ramp between the rings runs between thirds of the half's length
  float close_none_m = 2.0f;      // an opponent this near the man on the ball is not carried on at all
  float close_all_m = 5.0f;       // and from here wholly
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::receiver_room
