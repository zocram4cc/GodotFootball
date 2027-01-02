// Does a man think for himself this time (0x14210E200, asked by 0x142110C90)? Not when a user holds him without the record's flag, nor in most
// stoppages, and the goalkeeper only when the ball concerns him. No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::brain_gate {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

class Match {
 public:
  virtual bool IsOnThePitch() = 0;
  virtual bool IsHeldWithoutLeave() = 0;  // a cursor record names him with its flag clear, and he has no leave of his own (+0x14)
  virtual int Phase() = 0;                // the match's +0x1168
  virtual int Play() = 0;                 // +0x116C; 1: in play
  virtual int Stoppage() = 0;             // +0x1554
  virtual bool TeamBars() = 0;            // the team block's +0x6A4 for his number (OPEN)
  virtual bool IsLateInAKick() = 0;       // a kick's motion past its moment
  virtual bool EventLetsPlay() = 0;       // the latest event's +0x2D (OPEN)
  virtual void Report(int play) = 0;      // handed to 0x1405CE4E0 when the caller asks for it
  virtual bool MatchFlag() = 0;           // +0x11B2 (OPEN)
  virtual bool IsCalledForStoppage() = 0; // 0x140A3C8F0
  virtual uint32_t NamedTaker() = 0;      // +0x173C
  virtual int SetPieceState() = 0;        // +0x11D4
  virtual uint32_t SetPieceMan() = 0;     // +0x11C8
  virtual bool SideIsUsers() = 0;         // 0x140A55D40 (OPEN)
  virtual bool UserLetsHim() = 0;         // 0x14062AEC0 (OPEN)
  virtual uint32_t Carrier() = 0;
  virtual bool MotionReceives() = 0;      // 0x140A6E5E0 (OPEN)
  virtual uint32_t TeamsManForTheBall() = 0;
  virtual int Role() = 0;                 // 0: goalkeeper
  virtual bool MotionHoldsKeeper() = 0;   // bit 5 of the motion's +8 (OPEN)
  virtual bool AnalysisFlagsHisSide() = 0;  // +0x251FA + side (OPEN)
  virtual float BallWord() = 0;           // 0x140A57800's +4 (OPEN)
  virtual float BallAcross() = 0;         // signed
  virtual float BallUp() = 0;
  virtual float PitchBoxLine() = 0;
  virtual float PitchBoxHalfWidth() = 0;
  virtual bool MotionWakesKeeper() = 0;   // 0x140A6E3F0, or motion 0x44
};

bool Thinks(Match& m, uint32_t player, bool report, const Numbers& n);

}  // namespace pes::brain_gate
