// When the man can strike the ball on its way through the box: the first frame that PES's rules allow. No address of PES's here.
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::strike_frame {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

struct Kick {  // what 0x1406B4580 says of a kick it allows or refuses
  int32_t kind, frames;
};

class Match {
 public:
  virtual uint32_t Man() = 0;
  virtual float Pressure() = 0;                 // 0x140477130 of him, OPEN
  virtual float SoonestValue() = 0;             // his value in the analysis' list of all men
  virtual float LineBearing() = 0;              // analysis +0x247D4 for him, INF
  virtual float Facing() = 0;
  virtual uint32_t ManOnTheBall() = 0;
  virtual uint32_t PassedTo() = 0;
  virtual uint32_t FirstToBeThere(int other) = 0;  // of the other side, analysis +0x2470C
  virtual int Action(uint32_t player) = 0;
  virtual int ActionDetail(uint32_t player) = 0;   // +0x34 of his motion
  virtual uint16_t Frame(uint32_t player) = 0;
  virtual uint16_t ContactFrame(uint32_t player) = 0;
  virtual bool Check539D0() = 0;                // OPEN
  virtual float BallMeasure() = 0;              // 0x140A57650
  virtual float BallHeading() = 0;
  virtual Vec3 BallDrift() = 0;                // 0x140A57450 through 0x14046F230, OPEN
  virtual Vec3 BallVelocity() = 0;
  virtual Vec3 BallAhead(int frames) = 0;
  virtual bool IsKick(int action) = 0;          // 0x140A6E340
  virtual bool IsReceive(int action) = 0;       // 0x140A6E5E0
  virtual float FirstValue(int side) = 0;       // analysis +0x24840, a side's first man
  virtual uint32_t FirstMan(int side) = 0;
  virtual float FpsAsFloat() = 0;
  virtual int Fps() = 0;
  virtual void Prepare() = 0;                   // builds the two records 0x1406B4580 is handed
  virtual float Course() = 0;                   // his course at the slow speed, metres a tick
  virtual float SlowCourse() = 0;
  virtual float AngleToBall(float heading) = 0; // 0x140481B00 of his facing
  virtual int FirstFrame() = 0;                 // 0x1405082A0
  virtual int Frames() = 0;                     // 0x140508280
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float BearingTo(const Vec3& to) = 0;  // from where he stands
  virtual bool Refused(float value, const Vec3& at, int frame, int sector) = 0;  // 0x1405912D0
  virtual bool Allows(const Vec3& at, int frame, Kick& kick) = 0;               // 0x1406B4580
};

// Writes the frame into `frames` (-1 when there is none) and answers whether PES's rule allowed the kick.
bool FindStrikeFrame(Match& match, int32_t& frames, int side);

}  // namespace pes::strike_frame
