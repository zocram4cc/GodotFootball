// What the keeper does with his hands to a ball coming (0x140586A10, asked by 0x1421139A0): catch, punch, or neither yet. No address of PES's
// here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::keeper_hands {

enum class Hands : int { kCatch = 0x43, kPunch = 0x44, kNeither = 0x46 };

class Match {
 public:
  virtual float BallKmh(int frame) = 0;
  virtual float CatchingAbility() = 0;             // his byte +0x22
  virtual float ReachAbility() = 0;                // his byte +0x31
  virtual Vec3 SpotOfTheEvent() = 0;               // 0x140A6CBD0 of the latest event (OPEN)
  virtual Vec3 Place() = 0;
  virtual float Setting() = 0;                     // the setting's +0x20, asked when needed
  virtual void AskSetting() = 0;
  virtual int SinceEvent() = 0;                    // ticks
  virtual int EventSide() = 0;                     // of the latest event
  virtual float BallCourse(int frame) = 0;
  virtual float BearingOfTheAnalysis() = 0;        // analysis +0x247D4 + player * 4 (OPEN)
  virtual float Facing() = 0;
  virtual Vec3 BallAt(int frame) = 0;
  virtual float Turn(float from, float to) = 0;
  virtual float KmhNow() = 0;                      // his speed in all directions
  virtual bool MotionForbids() = 0;                // 0x140A6E450 of his motion
  virtual float Course() = 0;                      // of his velocity
  virtual float BearingToTheBall(const Vec3& at) = 0;
  virtual float Fps() = 0;
};

// `wait` is set to the ticks he must still wait, if he must.
Hands Choose(Match& m, int side, int frame, int& wait, const Numbers& n);

}  // namespace pes::keeper_hands
