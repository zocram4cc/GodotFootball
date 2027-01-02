// The point a man makes for the ball at. No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::ball_point {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

class Match {
 public:
  virtual Vec3 KeptPoint() = 0;                       // on the man's record, +0x1414, INF the point last given him
  virtual uint32_t ManOnTheBall() = 0;
  virtual bool BallWasPlayedThisTick() = 0;           // a pass of kind 1 to 3, or an event of kind 16
  virtual uint32_t SidesManForTheBall() = 0;
  virtual uint32_t AnalysisMan() = 0;                 // analysis +0x24838, OPEN
  virtual Vec3 Ball() = 0;                            // the analysis'
  virtual Vec3 BallNow() = 0;                         // the ball object's own
  virtual Vec3 BallVelocity() = 0;                    // metres a second, INF
  virtual float BallBearing() = 0;                    // the ball object's own
  virtual Vec3 BallAhead(int frames) = 0;
  virtual Vec3 Position(uint32_t player) = 0;
  virtual int KindOfCarrier(uint32_t player) = 0;     // 0x140A75BE0, OPEN
  virtual bool IsAKick(uint32_t player) = 0;          // the motion of his body
  virtual uint16_t Frame(uint32_t player) = 0;
  virtual uint16_t ContactFrame(uint32_t player) = 0;
  virtual float KickBearing(uint32_t player) = 0;     // 0x140638FB0, INF where the kick goes
  virtual uint32_t SidesOtherMan() = 0;               // 0x140A62690, OPEN
  virtual bool TeamFlag() = 0;                        // team +0x6E7, OPEN
  virtual float FpsAsFloat() = 0;
  virtual Vec3 Stepped(const Vec3& from, float heading, float length_m) = 0;
};

// `out` is written as PES writes it: first the kept point, then whatever replaces it.
void PointForTheBall(Match& match, Vec3& out, uint32_t man, bool looks, bool asks);

}  // namespace pes::ball_point
