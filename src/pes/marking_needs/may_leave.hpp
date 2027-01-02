// Whether a man may leave the opponent he marks for another one (0x140526890).
#pragma once
#include <cstdint>

#include "other_marker.hpp"

namespace pes::marking_needs {

struct Body {  // of a man: where he is and what he runs, metres and metres a frame
  float x, z, run_x, run_z;
};

// "cur" is the opponent he has, "him" the one he is offered; men are 0 to 21, places 0 to 10.
struct LeaveQuestions {
  virtual bool MayGo() = 0;             // 0x14052EAB0, with his place's cooldown and counter
  virtual bool TeamGoesWider() = 0;     // the team's byte at +0xA53C; OPEN what it is
  virtual int32_t Level() = 0;          // the team's match level, held to 0..2 in restart kind 5
  virtual bool Asks13() = 0;            // 0x140A63950 with 13; OPEN
  virtual int32_t RestartKind() = 0;    // 0 in open play
  virtual Near NearestToCurrent(int rank) = 0;
  virtual int32_t PlaceKind(uint32_t place) = 0;  // 0: INF the keeper
  virtual bool BodyBusy(uint32_t mate) = 0;       // 0x140529D30 on what his body does
  virtual bool StaysUpAtRestart(uint32_t mate) = 0;  // the team's man who stays up, or a place of the shape's bit set
  virtual float Forward() = 0;                   // +1 or -1: the way the side plays
  virtual Body Of(uint32_t man) = 0;
  virtual bool HeldElsewhere(uint32_t place) = 0;  // the marking's float at +0x1D34 is not 0, or the team's word at +0xB88C is set
  virtual int32_t Marks(uint32_t place) = 0;       // the opponent's place, or 255
  virtual uint32_t Opponent(uint32_t place) = 0;   // that place's number
  virtual int32_t FramesIn(float seconds) = 0;
  virtual bool Threat(uint32_t opponent) = 0;      // 0x14052C440
  virtual float BoxLine() = 0;                     // the field's +0x18; INF the front line of the penalty area
  virtual float BoxHalfWidth() = 0;                // the field's +0x1C; INF
  virtual bool PlaceHeldBack() = 0;                // the team's byte at +0xB8C4 of his place
  virtual float SideLineOfCurrent() = 0;           // the analysis' float of this side at +0x3C; OPEN which line
  virtual bool BallFreshlyChanged(uint32_t seconds) = 0;  // the match's frames with the ball are under so many seconds
  virtual float SideLineOfNew() = 0;               // the analysis' float of this side at +0x44; OPEN which line
  virtual float BallAcross() = 0;                  // the analysis' float at +0x24834; INF the ball's z
  virtual bool SomebodyWaits(uint32_t& waiting) = 0;  // the man the caller keeps waiting for him, if there is one
  virtual void Asks14() = 0;                          // 0x140A63950 with 14; the answer is not used
  virtual bool ComesBefore(uint32_t waiting) = 0;     // 0x14052A820: this man before the waiting one
  virtual bool RunsCross(uint32_t waiting) = 0;       // 0x140A900E0: his way to cur crosses the waiting man's way to him
};

bool MayLeaveHisMan(LeaveQuestions& q, const Numbers& n, uint32_t cur, uint32_t man, uint32_t him);

}  // namespace pes::marking_needs
