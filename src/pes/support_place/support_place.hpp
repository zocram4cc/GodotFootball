// Small rules the support for the man on the ball is built from: how near everybody is to a place, which way a man counts as looking, where he counts as
// standing, and whether a point lies in a drawn zone.
#pragma once
#include <cstdint>

namespace pes::support_place {

// The value of one place of PES's map. Layers 0 to 11 are one team man by man and 12 to 23 the other; the layers from kAll... on are sums made on reading.
enum SummedLayer : int { kAllOfFirstTeam = 33, kAllOfSecondTeam = 34, kThreeLayersFrom24 = 35, kFiveLayersFrom27 = 36 };  // the last two: OPEN
float MapValue(const float* map, uint16_t column, uint16_t row, int layer);

// Which way a man looks, for those who judge a place to support him.
struct Heading {
  float body_degrees;    // where his body faces
  float wanted_degrees;  // where the move he has begun turns him
  bool turning;          // the move has a turn
  uint16_t frame, frames;  // of that move
};
// His body's heading; once a quarter of a turn of more than 10 degrees is done, already the heading he turns to.
float LooksTowards(const Heading& man);

// A dead ball's taker is read by another number of his (the caller has it).
struct Restart {
  int play;  // 2 and 3: the ball is not in play
  int step;  // of play 2
  int kind;  // of play 3
};
bool TakerHasHisOwnLook(const Restart& restart);

// 0 or 1: one of the two elevens; -1 is nobody's (PES counts it with the first).
int TeamOfMan(int man);

// A wish about support (there are three, what sets them is unknown) is dropped while the ball is above 1.5 m.
bool WishHolds(int which, float ball_height_metres);

// A zone of the pitch, as the carrier's plan draws them.
enum ZoneShape : int { kRectangle = 0, kCircle = 1, kRingSector = 2 };
struct Point {
  float x, y, z;
};
bool InRectangle(const Point& centre, float length_x, float width_z, const Point& point);  // the edges are outside
float SquaredDistance(const Point& point, const Point& centre);
bool InCircle(float squared_distance, float radius);
bool BeyondRing(float squared_distance, float outer_radius);
bool OutsideHole(float squared_distance, float inner_radius);  // on the edge is outside the hole
bool InSector(float off_middle_degrees, float width_degrees);

}  // namespace pes::support_place
