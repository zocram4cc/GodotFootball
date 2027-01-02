// Where the two who cover stand: the point they are measured from, the two places behind it, and what corrects a place
// (0x14062EF30, 0x140631DE0, 0x14062F2B0, 0x14062EDC0, 0x14062D790, 0x14062FE40, 0x14062C5A0, 0x14062F8C0, 0x14062CCF0, 0x140631160,
// 0x140631420, 0x14062D150).
#include <algorithm>
#include <cmath>

#include "cover.hpp"

namespace pes::defender_cover {

using namespace pes::defence;

namespace {

constexpr uint64_t kMotionVelocity = 0x574;

}  // namespace

// The deeper of the ball and the covered man, both a moment ahead; near our goal it is the ball.
Vec3 Covering::SeedPoint(const Cover& cover) {
  const pes::defender_cover::Seed& n = kPes.seed;
  const Vec3& seen = BallToMeet();
  const uint32_t ahead = uint8_t(uint64_t(FpsAsFloat() * n.carrier_ahead_seconds + 0.5f));  // frames
  Vec3 ball = seen;
  if (const uint32_t carrier = LastTouch(); IsPlayer(carrier)) {
    const uint64_t body = Body(carrier);
    const Vec3 &at = At<Vec3>(body + kMotionPosition), &moves = At<Vec3>(body + kMotionVelocity);
    const float frames = float(ahead);
    ball = {frames * moves.x + at.x, frames * moves.y + at.y, frames * moves.z + at.z};
  }
  Vec3 goal;
  pes::Call(s_, pes_fn_140A62780, AddressOf(goal), teams_, side_);
  const float dz = ball.z - goal.z, dx = ball.x - goal.x;
  const float toward_ball = Fall(std::sqrt(dz * dz + dx * dx), n.carrier_from_our_goal);

  const uint64_t body = Body(Player(cover.covered));
  Vec3 run;
  const Vec3& moving = At<Vec3>(pes::Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(run), kPes.places.walking / FpsAsFloat()));
  const float speed = std::sqrt(moving.y * moving.y + moving.x * moving.x + moving.z * moving.z);
  const Vec3& at = At<Vec3>(body + kMotionPosition);
  Vec3 him;
  pes::Call(s_, pes_fn_140A75740, body, AddressOf(him), ahead, AddressOf(at), speed, 1);
  if (Deeper(at.x, him.x, forward_)) him.x = at.x;

  Vec3 seed;
  if (!cover.well_placed) {
    seed = ball;
    if (!Deeper(seed.x, him.x, forward_)) seed.x = him.x;
  } else {
    seed = him;
    if (Deeper(ball.x, seed.x, forward_)) seed.x = ball.x;
  }
  constexpr float kPercent = 100;
  const float share = toward_ball * kPercent;
  seed.x = (ball.x - seed.x) * share / kPercent + seed.x;
  seed.z = (ball.z - seed.z) * share / kPercent + seed.z;
  return seed;
}

// How far from our goal the seed counts as being: 0 at our box's line, 1 from 10 m in front of it, more with the seed wide or the ball in a corner.
float Covering::FarFromOurGoal(const Vec3& seed) {
  const Places& n = kPes.places;
  const float box_line = Field(kFieldBoxLine);
  const float out = Rise(seed.x * forward_, {n.far_out.from - box_line, n.far_out.to - box_line});
  float far = Rise(std::abs(seed.z), {n.out_wide.from, Field(kFieldBoxHalfWidth)}) * Set().adjust_z_rate + out;
  if (1.0f < far) far = 1;
  const Vec3& ball = BallToMeet();
  const float corner = pes::Call<float>(s_, pes_fn_140A72FB0, At<uint64_t>(Main() + kMainField), n.corner_areas, ball.x, ball.z, n.corner_margin) + far;
  return 1.0f < corner ? 1.0f : corner;
}

float Covering::Distance(const Vec3& seed) { return FarFromOurGoal(seed) * Set().cover_adjust_dist + Set().cover_dist; }

// A ball in the air that flies toward our goal.
bool Covering::HighBallAtOurGoal(int line) {
  const Places& n = kPes.places;
  if (line != kBackLine) return false;
  if (n.low_ball > BallNow().y || n.ball_is_up > At<Vec3>(ball_).y) return false;
  float room;
  const float heading = At<float>(pes::Call<uint64_t>(s_, pes_fn_14046F230, pes::Call<uint64_t>(s_, pes_fn_140A57720, ball_), AddressOf(room)));
  return !(std::abs(pes::Signed(OwnGoalwards(team_) - pes::Wrapped(heading))) > n.toward_our_goal);
}

// The least depth a place may have.
float Covering::FloorOfCover(const Cover& cover) {
  const Places& n = kPes.places;
  float floor = cover.line == kForwardLine ? Block(kMidfield).front : At<float>(team_ + kTeamBackLineRear);
  if (cover.line == kBackLine) {
    if (HighBallAtOurGoal(kBackLine)) {
      floor += n.high_ball_floor;
    } else if (const float before_ball = forward_ * BallToMeet().x - n.floor_before_the_ball; floor > before_ball) {
      floor -= std::min(std::abs(floor - before_ball), n.floor_drops_most);
    }
  } else if (cover.line == kMidfield) {
    const float back = At<float>(team_ + kTeamBackLineAsked), middle = At<float>(team_ + kTeamMidfieldAsked);
    constexpr float kPercent = 100;
    float keeps = (back - middle) * Set().mf_limit_rate / kPercent + middle;
    if (n.lines_apart > float(std::abs(int32_t(keeps - back)))) keeps = back + n.lines_apart;
    floor = middle < keeps ? middle : keeps;  // here the line's rear above does not count
  }
  const float deepest = -Field(kFieldGoalAreaLine) - n.behind_goal_area;
  float most = forward_ * cover.seed.x - n.below_the_seed;
  if (!(most < floor)) most = floor;
  return deepest > most ? deepest : most;
}

// Straight back, turned toward our goal by a share of adjustAngleRate.
float Covering::BackTurnedToGoal(const Vec3& own, float share) {
  const float back = kPes.places.straight_back;
  const Vec3 goal{-Field(kFieldHalfLength), 0, 0};
  constexpr float kPercent = 100;
  return pes::Wrapped(share * Set().adjust_angle_rate * (Bearing(own, goal) - back) / kPercent + back);
}

// One of the two places, in the team's frame: behind the seed, to one side of straight back.
Vec3 Covering::Place(const Cover& cover, bool first) {
  const Places& n = kPes.places;
  Vec3 spot = Own(cover.seed);
  const float box_line = Field(kFieldBoxLine);
  const float near_our_area = Rise(std::abs(spot.x), {box_line + n.own_area.from, box_line + n.own_area.to});
  float back = n.straight_back;
  if (0.0f > spot.x && near_our_area > 0.0f) back = BackTurnedToGoal(spot, near_our_area);

  const float far = FarFromOurGoal(cover.seed);
  float distance = far * Set().cover_adjust_dist + Set().cover_dist;
  if (HighBallAtOurGoal(cover.line)) distance += n.high_ball_adds;

  float angle;
  if (!cover.well_placed) {
    angle = pes::Wrapped(Set().cover_df_angle2);  // close behind a beaten man
  } else {
    constexpr float kPercent = 100;
    angle = pes::Wrapped((Set().cover_angle - Set().cover_df_angle) * (far * kPercent) / kPercent + Set().cover_df_angle);
    const Vec3& ball = BallToMeet();
    if (cover.line == kBackLine && Field(kFieldGoalAreaHalfWidth) + n.goal_front_half_width_adds > std::abs(ball.z)) {
      bool played = IsPlayer(LastTouch());
      if (!played) {
        const uint32_t next = At<uint32_t>(analysis_ + kAnalysisNextMan);
        played = IsPlayer(next) && n.next_man_near_squared > At<Distances>(analysis_ + kAnalysisBallDistances).Squared(next);
      }
      if (played) {
        if (pes::Call<uint32_t>(s_, pes_fn_140A74EC0, Events(), match_) < uint32_t(Fps() * n.after_kick_off_seconds)) {
          angle = pes::Wrapped(Set().cover_df_angle2);
        } else {
          // The first man far off the ball's way back: the angle closes toward the beaten one.
          const Vec3& his = Position(Player(cover.covered));
          const float bearing = RawBearing(forward_ * ball.x, forward_ * ball.z, forward_ * his.x, forward_ * his.z);
          const float opens = Rise(std::abs(pes::Signed(pes::Wrapped(bearing) - back)), n.beaten);
          const float step = std::abs(pes::Signed(pes::Wrapped(Set().cover_df_angle2) - angle)) * opens;
          angle = pes::Wrapped(Turned(angle, Set().cover_df_angle2, step));
        }
      }
    }
  }
  if (first) angle = -angle;
  angle = pes::Wrapped(angle + back);

  // With the ball wide, the man on the inside stands wider still.
  if (0.0f > spot.z ? !first : first) {
    float wider = Rise(std::abs(spot.z), {n.wide.from, Field(kFieldHalfAcross) - n.wide.to}) * Set().cover_adjust_angle;
    if (first) wider = -wider;
    angle = pes::Wrapped(angle + wider);
  }
  pes::Call(s_, pes_fn_140A8F7C0, AddressOf(spot), AddressOf(angle), distance);
  return spot;
}

void Covering::SetPlaces(Cover& cover) {
  const Places& n = kPes.places;
  const float inside = Field(kFieldHalfAcross) - n.behind_the_touchline;
  const float floor = FloorOfCover(cover);

  // A carrier running across pulls both places the way he goes.
  float push = 0;
  if (const uint32_t carrier = LastTouch(); IsPlayer(carrier)) {
    Vec3 room;
    const Vec3& runs = At<Vec3>(pes::Call<uint64_t>(s_, pes_fn_140A6C6D0, Body(carrier), AddressOf(room), n.walking / FpsAsFloat()));
    constexpr float kHundredMetres = 100, kQuarterTurn = 90;
    const float slow = kHundredMetres / (FpsAsFloat() * n.runs_across_from), fast = kHundredMetres / (FpsAsFloat() * n.runs_across_to);
    const float share = Rise(std::abs(runs.z), {slow, fast});
    push = pes::Call<float>(s_, pes_fn_140A92C80, share * kQuarterTurn, 1.0f) * Set().adjust_z;
    const float turn = pes::TurnFromTo(kQuarterTurn, RawBearing(0, 0, runs.x, runs.z));
    push *= (0.0f > turn ? -1.0f : 1.0f) * -1.0f * forward_;
  }

  const int covered_line = LineOf(cover.covered), sub = PlaceInLine(cover.covered), men = Block(cover.line).men;
  const float midfield_front = Block(kMidfield).front, midfield_rear = Block(kMidfield).rear;
  constexpr float kPercent = 100;
  float between = (Block(kBackLine).front - midfield_rear) * n.between_the_lines / kPercent + midfield_rear;
  float level = forward_ * cover.seed.x - n.below_the_seed;
  if (!(level < between)) level = between;

  for (int i = 0; i < kPlaces; ++i) {
    Vec3 spot = Place(cover, i == 0);
    spot.z += push;
    if (std::abs(spot.z) > inside) spot.z = inside * Sign(spot.z);
    if (floor > spot.x) spot.x = floor;
    if (cover.line == kForwardLine) {
      const float most = midfield_front + Set().limit_dist_x_mf_line;
      if (spot.x > most) spot.x = most;
    }
    if (covered_line == cover.line && cover.line == kMidfield) {
      if (sub == (i == 0 ? 0 : men - 1)) spot.x += n.flank_man_deeper;
      if (level > spot.x) spot.x = level;
    }
    cover.places[i] = spot;
  }
}

// Behind a man who is the end of his line, with the ball wide: the inner place turns toward baseAngleCutSide.
void Covering::TurnTheInnerMan(Cover& cover, int i) {
  const Inner& n = kPes.inner;
  if (!cover.well_placed) return;
  const int sub = PlaceInLine(cover.covered);
  if (sub != 0 && sub != Block(LineOf(cover.covered)).men - 1) return;
  const Vec3 seed = Own(cover.seed);
  const float side = Sign(seed.z);
  if (i == (0.0f > seed.z ? 0 : 1)) return;

  const Vec3& ball = BallToMeet();
  const float wide = std::abs(ball.z);
  if (n.ball_wide.from >= wide) return;
  const float ball_is_wide = wide >= n.ball_wide.to ? 1.0f : (wide - n.ball_wide.from) / (n.ball_wide.to - n.ball_wide.from);
  if (0.0f >= ball_is_wide) return;

  const uint32_t man = Player(cover.covered);
  const uint64_t body = Body(man), think = Think(man);
  const Vec3& his = At<Vec3>(body + kMotionPosition);
  const Vec3& place = At<Vec3>(think + kThinksPlace);
  const float dx = his.x - place.x, dz = his.z - place.z;
  const float off = std::sqrt(dz * dz + dx * dx);
  float at_his_place = 1;
  if (!(n.man_at_his_place >= off)) {
    if (off >= n.man_off_his_place) return;
    at_his_place = (off - n.man_off_his_place) * n.off_slope;
    if (0.0f >= at_his_place) return;
  }

  const float back = kPes.places.straight_back;
  const float ball_x = forward_ * ball.x, ball_z = forward_ * ball.z;
  float turn = pes::TurnFromTo(back, RawBearing(ball_x, ball_z, forward_ * place.x, forward_ * place.z));
  const float body_off = std::abs(pes::TurnFromTo(back, RawBearing(ball_x, ball_z, forward_ * his.x, forward_ * his.z)));
  const float behind = Fall(body_off, n.body_behind);
  if (i == 0 && turn > 0.0f) turn = 0;
  if (i == 1) turn = 0.0f > turn ? 0.0f : turn;

  Vec3& spot = cover.places[i];
  const float sx = seed.x - spot.x, sz = seed.z - spot.z;
  float distance = std::sqrt(sz * sz + sx * sx);
  const float angle = RawBearing(seed.x, seed.z, spot.x, spot.z);
  const float score = Fall(std::abs(turn), {0, n.place_beside}) * behind;

  float toward, weight;
  if (score >= n.beaten_from) {
    weight = !(n.beaten_from < score) ? 0.0f : score >= 1.0f ? 1.0f : (score - n.beaten_from) + (score - n.beaten_from);
    toward = side > 0.0f ? n.beaten_left : n.beaten_right;
  } else {
    weight = 0.0f >= score ? 1.0f : (score - n.beaten_from) * -2.0f;
    const float box_line = Field(kFieldBoxLine);
    weight -= Fall(forward_ * ball.x, {-box_line, n.near_the_area - box_line});
    if (0.0f >= weight) return;
    toward = side > 0.0f ? Set().base_angle_cut_side0 : Set().base_angle_cut_side1;
  }
  const float step = std::abs(pes::TurnFromTo(toward, angle)) * at_his_place * weight * ball_is_wide;
  float turned = pes::Wrapped(Turned(angle, toward, step));
  distance -= weight * Set().adjust_dist_delay;
  if (Set().min_cover_dist > distance) distance = Set().min_cover_dist;

  Vec3 moved = seed;
  pes::Call(s_, pes_fn_140A8F7C0, AddressOf(moved), AddressOf(turned), distance);
  const float floor = FloorOfCover(cover);
  if (floor > moved.x) moved.x = floor;
  spot = moved;
}

// The places that stay open, a bit each: not too far round for the goal to see, and not already held by the covered man himself.
uint8_t Covering::OpenPlaces(const Cover& cover, uint8_t before) {
  const Open& n = kPes.open;
  uint8_t open = 3;
  const int sub = PlaceInLine(cover.covered);
  if (LineOf(cover.covered) == cover.line && cover.line != kForwardLine) {
    const bool across = At<int32_t>(team_ + kTeamBlockWay) == kBlockAcross && cover.well_placed;
    if (cover.line == kBackLine || across) {
      if (sub == 0)
        open = 2;
      else if (sub == Block(cover.line).men - 1)
        open = 1;
    }
  }

  const Vec3 goal{-Field(kFieldHalfLength), 0, 0};
  const Vec3 seed = Own(cover.seed);
  constexpr float kQuarterTurn = 90;
  const float off_straight = std::abs(pes::Signed(Bearing(goal, seed) - kQuarterTurn));
  if (off_straight > n.sector - (before & 1 ? 0.0f : n.closed_narrower) && 0.0f > seed.z) open &= ~1;
  if (off_straight > n.sector - (before & 2 ? 0.0f : n.closed_narrower) && seed.z >= 0.0f) open &= ~2;
  if (cover.line == kBackLine && !cover.well_placed) return open;

  const uint32_t man = Player(cover.covered);
  const uint64_t body = Body(man), think = Think(man);
  const Vec3& his = At<Vec3>(body + kMotionPosition);
  const Vec3& place = At<Vec3>(think + kThinksPlace);
  const float to_place = pes::Wrapped(Bearing(his, place));
  const float home = OwnGoalwards(team_);
  const Vec3 place_own = Own(place);
  const float running_back = n.running_back - (before & 1 ? 0.0f : n.closed_narrower);
  const float dx = his.x - place.x, dz = his.z - place.z;
  const float from_place = dz * dz + dx * dx;
  const auto at_his_place = [&](float margin) {
    const float reach = margin + n.near_his_place;
    return reach * reach > from_place || std::abs(pes::Signed(to_place - home)) > running_back;
  };
  const auto holds = [&](float margin, const Vec3& spot) {
    const float reach = margin + n.point_near_his_place;
    const float x = spot.x - place_own.x, z = spot.z - place_own.z;
    return reach * reach > z * z + x * x;
  };
  const float margin0 = before & 1 ? 0.0f : n.near_margin;
  if (at_his_place(margin0) && holds(margin0, cover.places[0])) open &= ~1;
  const float margin1 = before & 2 ? 0.0f : n.near_margin;
  if (at_his_place(margin1) && holds(margin1, cover.places[1])) open &= ~2;
  return open;
}

// A man who already stands inside his place keeps his width.
void Covering::KeepHisWidth(Cover& cover, int i) {
  const int man = cover.men[i];
  if (man >= kTeamSize) return;
  Vec3& spot = cover.places[i];
  const float width = forward_ * FormationPlace(man).z;
  if (Sign(spot.z) != Sign(width) || std::abs(width) > std::abs(spot.z)) return;
  const Vec3 seed = Own(cover.seed);
  if (Sign(seed.z - spot.z) != Sign(width - spot.z)) return;

  float distance = Distance(cover.seed);
  if (HighBallAtOurGoal(cover.line)) distance += kPes.places.high_ball_adds;
  spot.z = width;
  const float box_line = Field(kFieldBoxLine);
  const float near_our_area = Rise(std::abs(seed.x), {box_line + kPes.places.own_area.from, box_line + kPes.places.own_area.to});
  float back = kPes.places.straight_back;
  if (0.0f > seed.x && near_our_area > 0.0f) back = BackTurnedToGoal(seed, near_our_area);

  // No narrower behind the first man than coverDfAngle2.
  const float angle = RawBearing(seed.x, seed.z, spot.x, spot.z);
  const float narrowest = Set().cover_df_angle2;
  if (narrowest > std::abs(pes::TurnFromTo(kPes.places.straight_back, angle))) {
    spot = seed;
    pes::Call(s_, pes_fn_140470EB0, AddressOf(spot), (i == 0 ? -narrowest : narrowest) + back, distance);
  }
  const float floor = FloorOfCover(cover);
  if (floor > spot.x) spot.x = floor;
}

// A back-line man gives ground back to the line; a midfield place stays near the man's own width.
void Covering::StayByTheLine(Cover& cover, int i) {
  const Correct& n = kPes.correct;
  const int man = cover.men[i];
  Vec3& spot = cover.places[i];
  if (LineOf(man) == kBackLine && (Block(kBackLine).on_the_pitch <= kBackThree || !IsOnTheBallSide(man, true))) {
    const float stood = At<float>(team_ + kTeamBackLineStood);
    if (spot.x > stood) {
      const float box_line = Field(kFieldBoxLine);
      const float keeps = Fall(forward_ * BallToMeet().x, {-box_line + n.deep.from, n.deep.to - box_line});
      constexpr float kPercent = 100;
      spot.x = keeps * n.back_to_the_line * kPercent * (spot.x - stood) / kPercent + stood;
    }
  }
  if (cover.line != kMidfield) return;
  const float width = forward_ * FormationPlace(man).z;
  if (std::abs(width - spot.z) > n.own_width_most) spot.z = Sign(spot.z - width) * n.own_width_most + width;
  if (LineOf(man) != cover.line) return;
  if (PlaceInLine(man) != (i == 0 ? 0 : Block(cover.line).men - 1)) return;
  if (i == 0 ? width > spot.z : spot.z > width) return;  // only with the place outside him
  if (std::abs(width - spot.z) > n.flank_width_most) spot.z = Sign(spot.z - width) * n.flank_width_most + width;
}

// With the ball wide by our goal line a back-line man does not leave the middle.
void Covering::StayInTheMiddle(uint32_t player, Vec3& spot) {
  const int number = int(NumberOf(player));
  if (LineOf(number) != kBackLine) return;
  if (Block(kBackLine).on_the_pitch > kBackThree && IsOnTheBallSide(number, false)) return;
  const Vec3& ball = BallToMeet();
  if (Field(kFieldBoxHalfWidth) > std::abs(ball.z)) return;
  const float box_line = Field(kFieldBoxLine), deep = forward_ * ball.x;
  const float from = kPes.correct.ball_deep.from - box_line, to = kPes.correct.ball_deep.to - box_line;
  float out = 0;
  if (!(from >= deep)) {
    if (deep >= to) return;
    out = (deep - from) / (to - from);
    if (out >= 1.0f) return;
  }
  const float middle = Field(kFieldGoalAreaHalfWidth);
  constexpr float kPercent = 100;
  const float most = (Field(kFieldHalfAcross) - middle) * (out * kPercent) / kPercent + middle;
  if (std::abs(spot.z) > most) spot.z = Sign(spot.z) * most;
}

// With the ball well ahead of both, the place moves across to the man's own width.
void Covering::SlideWithHisMan(Cover& cover, int i) {
  const Correct& n = kPes.correct;
  const int man = cover.men[i];
  if (man >= kTeamSize) return;
  const float width = forward_ * FormationPlace(man).z;
  Vec3& spot = cover.places[i];
  if (std::abs(width) > std::abs(spot.z)) return;
  const float ball = forward_ * BallToMeet().x;
  const float him = Rise(ball - forward_ * Position(Player(man)).x, n.man_behind_ball);
  const float his_place = Rise(ball - spot.x, n.man_behind_ball);
  const float box_line = Field(kFieldBoxLine);
  const float share = Rise(ball, {-box_line + n.ball_upfield.from, n.ball_upfield.to - box_line}) * (him * his_place);
  constexpr float kPercent = 100;
  spot.z = share * kPercent * (width - spot.z) / kPercent + spot.z;
}

}  // namespace pes::defender_cover
