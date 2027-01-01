// Between PES's match and rules.hpp: 0x14059BA60, the spot a chance run goes to.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140439E50) X(14043A0A0) X(1404F6700) X(140592FD0) X(140593BD0) X(140594470) X(1405948D0) X(140595260) X(1405955E0) X(140595AB0) X(140595CB0)     \
  X(1405969B0) X(140596AA0) X(1405973B0) X(14059A1F0) X(14059B180) X(14059FD70) X(140599E90) X(1405A0A70) X(1405A0D20) X(1405A4830) X(1405A59D0)     \
  X(1405A5B20) X(1405A60F0) X(1405A65A0) X(1405A6910) X(1405A6DE0) X(1405A7270) X(1405A73C0) X(1405A7520) X(1405A7840) X(1405A7960) X(1405A8290)     \
  X(1405A8DF0) X(1405A9950) X(1405AA480) X(1405AA6B0) X(1405AABA0) X(1405AAF00) X(1405AB180) X(1405AB380) X(1405AB990) X(1405ABCC0) X(1405ACA50)     \
  X(140644FE0) X(140664EE0) X(14069CD40) X(140A401C0) X(140A48910) X(140A489D0) X(140A48A10) X(140A48A30) X(140A4C720) X(140A4C9A0) X(140A4D2C0)     \
  X(140A4E720) X(140A4F210) X(140A4F720) X(140A50250) X(140A62850) X(140A64030) X(140A6C6D0) X(140A71260) X(140A714A0) X(140A71560) X(140A71990)     \
  X(140A7B2C0) X(140A8F7C0) X(140A90D80) X(140A90FD0) X(140A92D40) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;
using pes::chance_main::kNumbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The two objects the search is handed, and what hangs off them.
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kZonesRecord = 0x25378, kTimedOut = 0x24D38, kTimedOutMen = 0x24D44,
                   kNamedMen = 0x24D20 /* two, 12 bytes apart */, kOpponentLists = 0x22E4C;  // 200 bytes a man
// A man and a team.
constexpr uint64_t kBodyPlace = 0x55C, kBodyStep = 0x574;  // m, and m a frame
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamRoles = 0x4C00, kTeamMarks = 0xA2A0, kTeamMarked = 0x558, kTeamClocks = 0xA2CC,
                   kTeamKind = 0xA508, kTeamPhase = 0xB824, kTeamNamedAcross = 0xB8E4, kTeamNamedOn = 0xB8E8, kTeamNamed = 0xB8D4,
                   kTeamZoneTally = 0xBAB4;
// The match and the pitch.
constexpr uint64_t kMainTeams = 0x270, kMainPitch = 0x2AA8, kOnPitch = 0x1748;
constexpr uint64_t kPitchAcross = 0x4, kPitchClear = 0x8, kPitchLine = 0x10, kPitchHalfWidth = 0x14, kPitchDepth = 0x18;
constexpr uint64_t kWindowMost = 0x143449D88;  // a byte of PES's own data: the widest the window may be to a side

constexpr float kDegrees = 57.2957763671875f, kFullTurn_rad = 6.2831854820251465f;
constexpr float kPitchSpeed = 18.055557250976562f;  // OPEN: handed to 0x14069CD40
constexpr float kFramesRounding = 0.5f, kSpeedPerFrame = 0.6944444179534912f;  // 2500 / 3600

class Search {
 public:
  Search(PesState& s, uint64_t match_ai, uint64_t registry, uint32_t player, uint64_t dropped, uint8_t least_score, uint8_t wanted_zone,
         uint8_t may_drop)
      : s_(s), ai_(match_ai), registry_(registry), dropped_(dropped), player_(player), least_(least_score), wanted_(wanted_zone), may_drop_(may_drop) {}

  bool Find(Vec3& out);

 private:
  // The best spot so far, and what it was measured by.
  struct Best {
    int32_t tally = -10000;
    uint8_t score = 0;
    float off_early = 100.0f, value = 10000.0f;
    Vec3 spot{};
    bool any = false;
  };

  template <typename Result = void, typename... A>
  Result Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<Result>(s_, f, a...);
  }
  template <typename... A>
  bool Is(void (*f)(PesState&), A... a) {
    return Ask<bool>(f, a...);
  }
  uint64_t Man(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Team(int side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(side)); }
  float Rate() { return Ask<float>(pes_fn_141E532D0); }  // logic frames a second
  uint64_t Analysis() const { return At<uint64_t>(ai_ + kAnalysisOfMatchAi); }
  static float Pitch(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainPitch) + what); }
  static int SideOf(uint32_t man) { return man < uint32_t(kPlayers) && man >= uint32_t(kTeamSize) ? 1 : 0; }
  static float SideOfZ(float z) { return 0.0f <= z || std::isnan(z) ? 1.0f : -1.0f; }

  // The heading from one place to another, 0 to 360.
  float Heading(float to_x, float to_z, float from_x, float from_z) {
    if (to_z == from_z && to_x == from_x) return 0.0f;
    float angle = Ask<float>(pes_fn_140A92D40, to_x - from_x, to_z - from_z);
    if (0.0f > angle) angle += kFullTurn_rad;
    return angle * kDegrees;
  }
  // The man's speed over the pitch, as PES gives it.
  Vec3 Velocity(uint64_t man) {
    const float per_frame = kSpeedPerFrame / Rate();
    Vec3 room{};
    return At<const Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, man, AddressOf(room), per_frame));
  }
  // The ball on one side across and the spot on the other, clear of the middle.
  bool OtherSide(float z) {
    const float ball_side = SideOfZ(At<float>(Analysis() + kBall + 8));
    if (SideOfZ(z) == ball_side) return false;
    const float clear = clear_ + kNumbers.other_side_clear_m;
    return !(clear > std::fabs(z));
  }

  void Look();
  void ZoneWindow();
  void LongRun();
  void Runner();
  void Blocks();
  void BlockedByOpponents();
  void Try(uint8_t zone);
  void AimBonus(const Vec3& spot, uint16_t& score);
  int CrowdPenalty(uint64_t man, const Vec3& spot);

  PesState& s_;
  const uint64_t ai_, registry_, dropped_;
  const uint32_t player_;
  const uint8_t least_, wanted_, may_drop_;

  // What is known of the runner before the zones are gone through.
  int side_ = 0, other_ = 1, number_ = 0, forward_ = 0;
  float line_ = 0, depth_ = 0, across_ = 0;         // the x the spots lie on; two of the pitch's figures
  float half_width_ = 0, clear_ = 0, heading_ = 0;  // two more; the team's heading
  float side_on_ = 0, velocity_heading_ = 0, partner_z_ = 0, wanted_z_ = 0, ball_margin_ = 0;
  Vec3 ahead_{}, early_{};  // where he will be; the place 0x14059B180 gives
  Vec3 at_own_{};
  uint64_t man_ = 0, teams_ = 0, blocked_ = 0;
  pes::chance_main::Zones zones_{};
  uint32_t kind_ = 0;
  // PES's answers, each by the function that gives it.
  uint8_t partner_ = 0, wide_ = 0, named_ = 0, wanted_given_ = 0, marked_ = 0, long_run_ = 0, no_alarm_ = 1, first_to_ball_ = 0;
  uint8_t in_front_ = 0, shielded_ = 0, f1405A5B20_ = 0, f1405A0D20_ = 0, f1405948D0_ = 0, f1405A9950_ = 0, f1405AAF00_ = 0, f1405AA480_ = 0;
  uint8_t role_ = 0;
  float distance_[33] = {}, angle_[33] = {};
  alignas(16) uint8_t record_[0x28] = {};  // 0x1405ACA50's, 0x24 bytes
  Best best_;
};

void Search::ZoneWindow() {
  const uint8_t zone = Ask<uint8_t>(pes_fn_140A71560, across_, AddressOf(early_));
  wide_ = Ask<uint8_t>(pes_fn_1405A0A70, ai_, player_);
  int wing = 0;
  if (wide_) wing = 0.0f > float(forward_) * ahead_.z ? -1 : 1;
  zones_ = pes::chance_main::Window(zone, wing, At<uint8_t>(kWindowMost));
}

// Who he is, where he will be, which zones are looked at.
void Search::Look() {
  side_ = int32_t(player_) >= 0 && player_ >= uint32_t(kTeamSize) && int32_t(player_) < kPlayers ? 1 : 0;
  other_ = side_ ^ 1;
  number_ = player_ < uint32_t(kPlayers) ? int(player_ % kTeamSize) : 0;
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  forward_ = At<int8_t>(Team(side_) + kTeamForward);
  line_ = Ask<float>(pes_fn_140599E90, ai_, uint32_t(side_), player_, 0u);
  depth_ = At<float>(pitch + kPitchDepth);
  Ask(pes_fn_1405A8290, ai_, player_, 0u);
  across_ = At<float>(pitch + kPitchAcross);

  const uint32_t frames = uint32_t(int64_t(Rate() * kNumbers.ahead_s + kFramesRounding));
  man_ = Man(player_);
  const float n = float(int64_t(frames));
  const Vec3 step = At<const Vec3>(man_ + kBodyStep), here = At<const Vec3>(man_ + kBodyPlace);
  ahead_ = {n * step.x + here.x, n * step.y + here.y, n * step.z + here.z};
  Man(player_);
  Ask(pes_fn_14059B180, AddressOf(early_), ai_, player_);

  partner_ = Ask<uint8_t>(pes_fn_140644FE0, ai_, player_);
  if (partner_) {
    const uint32_t partner = Ask<uint32_t>(pes_fn_140A62850, ai_, player_);
    partner_z_ = At<float>(Man(partner) + kBodyPlace + 8);
  }
  half_width_ = Pitch(kPitchHalfWidth);
  const uint64_t angles = Ask<uint64_t>(pes_fn_140A71260, Analysis(), uint32_t(uint8_t(forward_)));
  side_on_ = pes::chance_main::Wrapped(At<float>(angles + int64_t(int32_t(player_)) * 4) + 180.0f);
  ZoneWindow();

  // Whether the direction from him to the spot is to be judged: he is far down 0x140A714A0's list, out of time, or one of the two named.
  const uint64_t list = Ask<uint64_t>(pes_fn_140A714A0, Analysis(), uint32_t(uint8_t(forward_)));
  const int32_t me = int32_t(player_);
  if (player_ > 21) {
    named_ = 1;
  } else {
    const uint64_t analysis = Analysis();
    const uint32_t row = At<uint8_t>(list + me + 0xB2) + (me >= kTeamSize ? kTeamSize : 0);
    named_ = 900.0f > At<float>(list + row * 8 + 4) ||
             (At<uint8_t>(analysis + kTimedOut) && ((At<int32_t>(analysis + kTimedOutMen) >> (me % kTeamSize)) & 1)) ||
             At<int32_t>(analysis + kNamedMen) == me || At<int32_t>(analysis + kNamedMen + 12) == me;
  }
  kind_ = At<uint32_t>(Team(side_) + kTeamKind);
  wanted_given_ = uint8_t(uint8_t(~wanted_) >> 7);
  if (wanted_given_) wanted_z_ = Ask<float>(pes_fn_140A71990, across_, uint32_t(wanted_));
  marked_ = Ask<uint8_t>(pes_fn_1405A4830, ai_, player_, 0u, 1u);
}

// He, with 0x1405A4830 saying yes of him, has been running flat out for a while.
void Search::LongRun() {
  if (!marked_ || Is(pes_fn_140593BD0, ai_, player_)) return;
  const Vec3 v = Velocity(Man(player_));
  const float speed = std::sqrt(v.z * v.z + v.x * v.x);
  const float flat_out = kNumbers.flat_out_m_per_hour / (Rate() * 3600.0f);
  if (!(speed > flat_out)) return;
  const uint64_t team = Team(side_);
  const uint64_t clock = Ask<uint64_t>(pes_fn_140A401C0, team + kTeamClocks + int64_t(number_) * 52, 0u);
  const uint32_t since = At<uint32_t>(clock + 4), now = At<uint32_t>(clock + 8);
  const uint32_t least = uint32_t(int64_t(Rate() * kNumbers.long_run_s + kFramesRounding));
  if (now - since <= least) return;
  if (At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), player_) + 1) != 3) long_run_ = 1;
}

// The rest of what is asked once.
void Search::Runner() {
  const Vec3 v = Velocity(Man(player_));
  if (!(v.z == 0.0f && v.x == 0.0f)) {
    float angle = Ask<float>(pes_fn_140A92D40, v.x, v.z);
    if (0.0f > angle) angle += kFullTurn_rad;
    velocity_heading_ = angle * kDegrees;
  }
  const uint64_t ball = Analysis() + kBall;
  uint64_t room = 0;
  Ask(pes_fn_140A4F210, AddressOf(room), uint32_t(uint8_t(forward_)));
  Ask(pes_fn_1405ACA50, AddressOf(record_), ai_, registry_, player_);
  no_alarm_ = !Is(pes_fn_140A4F720, ai_, ball, uint32_t(side_ >= 2 ? 0 : other_), 7.0f, uint8_t(0), uint16_t(0));

  // Whether an opponent with a job of 0x4C00 gets to where he will be in time.
  teams_ = At<uint64_t>(Main() + kMainTeams);
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t idx = uint32_t(other_ * kTeamSize + k);
    if (idx > 21 || !At<uint8_t>(teams_ + idx + kOnPitch)) continue;
    if (!At<uint32_t>(Team(other_) + kTeamRoles + 4 * k)) continue;
    const uint64_t opponent = Man(idx);
    const float speed = kPitchSpeed;
    if (Ask<float>(pes_fn_14069CD40, ball, AddressOf(ahead_), AddressOf(ahead_), opponent + kBodyPlace, AddressOf(speed), uint8_t(1)) >= 0.0f) {
      first_to_ball_ = 1;
      break;
    }
  }

  in_front_ = Ask<uint8_t>(pes_fn_14059FD70, ai_, player_);
  shielded_ = Ask<uint8_t>(pes_fn_1405A8DF0, ai_, player_);
  const float direction = float(forward_);
  if (direction * ahead_.x >= direction * line_) line_ = direction * 0.2f + ahead_.x;

  heading_ = At<float>(Team(side_) + kTeamHeading);
  ball_margin_ = pes::chance_main::BallForward(direction * At<float>(ball), depth_) * 8.0f + 8.0f;
  clear_ = Pitch(kPitchClear);
  f1405A5B20_ = Ask<uint8_t>(pes_fn_1405A5B20, ai_, player_);
  f1405A0D20_ = Ask<uint8_t>(pes_fn_1405A0D20, ai_, player_);
  f1405948D0_ = Ask<uint8_t>(pes_fn_1405948D0, ai_, player_);
  f1405A9950_ = Ask<uint8_t>(pes_fn_1405A9950, ai_, player_);
  f1405AAF00_ = Ask<uint8_t>(pes_fn_1405AAF00, ai_, uint32_t(side_));
  Ask(pes_fn_1405969B0, ai_, uint32_t(side_));
}

// Zones that an opponent holds: nearer to one of them than to him.
void Search::BlockedByOpponents() {
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t idx = uint32_t(other_ * kTeamSize + k);
    if (idx > 21 || !At<uint8_t>(teams_ + idx + kOnPitch)) continue;
    if (At<int32_t>(Team(other_) + kTeamMarks + 4 * k) == 54) {
      // The man that opponent marks: if it is another of ours who is as 0x1405A4830 or 0x140A4C9A0 ask, the opponent is left out.
      const uint32_t marked = At<uint32_t>(Team(other_) + kTeamMarked + 4 * k);
      if (marked <= 21 && marked != player_) {
        if (Is(pes_fn_1405A4830, ai_, marked, 0u, 1u)) continue;
        if (Is(pes_fn_140A4C9A0, ai_, marked, -6.5f)) continue;
      }
    }
    const uint64_t opponent = Man(idx);
    for (int zone = zones_.from; zone <= zones_.to; ++zone) {
      if ((blocked_ >> (zone & 63)) & 1) continue;
      if (At<int32_t>(Team(uint32_t(side_) >= 2 ? 0 : other_) + kTeamMarks + 4 * k) == 58) continue;
      const float z = Ask<float>(pes_fn_140A71990, across_, uint32_t(zone));
      if (in_front_ && !OtherSide(z)) continue;
      const float off = pes::chance_main::TurnBetween(heading_, angle_[zone]);
      const Vec3 at = At<const Vec3>(opponent + kBodyPlace);
      if (pes::chance_main::Blocks(line_ - at.x, z - at.z, distance_[zone], pes::chance_main::OpponentRadius(off)))
        blocked_ |= uint64_t{1} << (zone & 63);
    }
  }
}

void Search::Blocks() {
  if (Ask<int32_t>(pes_fn_140A50250, ai_, uint32_t(side_), 1u) > 0 || Ask<int32_t>(pes_fn_140A50250, ai_, uint32_t(side_), 2u) > 0) {
    const int number = player_ <= 21 ? int(player_ % kTeamSize) : 0;
    const int32_t job = At<int32_t>(Team(side_) + kTeamRoles + (number < kTeamSize ? 4 * number : 0));
    role_ = Is(pes_fn_140A4C9A0, ai_, player_, job < 5 ? -7.0f : -12.0f);
  }
  Ask(pes_fn_140596AA0, ai_, player_, AddressOf(record_));
  f1405AA480_ = Ask<uint8_t>(pes_fn_1405AA480, ai_, player_);
  const bool spared = f1405AA480_ || Is(pes_fn_1405AA6B0, ai_, player_) || shielded_ || role_;
  if (spared && !At<uint8_t>(Analysis() + kTimedOut)) return;

  for (int zone = zones_.from; zone <= zones_.to; ++zone) {
    const float z = Ask<float>(pes_fn_140A71990, across_, uint32_t(zone));
    const Vec3 at = At<const Vec3>(man_ + kBodyPlace);
    const float dz = at.z - z, dx = at.x - line_;
    distance_[zone] = std::sqrt(dz * dz + dx * dx);
    angle_[zone] = Heading(line_, z, at.x, at.z);
  }
  BlockedByOpponents();
}

// For a runner whose direction is judged: more for one that goes forward and, best, at the goal's mouth.
void Search::AimBonus(const Vec3& spot, uint16_t& score) {
  float room = 0;
  const float bearing = At<float>(Ask<uint64_t>(pes_fn_140439E50, AddressOf(room), AddressOf(ahead_), AddressOf(spot)));
  if (!(pes::chance_main::TurnBetween(heading_, bearing) < kNumbers.bearing_near_heading_deg)) return;
  float share = pes::chance_main::BearingShare(pes::chance_main::TurnBetween(side_on_, bearing));
  const float goal_x = float(forward_) * Pitch(kPitchLine);
  if (share < 1.0f && !Is(pes_fn_140A4C720, goal_x, ahead_.x, uint32_t(uint8_t(forward_)), 0.0f)) {
    Vec3 end = ahead_, hit{};
    const Vec3 post_a{goal_x, 0.0f, 1000.0f}, post_b{goal_x, 0.0f, -1000.0f};
    const float wrapped = pes::chance_main::Wrapped(bearing);
    Ask(pes_fn_140A8F7C0, AddressOf(end), AddressOf(wrapped), 100.0f);
    if (Is(pes_fn_140A90D80, AddressOf(hit), AddressOf(ahead_), AddressOf(end), AddressOf(post_a), AddressOf(post_b)) &&
        Pitch(kPitchHalfWidth) + kNumbers.goal_mouth_margin_m > std::fabs(hit.z))
      share = 1.0f;
  }
  share *= kNumbers.bearing_bonus_share;
  share *= float(int16_t(score));
  score = uint16_t(score + uint8_t(int64_t(share)));
}

// Opponents about the line from him to the spot: PES's two looks, then the three on his list.
int Search::CrowdPenalty(uint64_t man, const Vec3& spot) {
  int penalty = 0;
  const auto look = [&](float range) {
    const Vec3 at = At<const Vec3>(man + kBodyPlace);
    const float angle = Heading(spot.x, spot.z, at.x, at.z);
    return Is(pes_fn_140A4E720, ai_, player_, angle, range, kNumbers.crowd_look_width, uint8_t(0), uint8_t(1), 0.0f);
  };
  if (look(kNumbers.crowd_look_near_m)) penalty = kNumbers.crowd_near_penalty;
  else if (look(kNumbers.crowd_look_far_m)) penalty = kNumbers.crowd_far_penalty;

  const float to_spot = Heading(spot.x, spot.z, ahead_.x, ahead_.z);
  Vec3 room{};
  for (int k = 0; k < 3; ++k) {
    const uint64_t list = Analysis() + (int32_t(player_) < kPlayers ? int64_t(int32_t(player_)) * 200 : 0) + kOpponentLists;
    uint64_t entry = list;
    if (uint32_t(other_) < 2 && k < kTeamSize) entry += uint64_t(other_ * kTeamSize + k) * 8;
    const int32_t him = At<int32_t>(entry);
    if (uint32_t(him) > 21) continue;
    const uint32_t row = At<uint8_t>(list + him + 0xB2) + (him >= kTeamSize ? kTeamSize : 0);
    if (At<float>(list + row * 8 + 4) > kNumbers.marker_too_far_m) break;
    const uint64_t opponent = Man(uint32_t(him));
    const Vec3 o = At<const Vec3>(opponent + kBodyPlace);
    if (std::fabs(o.z - spot.z) > kNumbers.marker_across_m) continue;
    const float to_him = Heading(o.x, o.z, ahead_.x, ahead_.z);
    if (pes::chance_main::TurnBetween(to_spot, to_him) > kNumbers.marker_turn_deg) continue;
    const Vec3 near =
        At<const Vec3>(Ask<uint64_t>(pes_fn_140A90FD0, AddressOf(room), man + kBodyPlace, AddressOf(spot), opponent + kBodyPlace));
    if (0.0f > near.y) continue;
    const float dx = At<float>(opponent + kBodyPlace) - near.x, dz = At<float>(opponent + kBodyPlace + 8) - near.z;
    // PES ramps the cut with the distance, but only comes here within a metre, where the ramp is at its full value.
    if (kNumbers.marker_line_m2 > dz * dz + dx * dx && kNumbers.marker_on_line_penalty < penalty) penalty = kNumbers.marker_on_line_penalty;
  }
  return penalty;
}

// One zone: ruled out, or scored and, if it beats the best, kept.
void Search::Try(uint8_t zone) {
  if ((blocked_ >> (zone & 63)) & 1) return;
  const float z = Ask<float>(pes_fn_140A71990, across_, uint32_t(zone));
  Vec3 spot{line_, 0.0f, z};
  const uint64_t ball = Analysis() + kBall;

  const bool wrong_side = in_front_ && !OtherSide(z);
  if (wanted_given_ && !shielded_ && !wrong_side && std::fabs(wanted_z_ - z) > kNumbers.wanted_zone_within_m) return;
  if (long_run_ && !shielded_ && !wrong_side &&
      pes::chance_main::TurnBetween(velocity_heading_, Heading(spot.x, spot.z, ahead_.x, ahead_.z)) > kNumbers.no_turn_back_deg)
    return;

  const uint64_t own = Team(SideOf(player_));
  const uint32_t phase = At<uint32_t>(own + kTeamPhase);
  if (phase != 3 && Ask<uint32_t>(pes_fn_140A4D2C0, ai_, AddressOf(spot), uint32_t(At<uint8_t>(own + kTeamForward))) == phase) return;

  // The zone's own score from the side's table, or the full score by one of PES's special cases.
  const uint8_t base = At<uint8_t>(Ask<uint64_t>(pes_fn_140A7B2C0, Analysis() + kZonesRecord, uint32_t(other_), uint32_t(zone)));
  uint16_t score = base;
  const auto at = AddressOf(spot);
  bool near_named = false;
  if (Is(pes_fn_1405A7840, ai_, player_, at, base, f1405A0D20_, shielded_)) {
    score = kNumbers.full_score;
  } else {
    bool special = Is(pes_fn_1405A6DE0, ai_, player_, at, base, marked_, f1405A0D20_, f1405948D0_, shielded_) ||
                   Is(pes_fn_1405A60F0, ai_, player_, at, base, marked_) || Is(pes_fn_1405A73C0, ai_, player_, at, base) ||
                   Is(pes_fn_1405A65A0, ai_, player_, at, base, marked_) || Is(pes_fn_1405A7960, ai_, player_, at, base, marked_);
    if (!special && base < kNumbers.full_score) {
      const uint64_t team = Team(SideOf(player_));
      if (At<uint8_t>(team + kTeamNamedOn) && At<uint32_t>(team + kTeamNamed) <= 21)
        near_named = !(std::fabs(spot.z - At<float>(team + kTeamNamedAcross)) > kNumbers.near_the_named_spot_m);
      special = near_named;
    }
    if (special || Is(pes_fn_1405A7520, ai_, player_, at, base) || Is(pes_fn_1405A6910, ai_, player_, at, base) ||
        Is(pes_fn_1405A7270, ai_, player_, at, base))
      score = kNumbers.full_score;
  }
  if (partner_) score = uint16_t(score + pes::chance_main::PartnerBonus(spot.z, partner_z_, At<float>(ball + 8), half_width_));
  if (!Is(pes_fn_1405A59D0, ai_, player_, at) && int16_t(score) < int16_t(least_)) return;
  if (!Is(pes_fn_140595CB0, ai_, player_, at)) return;

  uint8_t b41 = 0, b7B = 0;
  Ask(pes_fn_140594470, ai_, AddressOf(record_), player_, at, AddressOf(b41), AddressOf(b7B));
  if (!f1405A5B20_) {
    const uint64_t team = Team(side_);
    const uint64_t other_record = Ask<uint64_t>(pes_fn_140A489D0, Main(), uint32_t(side_));
    if (!Is(pes_fn_140A64030, player_, 9u, other_record, team) && kind_ != 2 && !marked_ && !f1405AAF00_ && !near_named && !role_ &&
        !Is(pes_fn_140592FD0, ai_, player_, uint32_t(zone), least_, b41))
      return;
  }
  if (named_ || wide_) AimBonus(spot, score);
  score = uint16_t(score + CrowdPenalty(Man(player_), spot));

  if (wrong_side) score = pes::chance_main::WrongSide(score, At<float>(ball + 8), spot.z, ball_margin_);
  score = pes::chance_main::FarAcross(score, float(forward_) * At<float>(ball), depth_, At<float>(ball + 8), spot.z);
  if (marked_ && Is(pes_fn_1405AABA0, ai_, player_, at)) score = uint16_t(score + kNumbers.shadowed_penalty);

  const float off_early = std::fabs(early_.z - spot.z);
  const float measure = Ask<float>(pes_fn_14059A1F0, ai_, player_, at);
  if (!Is(pes_fn_140595AB0, ai_, player_, at, measure)) return;

  const int32_t tally = At<int32_t>(Team(side_) + kTeamZoneTally + (int64_t(number_) * 33 + zone) * 4);
  if (tally < 45 && !Is(pes_fn_1405AB180, ai_, player_, measure, at, dropped_)) return;
  if (may_drop_ && !Is(pes_fn_1405ABCC0, ai_, player_, measure, at, dropped_) && !Is(pes_fn_1405AB380, ai_, player_, at, dropped_) &&
      !Is(pes_fn_1405AB990, ai_, player_, measure, at, dropped_))
    return;
  if (tally < best_.tally) return;

  bool nearer = false;
  float value = 0.0f;
  const int32_t signed_score = int16_t(score);
  if (signed_score < int32_t(best_.score)) return;
  if (signed_score == int32_t(best_.score)) {
    // An equal score has more to pass.
    const float m = Ask<float>(pes_fn_1405973B0, ai_, player_, at);
    if (kNumbers.near_enough_m > off_early && m < best_.value) {
      value = m;
      nearer = true;
    } else if (off_early > best_.off_early && !marked_) {
      return;
    }
    if (!Is(pes_fn_140595260, ai_, player_, at, AddressOf(best_.spot))) return;
    if (!Is(pes_fn_1405955E0, ai_, player_, at, AddressOf(best_.spot))) return;
    if (shielded_) {
      // Shielding: the new spot stays only if it is off the way he is turning, or the kept one is on it.
      const auto SideOfTurn = [&](float to) {
        const float d = Ask<float>(pes_fn_14043A0A0, heading_, to);
        return 0.0f <= d || std::isnan(d) ? 1.0f : -1.0f;
      };
      const float new_side = SideOfTurn(Heading(spot.x, spot.z, ahead_.x, ahead_.z));
      const float turning = Ask<float>(pes_fn_1404F6700, Ask<float>(pes_fn_14043A0A0, heading_, velocity_heading_));
      if (new_side == turning) {
        const float kept_side = SideOfTurn(Heading(best_.spot.x, best_.spot.z, ahead_.x, ahead_.z));
        if (kept_side != turning) return;
      }
    }
  }

  const uint8_t flags[10] = {b41,        b7B,       first_to_ball_,      no_alarm_, f1405A9950_, f1405AAF00_,
                             shielded_,  wrong_side, 0,                   f1405AA480_};
  if (!Is(pes_fn_140664EE0, ai_, registry_, AddressOf(record_), player_, at, AddressOf(flags), measure)) return;
  best_.spot = spot;
  best_.tally = tally;
  best_.off_early = off_early;
  best_.score = uint8_t(score);
  best_.any = true;
  if (nearer) best_.value = value;
  else if (kNumbers.near_enough_m > off_early) best_.value = Ask<float>(pes_fn_1405973B0, ai_, player_, at);
}

bool Search::Find(Vec3& out) {
  Look();
  LongRun();
  Runner();
  Blocks();
  for (int zone = zones_.from; zone <= zones_.to; ++zone) Try(uint8_t(zone));
  if (!best_.any) return false;
  out = best_.spot;
  return true;
}

// (match_ai, registry, player, out, dropped, least score, wanted zone, may drop) -> found
void Choose(PesState& s) {
  constexpr uint64_t kBelow = 0x418;  // eight registers and 0x3D8 bytes
  const uint64_t ai = s.gpr[RCX], registry = s.gpr[RDX], rsp = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[R8]);
  Vec3& out = At<Vec3>(s.gpr[R9]);
  const uint64_t dropped = s.rd(rsp + 0x28, 8);
  const uint8_t least = uint8_t(s.rd(rsp + 0x30, 1)), wanted = uint8_t(s.rd(rsp + 0x38, 1)), may_drop = uint8_t(s.rd(rsp + 0x40, 1));
  s.gpr[RSP] -= kBelow;
  const bool found = Search(s, ai, registry, player, dropped, least, wanted, may_drop).Find(out);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(14059BA60, Choose, 1, {s.gpr[R9], sizeof(Vec3)})
