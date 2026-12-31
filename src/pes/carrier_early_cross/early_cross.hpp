// The thought of an early cross (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_early_cross {

struct Numbers {
  float opponent_within_m = 10;   // without the ball at his feet: the nearest opponent this close to it
  float near_the_ball_m = 2;      // and he himself not this close
  float short_of_the_goal_m = 5;  // the way up: as far as the goal less this, ...
  float way_angle_deg = 50;       // ... a cone this wide, ...
  float way_width_m = 5;          // ... and at least so wide
  float room_m = 3;               // where he runs to: so far around him, ...
  float room_angle_deg = 220;     // ... over this angle
};

inline constexpr Numbers kPes;

template <class Man>
void ThinkOfAnEarlyCross(Man& he, const Numbers& n = kPes) {
  if (!he.IsWhereToCrossFrom()) return;
  if (!he.HasTheBall() && !he.IsAnOpponentNearTheBall(n)) return;
  const bool way_up_is_free = he.IsTheWayUpFree(n);
  const bool has_room = he.HasRoomWhereHeRuns(n);
  if (way_up_is_free && has_room) return;  // run on first
  // Who crosses early: a team that wants it, or plays long; a man made for it.
  if (!(he.HisTeamWantsItEarly() || he.HasTeamOrderCentringTargets() || he.BuildsUpWithLongPasses() || he.HasPinpointCrossing() ||
        he.IsAnEarlyCrosser()))
    return;
  if (!he.FindsAManForTheCross()) return;
  if (!he.HasTheBall() && he.IsNearerTheBallThan(n.near_the_ball_m)) return;
  he.CrossEarly();
}

}  // namespace pes::carrier_early_cross
