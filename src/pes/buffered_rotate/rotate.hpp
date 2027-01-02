// Rotating a list of 8-byte entries with a side room (the C++ library's buffered rotate, as PES's build holds it). No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::buffered_rotate {

// [first, mid, last) -> [mid, last) then [first, mid); returns where the old first now is.
// `Room` is the side room: it tells what it holds at most, takes a range, and gives back its bytes.
template <class Room>
uint64_t Rotate(uint64_t first, uint64_t mid, uint64_t last, int64_t count_front, int64_t count_back, Room& room) {
  if (count_front == 0 || count_back == 0) return first + uint64_t(count_back) * 8;
  if (count_front <= count_back && count_front <= room.Holds()) {
    room.Take(first, mid);
    room.Move(mid, last, first);
    return room.PutBefore(last);
  }
  if (count_back <= room.Holds()) {
    room.Take(mid, last);
    room.MoveBytes(last - (mid - first), first, mid - first);
    return first + room.PutAt(first);
  }
  if (first == mid) return last;
  if (mid == last) return first;
  return room.RotateWithout(first, mid, last);
}

}  // namespace pes::buffered_rotate
