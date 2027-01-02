// The zone of a place as a side sees it (0x140A510F0), with the lines moved to keep it where it was.
#pragma once

#include <cstdint>

namespace pes::place_zone {

enum Zone : int32_t {
  kPastTheirMiddle = 0,  // ahead of the middle of the other side's lines
  kAhead = 1,            // inside, ahead of the dividing line (0x140A513A0)
  kWide = 2,
  kShort = 3,            // inside, short of it
  kBehindOurLine = 4,
};

struct Lines {
  float their_front, their_back;  // the other side's two (analysis)
  float our_back;
  float inner_width;              // of the pitch, across
};

class Match {
 public:
  virtual float DividingLine() = 0;  // 0x140A513A0, asked only for a place inside
 protected:
  ~Match() = default;
};

Zone ZoneOf(Match& match, const Lines& lines, int8_t forward, float x, float z, int32_t was);

}  // namespace pes::place_zone
