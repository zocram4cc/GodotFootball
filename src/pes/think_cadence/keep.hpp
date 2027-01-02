// A frame without a think: whether what he was told last still goes, and how a man who is held back slows. PES's rules; no address of PES's here.
#pragma once
#include <cstdint>

#include "../pes_names.hpp"
#include "numbers.hpp"

namespace pes::think_cadence {

using namespace pes::defence;  // PES's names of actions and motions

struct Going {
  int action;                 // what he is doing
  int8_t motion;              // the motion his body is in
  int frame, contact_frame;   // of that motion
  bool pre_save_is_set;       // INF: the flag a keeper's preparation for a save sets
};

// Whether his motion still belongs to what he was told to do. A pass or a shot is never carried on; a keeper's kick, throw or save only while he is at it.
inline bool StillAtIt(const Going& he) {
  switch (he.action) {
    case kPlayLongPass:
    case kPlayCross:
    case kPlayEarlyCross:
    case kClear:
    case kPlayShortPass:
    case kPlayLayOff:
    case kPlayThroughPass:
    case kPlayShot:
    case kPlaySwitchOfPlay: return false;
    case kKeeperPuntKick: return he.motion == kKeeperPunt && he.frame < he.contact_frame;
    case kKeeperThrowing:
    case kKeeperThrowingThrough: return he.motion == kKeeperThrowPass && he.frame < he.contact_frame;
    case kKeeperCatches: return he.motion == kKeeperCatch;
    case kKeeperPunches:
    case kKeeperPunchesFar: return he.motion == kKeeperPunch;
    case kKeeperDeflects: return he.motion == kKeeperDeflect;
    case kKeeperBlocks:
    case kKeeperBlocksLate: return he.motion == kKeeperBlock;
    case kKeeperPreSaveOperation: return !he.pre_save_is_set || he.motion == kKeeperPreJump;
    default: return true;
  }
}

// How fast a man held back may still go after so many frames: the pace of his last order, 0 to 3 and over, brought down.
// `ticks_a_second` is asked each time, as PES asks it.
template <class Rate>
int HeldBackPace(int pace, uint32_t age, Rate&& ticks_a_second, const Numbers& n = kPes) {
  if (age < uint32_t(int64_t(ticks_a_second() * n.held_back_slows_after_s + 0.5f))) return pace;
  const int most = age < uint32_t(int64_t(ticks_a_second() * n.held_back_slows_more_after_s + 0.5f)) ? 2 : 1;
  return pace > most ? most : pace;
}

}  // namespace pes::think_cadence
