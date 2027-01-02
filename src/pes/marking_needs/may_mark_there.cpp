#include "may_mark_there.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

// How far from where he is wanted the man still goes: the zone's number, wider or narrower by his line.
float StartingReach(ThereQuestions& q, const Numbers& n, float reach, int32_t line, int32_t up) {
  if (uint32_t(q.Asks62180()) <= 1) {
    const bool widest = line != 0 && (up != 0 || q.IsStaysUp()) && !q.Is4B48() && line == 2 && q.Asks529430() >= 3;
    reach *= widest ? n.reach_widest : n.reach_wider;
  }
  if (q.TeamCut()) reach *= n.reach_cut;
  return reach;
}

// Restart kind 2: a man who is not at the back only takes an opponent near his own place.
bool NearHisPlace(ThereQuestions& q, const Numbers& n, int32_t line, bool& spot_side) {
  if (line != 0 && q.OtherDoes23()) {
    const float way = q.Forward(), to = way * q.OtherRunX(), line_x = q.BoxLine();
    if (to > way * q.SpotX() - n.restart_2_spot_m || to > (0.0f - line_x) * n.restart_2_share / n.whole + line_x) spot_side = true;
  }
  const Spot him = q.Him();
  const float extra = q.IsNamed() ? n.restart_2_named_m : 0.0f;
  const float z = him.z - q.PlaceZ(), x = him.x - q.PlaceX(), reach = extra + n.restart_2_reach_m;
  return !(z * z + x * x > reach * reach);
}

// 0 inside the box's width, 1 well outside it.
float BallWide(ThereQuestions& q, const Numbers& n) {
  const float at = std::fabs(q.BallZ()), half = q.BoxHalfWidth();
  const float from = half - n.wide_ramp_m, to = half + n.wide_ramp_m;
  if (from >= at) return 0.0f;
  if (at >= to) return 1.0f;
  return (at - from) / (to - from);
}

}  // namespace

bool MayMarkThere(ThereQuestions& q, const Numbers& n, bool lone) {
  if (q.HeIsWideOutlet()) return true;
  q.ReadTeam();
  const int32_t line = q.Line(), up = q.Up();
  const float reach_at_first = q.ZoneReach();
  float reach = StartingReach(q, n, reach_at_first, line, up);
  const int32_t raw_restart = q.RestartRaw();
  q.ReadHim();
  const bool flag = q.Flag529E50();
  float wide = flag ? BallWide(q, n) : 0.0f;

  bool spot_side = false;
  if (raw_restart == 2 && !NearHisPlace(q, n, line, spot_side)) return false;

  q.ReadMan();
  if (q.ManInRecord()) {
    const Spot man = q.Man(), him = q.Him();
    const float z = man.z - him.z;
    if (std::fabs(z) > n.record_across_m) return false;
    const float y = man.y - him.y, x = man.x - him.x;
    if (y * y + x * x + z * z > n.record_m2) return false;
  }

  if (!lone && !spot_side) {
    const float forward_line = q.Line62ACF0(), way = q.Forward(), back = way * q.BackLineX();
    float depth = q.TeamDepth8770() + (back - q.TeamDepth875C());
    if (line == 0) {
      depth = back;
    } else if (line == 2 && forward_line > depth + reach && !q.Is4B48()) {
      depth = forward_line;
      reach = 0.0f;
    }
    const bool threat = q.Threat();
    const bool own_back_line = up == 0 && !q.IsStaysUp();
    if (own_back_line) depth = way * q.BackLineX();
    bool blended = false;
    if (!own_back_line && q.Is4B48() && !threat) {
      depth += (way * q.BackLineX() - depth) * n.line_blend / n.whole;
      blended = true;
    }
    if (blended || !threat || (line != 0 && (up != 0 || q.IsStaysUp()))) {
      const float floor = n.line_floor_m - q.BoxLine();
      depth = floor > depth ? floor : depth;
    }
    if (flag) {
      wide *= n.wide_extra_m;
      if (forward_line > depth + reach + wide) reach += wide;
    }
    if (q.Asks14()) reach += line == 2 ? n.asked_forward_m : n.asked_other_m;
    q.Asks13();
    if (q.Asks529430() >= 3) {
      if (line != 0 && (up != 0 || q.IsStaysUp()))
        reach += n.asked_forward_m;
      else if (q.Kind() != 1)
        reach += n.level_m;
    } else if (q.Asks13()) {
      reach += n.asked_forward_m;
    }
    if (q.IsTeamB8D0()) reach += n.named_m;

    if (threat && !q.TeamCut()) {
      bool upper = false;
      if (line == 2) {
        reach += n.threat_line_m;
        upper = up != 0 || q.IsStaysUp();
      } else if (line != 0) {
        upper = up != 0 || q.IsStaysUp();
      }
      if (upper) {
        if (q.Forward() * q.BallX() > q.BoxLine()) reach += n.ball_past_box_m;
        const int32_t r = q.Asks62180();
        const bool bit = q.PastBoxBit();
        const bool skip = (r != 0 || q.Asks55D40()) && !bit;
        if (!skip && q.FramesHeld() < q.WholeFrames(5)) reach += n.fresh_m;
      } else {
        const float least = flag ? n.line_floor_m : n.level_m;
        reach = least < reach ? least : reach;
        if (q.Asks14()) reach += n.level_m;
        if (q.Asks55D40() && !q.Asks479470()) reach = n.held_reach_m < reach ? n.held_reach_m : reach;
      }
    }
    if (q.IsMarkerBefore()) reach += n.before_m;

    q.AsksRate();
    const uint32_t events = q.EventFrames();
    const bool held_up = q.Asks13() && line != 0 && (up != 0 || q.IsStaysUp());
    if (!held_up && !q.Asks479470() && q.FramesIn(n.events_s) < events) {
      const float extra = q.IsNamed() ? n.named_extra_m : 0.0f, f = q.Forward();
      const float ball_on = f * q.BallX();
      if (ball_on > f * q.Man().x - n.ball_margin_m + extra && (ball_on > n.deep_m - q.BoxLine() + extra || threat)) {
        bool look = true;
        if (q.FramesHeld() < q.WholeFrames(5) || q.IsNamed()) {
          if (f * q.BallX() + extra > q.BoxLine() && std::fabs(q.BallZ()) + extra > q.BoxHalfWidth()) look = false;
        }
        if (look) {
          float run_x, run_z;
          q.HisRun(run_x, run_z);
          const float on = (q.WholeRate() * run_x * n.look_ahead_s + q.Him().x) * f;
          if (on > depth + reach) return false;
        }
      }
    }
  }

  if (!lone) {
    const int32_t restart = q.Restart();
    const bool threat = q.Threat();
    float across = n.across_m;
    if (q.Refuses622490())
      across = n.across_named_m;
    else if (q.Asks14())
      across = n.across_asked_m;
    else if (q.IsTeamB8D0())
      across = n.across_named_m;
    if (!q.Asks479470()) {
      const float allowed = (q.IsMarkerBefore() ? n.across_before_m : 0.0f) + across;
      const float his_z = q.Him().z;
      if (std::fabs(q.PlaceZ() - his_z) > allowed && std::fabs(q.Man().z - his_z) > allowed && restart != 5 && !threat &&
          !q.IsMarkerBefore())
        return false;
    }
    if (line == 2 && q.TeamHoldsForward()) {
      const float way = q.Forward(), his_on = way * q.Him().x;
      if (way * q.Man().x > his_on) return false;
      if (way * q.PlaceX() - n.past_place_m > his_on) return false;
    }
  }

  // The last look: a back man and an opponent far wider than his place, the ball near our end.
  if (q.BackMen() < 4) q.Sorts();
  if (q.Threat()) return true;
  if (!(n.ball_near_line_m > std::fabs(q.OwnLine() - q.BallX()))) return true;
  if (!(q.HalfWidth() - q.Setting58() > std::fabs(q.BallZ()))) return true;
  if (line != 0) return true;

  const float from = n.short_of_box_m - q.BoxLine(), ball_on = q.Forward() * q.BallX(), to = q.HalfLength() / n.ramp_divisor;
  float ramp = 0.0f;
  if (!(from >= ball_on)) ramp = ball_on >= to ? 1.0f : (ball_on - from) / (to - from);
  ramp *= n.ramp_extra_m;
  const float place_z = q.PlaceZ(), his_off = std::fabs(q.Him().z - place_z);
  if (q.IsMarkerBefore()) ramp += n.before_across_m;
  float least = ramp + n.across_least_m;
  if (q.Kind() == 2) least += n.kind_2_m;
  if (!(q.BoxHalfWidth() > std::fabs(place_z))) return true;
  if (!(his_off > std::fabs(q.Man().z - place_z))) return true;
  if (!(his_off > least)) return true;
  float run_x, run_z;
  q.HisRun(run_x, run_z);
  const float rate = q.WholeRate();
  ramp += q.HalfWidth();
  return !(std::fabs(rate * run_z * n.look_ahead_s + q.Him().z) > ramp);
}

}  // namespace pes::marking_needs
