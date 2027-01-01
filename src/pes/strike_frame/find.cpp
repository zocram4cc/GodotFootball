// 0x140587F40.
#include <cmath>

#include "../angles.hpp"
#include "match.hpp"
#include "numbers.hpp"

namespace pes::strike_frame {
namespace {

float Apart(float a, float b) { return std::abs(TurnFromTo(a, b)); }

}  // namespace

bool FindStrikeFrame(Match& match, int32_t& frames, int side) {
  frames = -1;
  const uint32_t man = match.Man();
  const float pressure = match.Pressure();
  const float value = man < kPlayers ? match.SoonestValue() : 0.0f;
  if (Apart(Wrapped(match.LineBearing() + 180.0f), match.Facing()) > kNumbers.most_turned_deg) return false;

  uint32_t other = match.ManOnTheBall();
  if (other >= kPlayers) other = match.PassedTo();
  if (other >= kPlayers) other = match.FirstToBeThere(side ^ 1);
  constexpr int kActionTen = 10, kActionEighteen = 18, kActionFour = 4;  // motions, OPEN
  if (other < kPlayers && match.Action(other) == kActionTen) return false;
  if (match.Check539D0()) return false;
  const float measure = match.BallMeasure();
  if (match.FpsAsFloat() * 60.0f * 60.0f / 1000.0f * measure > kNumbers.most_ball_kmh) return false;

  // The other side's first man, and when he is there: a team mate already striking must not be later than him.
  uint32_t theirs_frames = uint32_t(uint64_t(match.FirstValue(side ^ 1)));
  const uint32_t theirs = match.FirstMan(side ^ 1);
  const uint32_t mate = match.FirstMan(side);
  if (mate < kPlayers && mate != man) {
    const int action = match.Action(mate);
    if (match.IsKick(action) || match.IsReceive(action)) {
      const uint32_t mates = uint32_t(uint64_t(match.FirstValue(side)));
      if ((uint32_t(match.Fps()) >> 2) + uint16_t(mates) < uint32_t(uint16_t(theirs_frames))) return false;
    }
  }

  match.Prepare();
  if (theirs < kPlayers) {
    const uint16_t contact = match.ContactFrame(theirs);
    if (contact != 0) {
      const uint16_t frame = match.Frame(theirs);
      if (contact > frame) theirs_frames = uint16_t(contact - frame);
    }
    const int action = match.Action(theirs);
    if (action == kActionEighteen) {
      switch (match.ActionDetail(theirs)) {
        case 26: case 91: case 92: case 127: case 128: return false;
        default: break;
      }
    } else if (action == kActionFour && contact == 0 && match.BallMeasure() > 0.01f) {
      theirs_frames = uint16_t(uint32_t(match.Fps()) >> 3);
    }
  }

  const float head = match.BallHeading();
  const float line = Wrapped(match.LineBearing() + 180.0f);
  if (uint16_t(theirs_frames) > uint16_t(match.Fps())) {
    const float facing = match.Facing();
    if (!(kNumbers.sharp_deg <= Apart(facing, line)) && Apart(facing, head) > kNumbers.across_deg) return false;
  }
  const Vec3 drift = match.BallDrift();
  if (!(0.0f < std::sqrt(drift.y * drift.y + drift.x * drift.x + drift.z * drift.z))) match.SlowCourse();  // PES drops the answer
  const float course = match.Course();
  const Vec3 speed = match.BallVelocity();
  const float kmh = std::sqrt(speed.y * speed.y + speed.x * speed.x + speed.z * speed.z) * 3.6f;
  if (!(kNumbers.fast_ball_kmh > kmh) && match.AngleToBall(head) <= kNumbers.fast_ball_angle_deg) return false;

  uint8_t frame = uint8_t(match.FirstFrame());
  if (int8_t(frame) >= int(uint8_t(match.Frames()))) return false;
  int16_t skip = 0;
  do {
    const int at_frame = int8_t(frame);
    if (skip > 0) {
      --skip;
      continue;
    }
    const Vec3 at = match.BallAhead(at_frame);
    if (match.BoxLine() + kNumbers.past_box_line_m > std::abs(at.x)) continue;
    if (std::abs(at.z) > match.BoxHalfWidth()) continue;
    if (int(uint16_t(theirs_frames)) <= at_frame) return false;
    const float off = Apart(match.BearingTo(at), match.Facing());
    const int sector = !(kNumbers.front_deg <= off) ? 1 : !(kNumbers.side_deg <= off) ? 2 : kNumbers.back_deg <= off ? 4 : 3;
    if (match.Refused(value, at, at_frame, sector)) continue;
    const float to_ball = match.BearingTo(at);
    if (!(pressure <= kNumbers.pressed) && Apart(course, to_ball) > kNumbers.course_deg) continue;
    Kick kick{};
    if (match.Allows(at, at_frame, kick)) {
      frames = at_frame;
      return true;
    }
    if (kick.frames > 0 && uint32_t(kick.kind) <= 1) frames = at_frame;
    if (kick.kind != 1 && kick.kind != 4 && kick.kind != 10) continue;
    const int late = int(int64_t(match.FpsAsFloat() * kNumbers.late_s + 0.5f));
    if (kick.frames >= -late) continue;
    const int again = int(int64_t(match.FpsAsFloat() * kNumbers.late_s + 0.5f));
    skip = int16_t(uint16_t(0u - uint16_t(uint16_t(kick.frames) + uint16_t(again))));
  } while (int8_t(++frame) < int(uint8_t(match.Frames())));
  return false;
}

}  // namespace pes::strike_frame
