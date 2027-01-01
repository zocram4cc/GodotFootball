// See room.hpp.
#include "room.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::room_on_line {
namespace {

float Flat(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dz * dz + dx * dx);
}

// The room past him on the stretch from the point as far as the record reaches towards the target.
void Weigh(Match& match, const Case& c, Record& record, Places& p) {
  p.kept = p.ahead;
  p.along = c.point;
  match.Move(p.along, match.Bearing(c.point, c.target), record.reach);
  float t = -1.0f;
  p.near = Vec3{0.0f, 0.0f, 0.0f};
  if (!match.Foot(t, c.point, p.along, p.kept)) return;
  if (0.0f > t) return;
  const float s = t < 1.0f ? t : 1.0f;
  p.near = Vec3{(p.along.x - c.point.x) * s + c.point.x, 0.0f, (p.along.z - c.point.z) * s + c.point.z};
  float beside = 1.0f;
  if (!(t <= 1.0f)) {
    // Past the end of the stretch: only how far aside of the heading he is counts.
    const float off = match.OffRecordHeading(match.Bearing(p.near, p.kept));
    beside = 0.0f;
    if (kBesideFrom_deg < off) beside = off < kBesideAll_deg ? (off - kBesideFrom_deg) / kBesideFrom_deg : 1.0f;
  }
  float along = Flat(c.point, p.near);
  const float past = Flat(p.kept, p.near);
  if (kTooShort_m > along) return;
  float short_of = along - 1.0f;
  along *= kShare;
  short_of = short_of > 0.0f ? short_of : 0.0f;
  short_of *= short_of;
  short_of *= kShortShare;
  along = along < short_of ? along : short_of;
  if (!c.keep_width) {
    beside *= beside;
    along *= beside;
  }
  if (!(record.extra <= 1.0f)) along *= record.extra + 1.0f;
  float room = past - 1.0f;
  room = room > 0.0f ? room : 0.0f;
  room /= along;
  room *= kPerCent;
  if (!(record.room <= room)) record.room = room;
}

}  // namespace

void Narrow(Match& match, const Case& c, const Opponent& him, Record& record, Places& p) {
  const float apart = match.Apart(c.point, him.at);
  float share = 0.0f;
  if (!(kNear_m >= apart)) share = !(apart >= kFar_m) ? (apart - kNear_m) / kSpan_m : 1.0f;
  const uint32_t lead = uint32_t(int64_t(float(c.frames) * share));
  const float frames = float(lead);
  p.ahead = Vec3{frames * him.velocity.x + him.at.x, frames * him.velocity.y + him.at.y, frames * him.velocity.z + him.at.z};

  float off = match.Bearing(c.other, him.at);
  if (!(0.0f <= off)) off = off + kTurn;
  else if (!(off < kTurn)) off = off - kTurn;
  off -= record.heading;
  if (!(std::fabs(off) <= kHalfTurn)) off -= (0.0f <= off ? 1.0f : -1.0f) * kTurn;
  if (std::fabs(off) > kInFront_deg) return;

  p.along = c.point;
  const float length = record.reach - kLaneShort_m + kLaneLength_m;
  match.MoveAlongRecord(p.along, kLaneStart_m);
  match.MoveBack(p.along, kLaneLength_m);
  if (match.InLane(him.at, p.along, record.heading, kLaneWidth_m, length, kLaneLength_m)) {
    record.room = 0.0f;
    return;
  }

  float t = 0.0f;
  if (match.Foot(t, c.point, c.target, him.at) && !(t <= 0.0f) && !(1.0f < t)) {
    // He stands beside the line: too near it, and where he is going takes the room away altogether.
    const Vec3 foot{c.point.x + (him.at.x - c.point.x) * t, 0.0f, c.point.z + (him.at.z - c.point.z) * t};
    const float going = Flat(p.ahead, foot);
    const float from_point = match.Apart(c.point, p.ahead);
    const float width = him.action - kWiderFrom <= kWiderSpan ? kWiderWidth_m : kWidth_m;
    if (!(from_point <= kOnLine_m) && !(width <= going)) {
      record.room = 0.0f;
      return;
    }
  }
  Weigh(match, c, record, p);
}

}  // namespace pes::room_on_line
