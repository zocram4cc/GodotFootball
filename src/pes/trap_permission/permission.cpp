// PES's 0x1409FA720 and 0x1409F9600. PES asks two things more that can never be true (a man who dribbles, traps and feints at once; a time to the
// ball both above half a second and below a tenth); they are left out.
#include "permission.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "../pes_math.hpp"

namespace pes::trap_permission {
namespace {

float Kmh(float metres_a_second) { return metres_a_second * 3.6f; }
int SideOf(int player) { return player >= kTeamSize && player < kPlayers; }
float SquaredOnTheGround(const Vec3& a, const Vec3& b) { return (a.z - b.z) * (a.z - b.z) + (a.x - b.x) * (a.x - b.x); }
float OnTheGround(const Vec3& a, const Vec3& b) { return std::sqrt(SquaredOnTheGround(a, b)); }
Vec3 Ahead(const Man& man, float ticks) { return {ticks * man.moves.x + man.at.x, 0, ticks * man.moves.z + man.at.z}; }

class Question {
 public:
  Question(const Moment& moment, const Tuning& tuning, const Numbers& n) : m_(moment), t_(tuning), n_(n), he_(moment.men[moment.he]), side_(SideOf(moment.he)) {}

  bool MayTakeTheBall() const {
    if (!HasWaited() || IsAShotToLetThrough() || SomebodyElseTakesIt()) return false;
    if (m_.man_on_the_ball) {
      if (*m_.man_on_the_ball != m_.he && !MayTakeItOffHisFeet(m_.men[*m_.man_on_the_ball])) return false;
    } else if (IsAPassForAMate() || LeavesItToAMate()) {
      return false;
    }
    return !LeavesItToTheKeeper();
  }

 private:
  // --- the wait

  bool HasWaited() const { return m_.last.ticks_ago >= int(m_.ticks_per_second * WaitAsked()); }

  float WaitAsked() const {
    if (m_.man_on_the_ball) return *m_.man_on_the_ball == m_.he ? t_.wait_s.mates : t_.wait_s.theirs_at_the_feet;
    const float wait = WaitForALooseBall();
    if (m_.last.is_pass && m_.last.player == m_.he) return wait * n_.wait.after_own_pass;
    const bool touched_it_before = m_.man_before == m_.he && m_.ticks_since_his_touch < int(m_.ticks_per_second * (wait + wait));
    return touched_it_before ? wait + wait : wait;
  }

  float WaitForALooseBall() const {
    const auto& n = n_.wait;
    const float wins_it = Rise(m_.ball_winning, n.ball_winning), reaction = n.reaction_s - wins_it * wins_it * n.reaction_s;
    if (m_.last.is_shot || (m_.last.is_pass_3 && m_.ball.height_18 > n.shot_from_height))
      return reaction + (Kmh(m_.ball.speed_on_the_ground) > n.fast_shot ? t_.wait_s.fast_shot : t_.wait_s.shot);
    return m_.last.is_pass && m_.last.side == side_ ? t_.wait_s.mates : reaction + t_.wait_s.theirs;
  }

  // --- his side's shot

  bool IsAShotToLetThrough() const {
    const Event* const shot = m_.last.is_shot ? &m_.last : m_.last.is_13 && m_.before_last.is_shot ? &m_.before_last : nullptr;
    if (!shot || shot->side != side_) return false;
    const float one_post = Bearing(m_.ball.now, {m_.pitch.goal_x, 0, m_.pitch.half_goal}), other_post = Bearing(m_.ball.now, {m_.pitch.goal_x, 0, -m_.pitch.half_goal});
    const float width = AngleBetween(one_post, other_post);
    const float middle = Wrapped(Wrapped(one_post) + width * 0.5f);
    return AngleBetween(middle, m_.ball.heading) < width + n_.shot.beside_the_goal && !(n_.shot.faster_than > Kmh(m_.ball.speed_on_the_ground));
  }

  // --- the others

  bool SomebodyElseTakesIt() const {
    for (int player = 0; player < kPlayers; ++player) {
      if (player == m_.he) continue;
      const Man& other = m_.men[player];
      if (other.action == kFirstTouch && other.touch_is_done) continue;
      const bool is_a_mate = SideOf(player) == side_;
      if (IsAboutToTouchIt(other) && (is_a_mate || !IsSlowerThanHe(other))) return true;
      if (is_a_mate && (PlaysItSooner(other) || IsOrderedToPlayIt(other))) return true;
    }
    return false;
  }

  static bool IsAboutToTouchIt(const Man& other) { return (other.action == kFirstTouch || other.action == kFeints) && other.to_contact >= 0; }
  bool IsSlowerThanHe(const Man& opponent) const {
    const auto& n = n_.other;
    return !(OnTheGround(opponent.at, m_.ball.next) < OnTheGround(he_.at, m_.ball.next)) && !(AngleBetween(he_.facing, opponent.facing) > n.facing_apart) &&
           opponent.to_contact >= int(int64_t(m_.ticks_per_second * n.contact_s + 0.5f));
  }

  bool PlaysItSooner(const Man& mate) const {
    if (Saves(mate.action)) return m_.keeper.may_not_be_disturbed;
    const bool is_playing_it = (Kicks(mate.action) && !mate.kick_is_done) || mate.action == kTackles;
    return is_playing_it && mate.to_contact > 0 && mate.to_contact < m_.ticks_to_touch - n_.other.mate_ticks_sooner;
  }

  bool IsOrderedToPlayIt(const Man& mate) const {
    const auto& n = n_.other;
    if (Kicks(mate.action) && mate.kick_is_done) return false;
    switch (mate.wants) {
      case kPlaysLong: case kCrosses: case kCrossesEarly: case kPlaysShort: case kPlaysThrough: case kIsToShoot: case kSwitchesSides: break;
      case kClears:
        if (!(mate.squared_from_him > n.clearing_mate_squared)) break;
        return false;
      default: return false;
    }
    const float his = OnTheGround(he_.at, m_.ball.as_the_teams_see_it);
    if (!(n.near_the_ball > his) || !(n.near_later_squared > SquaredOnTheGround(he_.at, m_.ball.soon))) return true;
    return !(OnTheGround(mate.at, m_.ball.as_the_teams_see_it) + n.near_the_ball > his);
  }

  // --- a loose ball

  bool IsAPassForAMate() const {
    if (!m_.last.is_pass || m_.is_steered || m_.last.side != side_ || !m_.is_in_play || !(Kmh(m_.ball.speed) > n_.mates.hard_pass)) return false;
    const std::optional<int> mate = m_.sent_for_it[side_];
    if (!mate || *mate == m_.he) return false;
    return !m_.unknown_48 || he_.order != kGetsAPass;
  }

  bool LeavesItToAMate() const {
    if (!m_.is_in_play || m_.is_steered || GoesForTheBall()) return false;
    if (m_.sent_for_it[side_] == m_.he && he_.order != kWaits) return false;
    if (!CanReachIt()) return true;
    const std::optional<int> mate = m_.sent_for_it[side_], opponent = m_.sent_for_it[side_ ^ 1];
    if (mate && MateHasIt(m_.men[*mate])) return true;
    return opponent && OpponentIsBetterPlaced(m_.men[*opponent]);
  }

  bool GoesForTheBall() const {
    return he_.order == kGetsAPass || he_.order == kPresses || he_.order == kSandwiches || he_.order == kKeeperPresses || he_.order == kUnknown6D;
  }

  // It is low, and he runs to it or stands in its way.
  bool CanReachIt() const {
    const auto& n = n_.mates;
    const float to_ball = Bearing(he_.at, m_.ball.soon);
    const float past_him = AngleBetween(m_.ball.heading, Bearing(m_.ball.now, Ahead(he_, float(uint32_t(int64_t(m_.ticks_per_second * n_.soon_s + 0.5f))))));
    const bool runs_elsewhere = he_.order == kWaits || AngleBetween(BearingOf(m_.way), to_ball) > n.runs_to_it;
    const bool stands_in_its_way = !(AngleBetween(he_.facing, to_ball) < n.looks_away) && !(past_him > n.in_its_way);
    return (stands_in_its_way || !runs_elsewhere) && !(m_.ball.now.y > n.ball_height);
  }

  bool MateHasIt(const Man& mate) const {
    const auto& n = n_.mates;
    if (Dribbles(mate.action) || (mate.action == kFirstTouch && !mate.touch_is_done) || (Kicks(mate.action) && !mate.kick_is_done) || mate.action == kFeints) return true;
    const float mates = SquaredOnTheGround(mate.at, m_.ball.as_the_teams_see_it), his = SquaredOnTheGround(he_.at, m_.ball.as_the_teams_see_it);
    if (!(n.mate_near_squared > mates) || !(n.mate_near_squared > SquaredOnTheGround(mate.at, m_.ball.soon))) return false;
    return his > n.he_is_there_squared || his + n.clearly_nearer_squared > mates;
  }

  bool OpponentIsBetterPlaced(const Man& opponent) const {
    const auto& n = n_.mates;
    const Vec3& ball = m_.ball.as_the_teams_see_it;
    const float theirs = OnTheGround(opponent.at, ball), his = OnTheGround(he_.at, ball);
    if (!(n.rival_near > theirs) || !(n.he_is_near < his || theirs < his + n.nearer_by)) return false;
    const float theirs_soon = OnTheGround(opponent.at, m_.ball.soon);
    return theirs_soon < n.rival_near_later || theirs_soon < OnTheGround(he_.at, m_.ball.soon);
  }

  // --- the goalkeeper

  bool LeavesItToTheKeeper() const {
    constexpr uint8_t kPlainOrders = 0xF7, kKindOfOrder = 0x7F, kMayTakeIt[] = {0x3B, 0x0F};  // INF
    if (!m_.unknown_48 || !m_.keeper.ball_is_his_soon) return false;
    if (const auto& order = m_.order_from_outside)
      return *order > kPlainOrders || std::ranges::find(kMayTakeIt, *order & kKindOfOrder) == std::end(kMayTakeIt);

    const auto& n = n_.keeper;
    // Far from it, it is where he stands that counts; near, where the ball will be when he gets there.
    const bool is_far = !(m_.ticks_per_second * n.comes_within_s > m_.his_ticks);
    const Vec3& there = is_far ? he_.at : m_.keeper.ball_when_he_gets_there;
    if (!IsInTheBox(there, is_far ? n.inside_the_side : n.inside_the_side_later)) return false;
    const bool is_at_his_feet = !(m_.his_ticks > m_.ticks_per_second * n.at_his_feet_s) && !(m_.his_squared_distance > n.at_his_feet_squared) && !(there.y > n.low);
    return !is_at_his_feet;
  }
  bool IsInTheBox(const Vec3& at, float inside_the_side) const {
    return m_.pitch.box_line + n_.keeper.inside_the_line < std::abs(at.x) && std::abs(at.z) < m_.pitch.box_half_width - inside_the_side;
  }

  // --- off an opponent's feet

 public:
  bool MayTakeItOffHisFeet(const Man& opponent) const {
    if (SideOf(*m_.man_on_the_ball) == side_) return false;
    const bool is_behind_the_ball = IsBehindTheBall(opponent);
    if (HasItSafely() && !is_behind_the_ball) return false;
    if (opponent.action == kFeints && m_.duel.opponent_feints_unstoppably) return false;
    if (!PlaysTheBall(opponent) || (m_.duel.a_standing_ball_is_free && StandsStill())) return true;

    if (!is_behind_the_ball && ShieldsIt(opponent) && KeepsHimOff(OpponentAtTheTouch(opponent))) return false;
    const bool sees_him = AngleBetween(he_.facing, Wrapped(m_.duel.bearing_to_him)) < n_.feet.sees_him;
    if (t_.feet.use) return !sees_him || !OpponentIsInTheWay(opponent);
    if (sees_him && !RunsToTheBall()) return false;
    return !m_.duel.his_plan_is_1_or_5 && !IsFaceToFace(opponent);
  }

 private:
  static bool PlaysTheBall(const Man& opponent) {
    return Dribbles(opponent.action) || opponent.action == kFeints || opponent.action == kFirstTouch || Kicks(opponent.action) || opponent.action == kJostles;
  }
  bool StandsStill() const { return m_.ball.speed_on_the_ground < std::numeric_limits<float>::epsilon(); }

  bool IsBehindTheBall(const Man& opponent) const {
    const Vec3 from_him = {he_.at.x - opponent.at.x, 0, he_.at.z - opponent.at.z};
    const Vec3 along_his_line = Turned(from_him, -Bearing(opponent.at, m_.ball.now));
    return std::abs(along_his_line.x) < n_.feet.behind_the_ball && SquaredOnTheGround(he_.at, m_.ball.now) < SquaredOnTheGround(opponent.at, m_.ball.now);
  }

  // His motion has gone on for as long as he needs, and has not yet played the ball on.
  bool HasItSafely() const {
    const auto& d = m_.duel;
    const int needs = int(float(d.his_contact) * (d.opponent_shoots_in_a_special_way ? n_.feet.of_his_shot : n_.feet.of_his_touch));
    return d.opponents_contact != 0 && d.opponents_frame <= d.opponents_contact && d.opponents_frame > needs && !d.opponent_holds_still;
  }

  // Not if the man who wants it comes from the same side and is nearer to where the ball will be.
  bool ShieldsIt(const Man& opponent) const {
    const auto& n = n_.feet;
    if (!(AngleBetween(opponent.facing, he_.facing) < n.same_way)) return true;
    if (!(AngleBetween(Bearing(opponent.at, m_.ball.next), Bearing(opponent.at, he_.at)) <= n.on_his_side)) return true;
    const float ticks = float(m_.ticks_to_touch * n.ahead_percent / 100);
    return !(OnTheGround(Ahead(he_, ticks), m_.ball.at_a_quarter) <= OnTheGround(Ahead(opponent, ticks), m_.ball.at_a_quarter));
  }

  Vec3 OpponentAtTheTouch(const Man& opponent) const {
    if (m_.duel.opponents_plan_is_5) return opponent.at;
    const float ticks = float(m_.ticks_to_touch * n_.feet.opponent_ahead_percent / 100);
    return {opponent.at.x + ticks * m_.duel.opponents_way.x, 0, opponent.at.z + ticks * m_.duel.opponents_way.z};
  }

  bool KeepsHimOff(const Vec3& opponent_then) const {
    const float near = n_.feet.opponent_near;
    if (!t_.feet.use) return OnTheGround(opponent_then, m_.ball.at_touch) < near;
    const bool stays_low = !(std::abs(m_.ball.rises) >= PerTick(t_.feet.ball_rises_kmh)) && !(m_.ball.at_touch.y >= t_.feet.ball_height);
    return stays_low && !(t_.feet.reach * t_.feet.reach >= SquaredOnTheGround(he_.at, m_.ball.at_touch)) && !(SquaredOnTheGround(opponent_then, m_.ball.at_touch) >= near * near);
  }
  float PerTick(float kmh) const { return kmh * 1000 / (m_.ticks_per_second * 3600); }

  bool OpponentIsInTheWay(const Man& opponent) const {
    const Vec3& ball = m_.ball.at_touch;
    return AngleBetween(Bearing(ball, opponent.at), Bearing(ball, he_.at)) < n_.feet.opponent_in_the_way && SquaredOnTheGround(opponent.at, ball) < SquaredOnTheGround(he_.at, ball);
  }

  bool RunsToTheBall() const {
    const float runs = BearingOf(m_.way);
    return !(AngleBetween(runs, Bearing(he_.at, m_.ball.at_touch)) >= n_.feet.runs_to_it) && !(AngleBetween(runs, he_.facing) >= n_.feet.runs_as_he_looks);
  }

  // The ball and the opponent straight before him, and the opponent looks at him.
  bool IsFaceToFace(const Man& opponent) const {
    const auto& n = n_.feet;
    return AngleBetween(he_.facing, Bearing(he_.at, m_.ball.at_touch)) < n.sees_him_sharply &&
           AngleBetween(he_.facing, Wrapped(m_.duel.bearing_to_him)) < n.sees_him_sharply && AngleBetween(he_.facing, opponent.facing) > n.face_to_face;
  }

  const Moment& m_;
  const Tuning& t_;
  const Numbers& n_;
  const Man& he_;
  const int side_;
};

}  // namespace

bool IsOutOfIt(int rank_by_time, int rank_by_distance, int8_t action, const Numbers& n) {
  return (rank_by_time >= n.soonest && rank_by_distance >= n.nearest) || action == kFeints;
}
bool MayTakeTheBall(const Moment& moment, const Tuning& tuning, const Numbers& n) { return Question(moment, tuning, n).MayTakeTheBall(); }
bool MayTakeItOffHisFeet(const Moment& moment, const Tuning& tuning, const Numbers& n) {
  return Question(moment, tuning, n).MayTakeItOffHisFeet(moment.men[*moment.man_on_the_ball]);
}

}  // namespace pes::trap_permission
