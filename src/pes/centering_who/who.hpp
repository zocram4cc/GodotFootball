// Which post a man runs for when a cross is coming, if any (0x140617CA0). Men are 0..21, eleven a side. x runs towards the goals, z across.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../runs/memory.hpp"
#include "../team_shape.hpp"

namespace pes::centering_who {

using runs::Ranked;
using shape::Vec3;

// The men of both sides with their values, as 0x140A79640 sorts them.
struct Marks {
  std::array<Ranked, 22> men;
  std::array<uint8_t, 2> count;
  std::array<uint8_t, 22> ranks;
};
static_assert(offsetof(Marks, count) == 0xB0 && offsetof(Marks, ranks) == runs::kRanksOfMen);

struct Field {
  float ball_x, ball_z;
  float half_length, half_width, goal_half_width;
  bool ball_deep;  // in the side's attacking box, by its length
};

// What is asked of PES. Each answer is asked for when PES asks for it.
class Match {
 public:
  virtual int32_t WayOf(uint32_t man) = 0;                         // 0x140619000: the spot he is for (0 near post, 2 far post, 5 none)
  virtual Vec3 Position(uint32_t man) = 0;                         // 0x140A48A10
  virtual bool OnPitch(uint32_t man) = 0;
  virtual bool MaySetOff(uint32_t man) = 0;                        // 0x1405A4830
  virtual float PlaceAheadZ(uint32_t man) = 0;                     // 0x140596C30: where he is to be, across
  virtual bool RunningInFor(uint32_t man, int32_t way) = 0;        // the centering-get run, noted for that spot
  virtual bool RecordSaysSo(uint32_t man) = 0;                     // 0x140A489F0, 0x140A580A0 >= 9
  virtual int32_t Role(uint32_t man) = 0;
  virtual bool FarPostMan(uint32_t man) = 0;                       // 0x14061B660
  virtual int32_t AboutTheBall(bool positive_z, int32_t side, int i) = 0;  // the analysis' list of men for that side of the pitch
  virtual void Sort(Marks& marks) = 0;                             // 0x140A79640
 protected:
  ~Match() = default;
};

// 0 near post, 2 far post, 5 not him. `listed` are the four men the run has already picked.
int32_t WhichSpot(Match& match, const Field& field, int32_t side, uint32_t player, const uint32_t* listed, Marks& marks);

}  // namespace pes::centering_who
