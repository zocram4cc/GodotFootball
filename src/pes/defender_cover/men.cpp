// Who takes the two places: the men asked, the reasons one may not leave his own work, and the wait before a changed man is told
// (0x140631CB0, 0x14062E240, 0x14062D9A0, 0x14062FF60, 0x1406309A0, 0x140630880, 0x140630D50, 0x140630BA0, 0x140630780, 0x140630040,
// 0x140630E60, 0x140631B60).
#include <cmath>

#include "cover.hpp"

namespace pes::defender_cover {

using namespace pes::defence;

namespace {

constexpr int kContainmentArea = 5;
constexpr Instruction kStaysUpForTheCounter = kCounterTarget;
constexpr int kOurBox = 2;
constexpr int8_t kRuns = 2, kRunsToo = 3;  // of the motions (INF, the names)

float Length(float x, float z) { return std::sqrt(z * z + x * x); }

}  // namespace

bool Covering::CanBeCovered(const Cover& cover, int i) {
  if (kPes.who.upfield_of_box - Field(kFieldBoxLine) > forward_ * cover.seed.x) return false;
  if (cover.line == kMidfield) {
    const int sub = PlaceInLine(cover.covered);
    if (sub == 0 && i == 0) return false;
    if (sub == Block(kMidfield).men - 1 && i == 1) return false;
  }
  return !(forward_ * ShapeMiddle() > forward_ * BallToMeet().x && !cover.well_placed);
}

// Nobody fits: may the nearest man be taken after all? Not with the ball well ahead of the line, nor with a man already between it and our goal.
bool Covering::IsNearestAllowed(const Cover& cover) {
  const pes::defender_cover::Who& n = kPes.who;
  if (!Set().is_near_player_assign || cover.line == kForwardLine) return false;
  const Vec3& ball = BallToMeet();
  const float back = ShapeBack();
  if (forward_ * ball.x > 0.0f && Deeper(back, ball.x, forward_, n.nearest_ball_upfield)) return false;
  if (cover.line == kMidfield && Deeper(ShapeMiddle(), ball.x, forward_)) return false;
  if (!Deeper(back, ball.x, forward_, n.nearest_midfield)) return true;
  if (!pes::Call<bool>(s_, pes_fn_140A4FEA0, teams_, side_, AddressOf(ball), OwnGoalwards(team_), n.nearest_cone, std::abs(ball.x - back) + n.nearest_range_adds,
                       0.0f, 0))
    return true;
  return n.nearest_box - Field(kFieldBoxLine) > forward_ * ball.x;
}

// A man of another line, on the place's side of the seed, may take a place that is closed while the seed is central.
bool Covering::MayTakeAClosedPlace(const Cover& cover, uint32_t player, int i) {
  constexpr float kBesideTheGoalArea = 6;
  if (std::abs(cover.seed.z) > Field(kFieldGoalAreaHalfWidth) + kBesideTheGoalArea) return false;
  if (LineOf(int(NumberOf(player))) == cover.line) return false;
  const float his = forward_ * Position(player).z, seed = forward_ * cover.seed.z;
  return i == 0 ? !(his >= seed) : !(seed > his);
}

// With the man covered out by the touchline, his own line-mates of the line protected do not take the place on that side.
bool Covering::IsOutsideAWideMan(const Cover& cover, uint32_t player, int i) {
  const pes::defender_cover::Who& n = kPes.who;
  const int number = int(NumberOf(player));
  const float takes = At<int32_t>(team_ + kTeamOrders + 4 * number) == kCover ? n.already_covering_adds : 0;
  if (Field(kFieldHalfAcross) - n.wide_seed - takes > std::abs(cover.seed.z)) return false;
  const float side = Sign(forward_ * cover.seed.z);
  if (i == 0 ? !(side < 0.0f) : 0.0f > side) return false;
  const int line = LineOf(number);
  return line == cover.line && line == LineOf(cover.covered);
}

// A back-line man does not take a place wider than the box.
bool Covering::IsTooWideForTheBackLine(const Cover& cover, const Cover& last, uint32_t player, int i) {
  const pes::defender_cover::Who& n = kPes.who;
  const int number = int(NumberOf(player));
  if (LineOf(number) != kBackLine) return false;
  if (Block(kBackLine).on_the_pitch > kBackThree && IsOnTheBallSide(number, true)) return false;
  const float box_half = Field(kFieldBoxHalfWidth);
  const Vec3& ball = BallToMeet();
  if (n.upfield_of_box - Field(kFieldBoxLine) > forward_ * ball.x && std::abs(ball.z) > box_half) return true;
  const float depth = cover.places[i].x;
  if (depth > 0.0f) return false;
  if (IsOnTheBallSide(number, true) && depth > n.point_past) return false;
  const float extra = last.men[i] == number ? n.covering_margin : 0.0f;
  return !(box_half + n.box_margin + extra > std::abs(cover.places[i].z));
}

// A back-line man across from the ball is held back when the seed is wide in our half.
bool Covering::IsHardPenalised(const Cover& cover, const Cover& last, uint32_t player, int i) {
  if (forward_ * cover.seed.x > 0.0f) return false;
  const int number = int(NumberOf(player));
  const float extra = last.men[i] == number ? kPes.who.covering_margin : 0.0f;
  if (extra + Field(kFieldBoxHalfWidth) > std::abs(cover.seed.z)) return false;
  return LineOf(number) == kBackLine && !IsOnTheBallSide(number, true);
}

// Whether the man may go no farther ahead of his own line than a few metres.
bool Covering::MustNotLeaveHisLine(const Cover& cover, int i, uint32_t player) {
  const int line = LineOf(int(NumberOf(player)));
  if (HighBallAtOurGoal(line) && Deeper(BallToMeet().x, Position(player).x, forward_, kPes.who.ball_passed)) return false;
  if (CanBeCovered(cover, i)) return true;
  return line == kBackLine && AreaOf(BallToMeet()) != kOurBox;
}

// A back-line man far from the place and on his way back to his own is not turned round.
bool Covering::IsOnHisWayHome(const Cover& cover, const Cover& last, uint32_t player, int i) {
  const pes::defender_cover::Who& n = kPes.who;
  const int number = int(NumberOf(player));
  if (LineOf(number) != kBackLine) return false;
  float more = 0, narrower = 0;
  if (last.men[i] == number) more = n.wing_covering_point, narrower = n.wing_covering_angle;
  const Vec3& his = Position(player);
  const Vec3 point = Own(cover.places[i]);  // in the world
  float dx = his.x - point.x, dz = his.z - point.z;
  float reach = more + n.wing_near_point;
  if (reach * reach > dz * dz + dx * dx) return false;
  if (AreaOf(point) == kOurBox) return false;
  if (!Deeper(ShapeBack(), his.x, forward_, more + n.wing_behind_back)) return false;
  const Vec3& place = FormationPlace(number);
  const float off = std::abs(pes::Signed(pes::Wrapped(PlainBearing(his, place)) - OwnGoalwards(team_)));
  if (off > n.wing_facing_home - narrower) return false;
  if (more + n.wing_behind_back > std::abs(place.x - his.x)) return false;
  if (more + n.wing_lateral > std::abs(his.z - point.z)) return false;
  dx = place.x - point.x, dz = place.z - point.z;
  reach = more + n.wing_place_far;
  return !(reach * reach > dz * dz + dx * dx);
}

// The man of the team best placed for place `i`: by the way from his own place in the formation, with who is there now and what he is doing.
uint32_t Covering::Search(const CoverMemory& memory, const Cover& cover, int i) {
  const pes::defender_cover::Who& n = kPes.who;
  const Vec3& spot = cover.places[i];
  const int covered_line = LineOf(cover.covered), sub = PlaceInLine(cover.covered), men = Block(covered_line).men;
  const float line_depth = Block(cover.line).rear;
  const float home = OwnGoalwards(team_);
  const Vec3 ball = Own(BallToMeet());
  const float per_frame = 100.0f / (FpsAsFloat() * n.seconds_per_100_m);
  const bool can = CanBeCovered(cover, i);

  // His partner: the man beside the covered one on the place's side, and the man of the formation nearest to the place.
  uint32_t partner = kNoMan;
  int nearest = int(kNoMan);
  float nearest_squared = n.nearest_start;
  for (int k = 0; k < kTeamSize; ++k) {
    if (!IsOnThePitch(Player(k))) continue;
    const Vec3 place = Own(FormationPlace(k));
    const float x = place.x - spot.x, z = place.z - spot.z;
    const float squared = z * z + x * x;
    if (nearest_squared > squared) nearest_squared = squared, nearest = k;
    if (covered_line != cover.line) continue;
    const int his_line = LineOf(k), his_sub = PlaceInLine(k);
    if (his_line == cover.line) {
      if (i == 0 ? sub != 0 && his_sub == sub - 1 : sub != men - 1 && his_sub == sub + 1) partner = Player(k);
    } else if (!can && cover.line == kBackLine && his_line == kMidfield) {
      if ((sub == 0 && his_sub == 0) || (sub == men - 1 && his_sub == Block(kMidfield).men - 1)) partner = Player(k);
    }
  }

  float best = n.search_start;
  uint32_t found = kNoMan;
  for (int k = 0; k < kTeamSize; ++k) {
    if (RoleOf(k) == 0 || k == cover.covered || cover.men[0] == k || cover.men[1] == k) continue;
    const uint32_t man = Player(k);
    float diff_line = Set().diff_target_line_x;
    if (!IsOnThePitch(man) || IsOrdered(kStaysUpForTheCounter, man)) continue;
    if (IsTooWideForTheBackLine(cover, memory.last, man, i)) continue;
    float bonus = 0;
    if (memory.last.men[i] == k) bonus = n.already_covers, diff_line = Set().diff_continue_target_line_x;
    const int his_line = LineOf(k);
    if (his_line == covered_line && ((sub == 0 && i == 0) || (sub == men - 1 && i == 1))) continue;  // not round the outside of his own line
    const Vec3 place = Own(FormationPlace(k));
    const float d = Length(spot.x - place.x, spot.z - place.z);
    bool forward_near = false;
    if (cover.line == kMidfield && his_line == kForwardLine) {
      if (Tactic(kContainmentArea) == 0 && At<int32_t>(team_ + kTeamBlockWay) == kBlockAcross) continue;
      forward_near = bonus + n.forward_near > d;
    }
    if (can && !forward_near && his_line != cover.line) continue;
    if (IsOutsideAWideMan(cover, man, i)) continue;

    bool favoured = false;
    if (cover.well_placed) {
      favoured = man == partner;
      if (covered_line == cover.line && nearest == k && n.beside_covered > d) {
        favoured = true;
        if (IsPlayer(partner) && man != partner) {
          // Two could: the man nearest in the formation gets the bonus only if he and not the partner is the better placed.
          const Vec3 other = Own(FormationPlace(int(NumberOf(partner))));
          const float others = Length(spot.x - other.x, spot.z - other.z);
          favoured = false;
          if (std::abs(others - d) > n.swap_needs) {
            const Vec3 his = Own(Position(man)), theirs = Own(Position(partner));
            const float hx = his.x - spot.x, hz = his.z - spot.z, tx = theirs.x - spot.x, tz = theirs.z - spot.z;
            favoured = tz * tz + tx * tx > hz * hz + hx * hx;
          }
        }
      }
    }
    if (spot.x > line_depth && std::abs(spot.x - line_depth) > diff_line && !forward_near) continue;
    if (favoured) bonus += n.already_covers;
    const float from_place = d - bonus;
    if (from_place > Set().check_dist_base_to_cover) continue;
    if (favoured) bonus += n.favoured_adds;

    const Vec3 body = Own(Position(man));
    const float from_body = Length(body.x - spot.x, body.z - spot.z);
    float score = from_place;
    if (man == partner && favoured && n.close_to_point > score && n.close_to_point > from_body) score += n.close_bonus;
    // The ball's way to the place against his.
    const float ball_frames = Length(spot.x - ball.x, spot.z - ball.z) / per_frame, his_frames = from_body / per_frame;
    const float head_start = memory.last.men[i] == k ? FpsAsFloat() / n.head_start_divisor : 0.0f;
    bool in_time = true;
    if (head_start + ball_frames > his_frames) in_time = !(std::abs(his_frames - ball_frames) > FpsAsFloat() / n.arrive_divisor - head_start);
    constexpr float kTenTimes = 10;  // PES multiplies the direction of attack by it, so for one team it looks behind him
    if (At<uint32_t>(team_ + kTeamStaysUp) == man && ball.x > forward_ * kTenTimes + place.x) continue;
    if (in_time) {
      const float reach = from_body - bonus;
      const float off = std::abs(pes::Signed(pes::Wrapped(Bearing(body, spot)) - home));
      const float most = !(n.facing > off) || cover.well_placed ? Set().check_dist_trans_to_cover : n.facing_reach_else;
      if (reach > most) continue;
    }
    if (IsHardPenalised(cover, memory.last, man, i)) score += n.goal_side_penalty;
    const int8_t motion = MotionOf(man).motion;
    if (motion != kRuns && motion != kRunsToo && motion != kTackles) score += n.standing_penalty;
    if (best > score) best = score, found = uint32_t(k);
  }
  return found;
}

// A place still empty: looked over once more, by the men's way from where they are.
uint32_t Covering::NearestInstead(const CoverMemory& memory, const Cover& cover, int i) {
  const pes::defender_cover::Who& n = kPes.who;
  const Vec3& spot = cover.places[i];
  const int covered_line = LineOf(cover.covered), sub = PlaceInLine(cover.covered), men = Block(covered_line).men;
  const float seed_x = forward_ * cover.seed.x, seed_z = forward_ * cover.seed.z;
  const bool can = CanBeCovered(cover, i);
  const bool nearest_allowed = IsNearestAllowed(cover);
  const bool ball_in_box = AreaOf(BallToMeet()) == kOurBox;
  Vec3 goal;
  pes::Call(s_, pes_fn_140A62780, AddressOf(goal), teams_, side_);

  float best = n.search_start, best_from_place = n.search_start;
  uint32_t found = kNoMan;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = Player(k);
    if (!IsOnThePitch(man) || IsOrdered(kStaysUpForTheCounter, man)) continue;
    if (!(cover.open >> i & 1) && !MayTakeAClosedPlace(cover, man, i)) continue;
    const int his_line = LineOf(k);
    if (his_line == covered_line && ((sub == 0 && i == 0) || (sub == men - 1 && i == 1))) continue;
    if ((can && his_line != cover.line) || his_line == kForwardLine) continue;
    if (IsOutsideAWideMan(cover, man, i)) continue;
    if (cover.men[0] == k || cover.men[1] == k || k == cover.covered || RoleOf(k) == 0) continue;
    if (IsTooWideForTheBackLine(cover, memory.last, man, i)) continue;
    if (MustNotLeaveHisLine(cover, i, man)) {
      const float most = At<int32_t>(Body(man) + kMotionAction) == n.tackling_action ? n.line_depth_tackling : n.line_depth;
      const float front = Block(his_line).front;
      if (spot.x > front && std::abs(spot.x - front) > most) continue;
    }

    const Vec3 body = Own(Position(man)), place = Own(FormationPlace(k));
    // A man whose place is on the other side of the seed from this one only if he is as near to this as to the other.
    if (his_line == cover.line && Sign(spot.z - seed_z) != Sign(place.z - seed_z)) {
      if (!nearest_allowed) continue;
      const Vec3& other = cover.places[i == 0 ? 1 : 0];
      const float x = body.x - spot.x, z = body.z - spot.z, ox = body.x - other.x, oz = body.z - other.z;
      if (z * z + x * x > oz * oz + ox * ox) continue;
    }
    const bool covering = memory.last.men[i] == k;
    float score = Length(spot.x - body.x, spot.z - body.z);
    if (his_line == kBackLine && cover.line == kMidfield) {
      const float limit = (covering ? n.ahead_covering : 0.0f) + n.ahead_of_his_place;
      if (std::abs(pes::TurnFromTo(Bearing(place, spot), n.ahead_of_his_place)) > limit) continue;
    }
    if (IsOnHisWayHome(cover, memory.last, man, i)) continue;
    constexpr float kTenTimes = 10;  // here PES takes the ball's place in the world, not in the team's frame
    if (At<uint32_t>(team_ + kTeamStaysUp) == man && BallToMeet().x > forward_ * kTenTimes + place.x) continue;
    if (covering) score += n.fallback_covering;
    if (seed_x > body.x) score += n.fallback_behind_seed;
    if (IsHardPenalised(cover, memory.last, man, i)) score += n.goal_side_penalty;
    const int8_t motion = MotionOf(man).motion;
    if (motion != kRuns && motion != kRunsToo && motion != kTackles) score += n.standing_penalty;
    if (ball_in_box && cover.line == kBackLine) {
      const Vec3 &ball = BallToMeet(), &his = Position(man);
      const float from_ball = PlainBearing(ball, his);
      const float x = his.x - ball.x, z = his.z - ball.z;
      const float squared = z * z + x * x;
      const float to_goal = RawBearing(his.x, his.z, goal.x, goal.z);
      if (squared > n.wide_in_the_box && std::abs(pes::TurnFromTo(to_goal, from_ball)) > n.off_the_goal_line) score += n.off_penalty;
    }
    if (!(best > score)) continue;
    const float from_place = Length(place.x - spot.x, place.z - spot.z);
    // Two about as good: the one with much the farther place does not replace the other.
    if (n.closer_place_margin > std::abs(best - score) && from_place > best_from_place && std::abs(from_place - best_from_place) > n.place_wins) continue;
    found = uint32_t(k), best = score, best_from_place = from_place;
  }
  return found;
}

void Covering::Fill(const CoverMemory& memory, Cover& cover) {
  const bool ball_left = 0.0f > forward_ * BallToMeet().z;
  const int order[kPlaces] = {ball_left ? 0 : 1, ball_left ? 1 : 0};
  for (const int i : order) {
    if (!(cover.open >> i & 1)) continue;
    if (const uint32_t man = Search(memory, cover, i); man != kNoMan) cover.men[i] = int32_t(man);
  }
  for (const int i : order) {
    if (cover.men[i] < kTeamSize) continue;
    if (const uint32_t man = NearestInstead(memory, cover, i); man != kNoMan) cover.men[i] = int32_t(man);
  }
}

// A changed man is told only after a wait, the longer the worse he and the man covered play together.
void Covering::Remember(CoverMemory& memory, const Cover& cover) {
  const float longest = At<float>(pes::Call<uint64_t>(s_, pes_fn_141E5D4C0, context_.constants, kChangeTable) + kMaxWaitTime);
  for (int i = 0; i < kPlaces; ++i) {
    if (cover.covered != memory.covered) memory.kept[i] = int32_t(kNoMan), memory.waits[i] = 0;
    const int32_t man = cover.men[i];
    if (memory.kept[i] == man || uint32_t(man) == kNoMan) {
      if (memory.waits[i] != 0) --memory.waits[i];
    } else {
      const float fit = float(pes::Call<uint8_t>(s_, pes_fn_140A62140, teams_, Player(man), Player(cover.covered)));
      memory.waits[i] = uint8_t(uint64_t(Fall(fit, kPes.who.fit) * longest));
    }
    memory.kept[i] = man;
  }
  memory.covered = cover.covered;
}

}  // namespace pes::defender_cover
