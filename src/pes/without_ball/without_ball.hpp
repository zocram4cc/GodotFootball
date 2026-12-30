// What a man does without the ball while the other side has it: PES's rules. He decides nothing of his own: his side tells him, and with nothing told he
// marks or goes to his place. No address of PES's here.
#pragma once
#include "../pes_names.hpp"

namespace pes::without_ball {

using namespace pes::defence;  // PES's names of actions

struct Defender {
  int order;             // what his side tells him, kNothing nothing
  bool has_a_man;        // his side has given him a man to mark
};

inline int FieldManDefends(const Defender& he) {
  if (he.order != kNothing) return he.order;
  return he.has_a_man ? kMark : kBasePosition;
}

struct Goalkeeper {
  int order;
  bool free_kick_is_being_taken;
  bool last_ball_event_is_of_one;  // of a free kick,
  uint32_t ticks_since_it;         // so long ago
};

inline constexpr uint32_t kFreeKickWallTicks = 4;  // so long after a free kick is played he still stands as for it

inline int KeeperDefends(const Goalkeeper& he) {
  const bool free_kick = he.free_kick_is_being_taken || (he.last_ball_event_is_of_one && he.ticks_since_it <= kFreeKickWallTicks);
  if (he.order == kRealData) return kRealData;  // a replayed match says where he goes
  return free_kick ? kKeeperMoveForFreeKick : kKeeperBasePosition;
}

}  // namespace pes::without_ball
