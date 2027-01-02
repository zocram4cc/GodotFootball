// Where PES asks support_place's rules: reads what they ask for out of PES's match. Only this file knows PES's calling convention and addresses.
#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "after_event.hpp"
#include "air_target.hpp"
#include "controller_slot.hpp"
#include "cross_striker.hpp"
#include "defender_out.hpp"
#include "due.hpp"
#include "goal_aim.hpp"
#include "insertion_sort.hpp"
#include "merge_runs.hpp"
#include "narrow_at_back.hpp"
#include "open_way.hpp"
#include "over_his_reach.hpp"
#include "room_ahead.hpp"
#include "short_ball.hpp"
#include "small_records.hpp"
#include "numbers.hpp"
#include "support_place.hpp"
#include "touch_history.hpp"
#include "turn_side.hpp"
#include "wait_length.hpp"
#include "way_forward.hpp"
#include "won_ball.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X) \
  X(140A48910) X(140A48A10) X(140A48A30) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140A627E0) X(140A50250) X(140439E50) X(14063C910) X(140474C40) X(14043A0A0) \
  X(1405DFC70) X(1405DFE40) X(140A489D0) \
  X(140A64030) X(140A61E00) \
  X(140A900E0) X(140A489F0) X(14124DAD0) X(140A6CF70) \
  X(141E532E0) X(140481B00) X(1405969B0) X(140A4E250) \
  X(140A4F210) X(140A4E720) X(140458740) \
  X(1405A4790) X(140A76240) X(140A4C720) X(140A57800) \
  X(140A43110) X(140A63950) \
  X(140A3E940) X(140A62960) X(140A58550) \
  X(140A3B320) X(14043B870) X(141084130) \
  X(140A62FE0) X(140A3E190) X(140A60300) X(140A60530) X(140A6CBD0) X(140A62EA0) \
  X(1406405C0) X(140A63020) \
  X(140456EA0) X(140A60340) X(1405082D0) X(140A4F720) X(140A58310) \
  X(140470D60) X(140439FE0) X(140A3AE30) \
  X(140A3AC20) X(140A3F390) X(140520E50) X(14063BF40) X(14063C5C0) \
  X(14063C0F0) X(140227930) X(140A3E840) X(140A62F20) X(140A60320) X(14063A490) X(140A62180)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace place = pes::support_place;
using namespace pes::shape;
using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::ball_flight::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Of a man's move (0x140A48910).
constexpr uint64_t kMoveFrame = 0x1A, kMoveFrames = 0x1C, kMoveTurns = 0x40, kMoveHeading = 0x124;
// Of a man's body (0x140A48A10).
constexpr uint64_t kBodyHeading = 0x554, kTakersLook = 0x558, kBodyPosition = 0x55C, kVelocityX = 0x574, kVelocityZ = 0x57C;
constexpr uint64_t kMainMatch = 0x270, kMatchTaker = 0x173C;
constexpr float kPitchPaceForVelocity = 0.6944444f;  // 25/36, divided by the frames of a second: what 0x140A6C6D0 wants

// While it lives, s.gpr[rsp] is what PES's is at the calls it makes: `depth` below the entry.
// (the map, column, row, layer): xmm0
void ReadMap(PesState& s) {
  s.set_x_f32(0, place::MapValue(&At<float>(s.gpr[RCX]), uint16_t(s.gpr[RDX]), uint16_t(s.gpr[R8]), int32_t(s.gpr[R9])));
}

// (out, the shape, a man): where he counts as looking, degrees. Answers out.
void HisLook(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  const Shape& shape = At<Shape>(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]);
  const StackRoom room(s, 0x68);
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const float wanted = At<float>(move + kMoveHeading), faces = At<float>(body + kBodyHeading);
  // A velocity and its bearing that PES works out and drops.
  const float per_frame = kPitchPaceForVelocity / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  Vec3 buffer{};
  const Vec3 velocity = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(buffer), per_frame));
  if (!(velocity.x == 0 && velocity.z == 0)) CallFromPesFrame(s, pes_fn_140A92D40, velocity.x, velocity.z);

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int play = At<int32_t>(match + kMatchPlay);
  const place::Restart restart{.play = play,
                               .step = play == 2 ? At<int32_t>(match + kMatchRestartStep) : 0,
                               .kind = play == 3 ? At<int32_t>(shape.match + kMatchRestart) : 0};
  if (place::TakerHasHisOwnLook(restart) && At<uint32_t>(match + kMatchTaker) == man)
    At<uint32_t>(out) = At<uint32_t>(body + kTakersLook);
  else {
    const bool turning = At<uint8_t>(move + kMoveTurns) != 1;  // 1 holds the body's heading
    At<float>(out) = place::LooksTowards({.body_degrees = faces,
                                          .wanted_degrees = wanted,
                                          .turning = turning,
                                          .frame = At<uint16_t>(move + kMoveFrame),
                                          .frames = At<uint16_t>(move + kMoveFrames)});
  }
  s.gpr[RAX] = out;
}

// (out, the shape, a man): where he counts as standing, on the ground. Answers out.
void HisSpot(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  const Shape& shape = At<Shape>(s.gpr[RDX]);
  const int man = int32_t(s.gpr[R8]);
  const StackRoom room(s, 0x58);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));
  Vec3& spot = At<Vec3>(out);
  spot = {};
  const Vec3& stands = At<Vec3>(body + kBodyPosition);
  spot = stands;
  CallFromPesFrame(s, pes_fn_140A627E0, shape.teams, 0);  // the answer is dropped
  if (place::TeamOfMan(man) != shape.side) {
    // An opponent is taken where he will be. PES first works it out with another velocity and then overwrites that.
    CallFromPesFrame<float>(s, pes_fn_141E532D0);
    const float per_frame = kPitchPaceForVelocity / CallFromPesFrame<float>(s, pes_fn_141E532D0);
    Vec3 buffer{};
    CallFromPesFrame(s, pes_fn_140A6C6D0, body, AddressOf(buffer), per_frame);
    const float ahead = float(uint32_t(int64_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * place::kNumbers.opponent_seen_ahead_seconds + 0.5f)));
    const float x = ahead * At<float>(body + kVelocityX) + stands.x;
    const float z = ahead * At<float>(body + kVelocityZ) + stands.z;
    spot.x = x;
    spot.z = z;
  }
  spot.y = 0;
  s.gpr[RAX] = out;
}

// (the shape, which of three wishes): what is wished of support for the man on the ball, 0 for nothing.
void Wish(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const int which = int32_t(s.gpr[RDX]);
  const StackRoom room(s, 0x48);
  float goal[3] = {At<float>(shape.pitch), 0, 0};  // the middle of a goal line
  if (At<uint8_t>(shape.team + kTeamDirection) != 1) goal[0] = -goal[0];
  uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, shape.teams, 0);
  if (man > 21) man = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), shape.side) + kTeamChaser);
  s.gpr[RAX] = 0;
  if (man > 21 || At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) != kInPlay) return;

  float look = 0;
  Vec3 spot{};
  CallFromPesFrame(s, pes_fn_1405DFC70, AddressOf(look), AddressOf(shape), man);
  CallFromPesFrame(s, pes_fn_1405DFE40, AddressOf(spot), AddressOf(shape), man);
  CallFromPesFrame(s, pes_fn_140439E50, AddressOf(look), AddressOf(spot), AddressOf(goal[0]));  // the answer is dropped
  const uint32_t wished = CallFromPesFrame<uint32_t>(s, pes_fn_140A50250, shape.teams, shape.side, which);
  const float height = uint32_t(which) <= 2 ? At<float>(shape.ball + 4) : 0;
  s.gpr[RAX] = place::WishHolds(which, height) ? wished : 0;
}

// A zone: what shape it is, what its centre hangs on, and its measures.
constexpr uint64_t kZoneShape = 0, kZoneCentre = 4, kZoneMeasure = 0xC, kZoneSecond = 0x10, kZoneInner = 0x14, kZoneOuter = 0x18;

// (the zone, a point): al, does the point lie in it
void InZone(PesState& s) {
  const uint64_t zone = s.gpr[RCX], at = s.gpr[RDX];
  const StackRoom room(s, 0x38);
  Vec3 buffer{};
  const auto centre = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_14063C910, zone + kZoneCentre, AddressOf(buffer)); };
  const auto point = [](uint64_t from) { return At<place::Point>(from); };
  const auto measure = [&](uint64_t which) { return At<float>(zone + which); };
  const auto distance = [&] {
    const uint64_t c = centre();
    return place::SquaredDistance(point(at), point(c));
  };
  const auto answer = [&](bool inside) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(inside); };

  switch (At<uint32_t>(zone + kZoneShape)) {
    case place::kRectangle:
      centre();
      return answer(place::InRectangle(point(AddressOf(buffer)), measure(kZoneMeasure), measure(kZoneSecond), point(at)));
    case place::kCircle: {
      const float squared = distance();
      return answer(place::InCircle(squared, measure(kZoneMeasure)));
    }
    case place::kRingSector: {
      if (place::BeyondRing(distance(), measure(kZoneOuter))) return answer(false);
      if (measure(kZoneInner) > 0) {
        const float squared = distance();
        if (!place::OutsideHole(squared, measure(kZoneInner))) return answer(false);
      }
      float bearing_buffer = 0;
      const uint64_t from = centre();
      const uint64_t bearing = CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, from, AddressOf(bearing_buffer), at);
      const float off = CallFromPesFrame<float>(s, pes_fn_14043A0A0, measure(kZoneMeasure), At<float>(bearing));
      return answer(place::InSector(off, measure(kZoneSecond)));
    }
    default: return answer(false);
  }
}

constexpr uint64_t kTeamRoles = 0x4C00, kTeamStrikerChoice = 0x87CC;

// (the teams, a man): al
void StrikerForTheCross(PesState& s) {
  const int man = int32_t(s.gpr[RDX]);
  const int side = place::TeamOfMan(man);
  const StackRoom room(s, 0x28);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const int own = uint32_t(man) <= 21 ? man % kTeamSize : 0;  // nobody is judged by the first place's role
  const auto role_at = [&](int which) { return At<pes::Role>(team + kTeamRoles + 4 * which); };
  const auto on_pitch = [&](int which) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    return uint32_t(side * kTeamSize + which) <= 21 && At<uint8_t>(match + kMatchOnPitch + side * kTeamSize + which) != 0;
  };
  const auto choice = place::StrikerChoice{At<uint8_t>(team + kTeamStrikerChoice)};
  const bool may = place::IsStrikerWhoMayGo(own, man - side * kTeamSize, choice, role_at, on_pitch);
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may);
}

// (what the chooser keeps: the teams, +8 OPEN, +0x18 his side; a man): al
void AirTarget(PesState& s) {
  const uint64_t kept = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kSecond = 8, kSide = 0x18;
  constexpr uint32_t kCheck = 10;  // of 0x140A64030, what it asks is OPEN
  const StackRoom room(s, 0x28);
  const uint64_t second = At<uint64_t>(kept + kSecond);
  const uint64_t squad = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), At<uint32_t>(kept + kSide));
  bool may = CallFromPesFrame<bool>(s, pes_fn_140A64030, man, kCheck, squad, second);
  if (may) {
    CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), place::TeamOfMan(int32_t(man)));  // the answer is dropped
    may = place::IsTallAndGoodInTheAir(
        [&](int which) { return int(CallFromPesFrame<uint64_t>(s, pes_fn_140A61E00, At<uint64_t>(kept), man, which) & 0xFF); });
  }
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may);
}

// (the marking, the side it is for, a man, another, the taker): al. Would the two marking lines cross? Asked before a mark is handed on
// (marking/continuity): the man whose entry in the marking holds `taker` is looked up; without one the answer is no.
void MarkingLinesCross(PesState& s) {
  const int32_t* marks = &At<int32_t>(s.gpr[RCX]);
  const uint32_t side = At<uint32_t>(s.gpr[RDX] + 0x10);
  const uint32_t before = uint32_t(s.gpr[R8]), his = uint32_t(s.gpr[R9]);
  const uint32_t taker = At<uint32_t>(s.gpr[RSP] + 0x28);
  int k = 0;
  while (k < kTeamSize && uint32_t(marks[k]) != taker) ++k;
  bool cross = false;
  if (k < kTeamSize) {
    const StackRoom room(s, 0x38);
    const auto stands = [&](uint32_t man) {
      return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kBodyPosition;
    };
    const Vec3 marked = At<Vec3>(stands((side == 0 ? 1 : 0) * kTeamSize + k));
    const uint64_t of_his = stands(his), of_before = stands(before), of_taker = stands(taker);
    // Two segments: (before, his) and (taker, the man found), as 0x140A900E0 takes them.
    cross = CallFromPesFrame<bool>(s, pes_fn_140A900E0, of_before, of_his, of_taker, AddressOf(marked));
  }
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(cross);
}

// (the asker, +4 his number): al. keeper_rush asks it of itself before trusting the opponent's time.
void BallOverHim(PesState& s) {
  const uint32_t man = At<uint32_t>(s.gpr[RCX] + 4);
  constexpr uint64_t kMainBallObject = 0x40, kHeightByte = 0x31;
  const StackRoom room(s, 0x48);
  const uint64_t main = Main();
  const uint64_t ball = At<uint64_t>(main + kMainBallObject);
  const uint64_t info = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main, man);
  const uint64_t self = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, info);
  const float reach = place::ReachHeightMetres(At<uint8_t>(self + kHeightByte));
  CallFromPesFrame<float>(s, pes_fn_141E532D0);  // dropped
  const bool over = place::BallGoesOver(
      reach, [&](uint8_t ahead) { return At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, uint32_t{ahead}) + 4); },
      [&] { return CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) / 6; }, [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); });
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(over);
}

// (the checker: 0x140A627E0 takes it, +0x18 what the choice knows; a man, unused; a point): al
void ShortBallHeFaces(PesState& s) {
  const uint64_t checker = s.gpr[RCX];
  const Vec3& to = At<Vec3>(s.gpr[R8]);
  constexpr uint64_t kKnows = 0x18, kFromX = 0x2482C, kFromZ = 0x24834;
  const StackRoom room(s, 0x28);
  const uint32_t owner = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, checker, 0);
  bool may = false;
  if (owner <= 21) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const bool dead_ball_taken = At<int32_t>(match + kMatchPlay) != kInPlay && At<int32_t>(match + kMatchRestartStep) == 2;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), owner);
    const uint64_t knows = At<uint64_t>(checker + kKnows);
    const place::Point from{At<float>(knows + kFromX), 0, At<float>(knows + kFromZ)}, point{to.x, 0, to.z};
    const float bearing =
        place::BearingDegrees(from, point, [&](float x, float z) { return CallFromPesFrame<float>(s, pes_fn_140A92D40, x, z); });
    if (dead_ball_taken || place::FacesEnough(CallFromPesFrame<float>(s, pes_fn_140481B00, body + kBodyHeading, bearing)))
      may = place::WithinShortBall(from, {to.x, 0, to.z});
  }
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may);
}

// (what the choice knows, a side): al
void WayForwardOpen(PesState& s) {
  const uint64_t knows = s.gpr[RCX];
  const uint32_t side = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kTeamAttackByte = 0x254;
  const StackRoom room(s, 0x68);
  const auto answer = [&](bool open) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(open); };
  const uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, knows, side);
  if (man > 21) return answer(false);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchRestart) != 1 && At<int32_t>(match + kMatchRestartStep) == 2) return answer(true);

  if (CallFromPesFrame<bool>(s, pes_fn_140A4E250, knows, man, 1.0f, 0)) return answer(false);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  float attack = 0;
  CallFromPesFrame(s, pes_fn_140A4F210, AddressOf(attack), uint32_t{At<uint8_t>(team + kTeamAttackByte)});
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, knows, man, attack, place::kSpaceConeDegrees, place::kSpaceAheadMetres, 0, 1, 0.0f))
    return answer(false);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const float per_frame = kPitchPaceForVelocity / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  answer(place::GoesForward(CallFromPesFrame<float>(s, pes_fn_140458740, body, per_frame), attack));
}

// (what the choice knows, a man): al
void OpenWayAhead(PesState& s) {
  const uint64_t knows = s.gpr[RCX];
  const int man = int32_t(s.gpr[RDX]);
  constexpr uint64_t kKinds = 0xA2A0, kTeamHeadingNow = 0x250, kTeamAttackByte = 0x254, kKnows = 0x18, kBallSpot = 0x2482C;
  constexpr uint64_t kMainPitch = 0x2AA8, kPitchHalfWidth = 0x14, kPitchLine = 0x20;
  using W = place::OpenWay;
  const StackRoom room(s, 0x88);
  const auto answer = [&](bool open) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(open); };
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), place::TeamOfMan(man));
  const int in_team = uint32_t(man) <= 21 ? man % kTeamSize : 0;
  const uint32_t kind = At<uint32_t>(team + kKinds + 4 * in_team);
  if (kind != W::kKindAlwaysAsked && !CallFromPesFrame<bool>(s, pes_fn_1405A4790, knows, kind, 0, 1, 0)) return answer(false);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  const float own_x = At<float>(body + kBodyPosition), own_z = At<float>(body + kBodyPosition + 8);
  if (std::fabs(own_z) > At<float>(pitch + kPitchHalfWidth) - W::kInsideTouchline) return answer(false);
  const uint64_t aim = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
  const float moving = place::BearingDegrees({own_x, 0, own_z}, {At<float>(aim), 0, At<float>(aim + 8)},
                                             [&](float x, float z) { return CallFromPesFrame<float>(s, pes_fn_140A92D40, x, z); });
  const float heading = At<float>(team + kTeamHeadingNow);
  if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, moving)) > W::kMostOffHeading) return answer(false);
  const float direction = float(At<int8_t>(team + kTeamAttackByte));
  if (direction * own_x > At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine) + W::kPastLine) return answer(false);
  const uint64_t ball = At<uint64_t>(knows + kKnows) + kBallSpot;
  if (W::kAcrossFromBall > std::fabs(own_z - At<float>(ball + 8))) return answer(false);
  // He must not be past the ball, towards the goal he attacks, by more than 1 m.
  if (CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(ball), own_x, uint32_t{At<uint8_t>(team + kTeamAttackByte)}, 1.0f)) return answer(false);
  const auto somebody = [&](float way, float degrees, float metres) {
    return CallFromPesFrame<bool>(s, pes_fn_140A4E720, knows, uint32_t(man), way, degrees, metres, 0, 0, 0.0f);
  };
  if (somebody(heading, W::kFarConeDegrees, W::kFarConeMetres)) return answer(false);
  if (somebody(moving, W::kFarConeDegrees, W::kFarConeMetres)) return answer(false);
  answer(!somebody(heading, W::kNearConeDegrees, W::kNearConeMetres));
}

// (-, out): out, a point of the goal line: x, y the height, z across
void AimInTheGoal(PesState& s) {
  const uint64_t out = s.gpr[RDX];
  constexpr uint64_t kMainPitch = 0x2AA8, kMainBallObject = 0x40, kMainCounter = 0x360, kMainPad = 0x3B0;
  constexpr uint64_t kGoalHalfWidth = 8, kGoalHeight = 0xC;
  // PES's jump table of the six cases; which number takes which case is read from it (OPEN as a list).
  constexpr uint64_t kCases = 0x142134C08;
  enum : uint32_t { kHalfPlus = 0x2134B2C, kLowPlus = 0x2134B33, kHalfMiddle = 0x2134B3C, kHighMinus = 0x2134B46, kHalfMinus = 0x2134B54, kLowMinus = 0x2134B61 };
  using place::Across, place::Height;
  const StackRoom room(s, 0x68);
  const uint64_t main = Main();
  Vec3& aim = At<Vec3>(out);
  aim = {};
  const uint64_t pitch = At<uint64_t>(main + kMainPitch);
  const uint64_t ball = At<uint64_t>(main + kMainBallObject);
  const int counter = At<int32_t>(At<uint64_t>(main + kMainCounter));
  const float post = At<float>(pitch + kGoalHalfWidth), bar = At<float>(pitch + kGoalHeight);
  const float side = (post - place::kBallRadius) * place::kOfTheWayToThePost;
  const float high = (bar - place::kBallRadius) * place::kOfTheWayToThePost, half = bar * 0.5f;
  const int number = counter % 7;
  const float ball_x = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
  aim.x = (0 > ball_x ? -1.0f : 1.0f) * At<float>(pitch);

  const auto set_across = [&](Across a) { aim.z = a == Across::kPlus ? side : a == Across::kMinus ? -side : 0; };
  const auto set_height = [&](Height h) {
    if (h == Height::kLow)
      At<uint32_t>(out + 4) = place::kLowBits;
    else
      aim.y = h == Height::kHigh ? high : half;
  };
  place::GoalAim of_number{Across::kPlus, Height::kHigh};  // 0, 7 and a counter below nought
  if (uint32_t(number - 1) <= 5) {
    switch (At<uint32_t>(kCases + 4 * uint64_t(number - 1))) {
      case kHalfPlus: of_number = {Across::kPlus, Height::kHalf}; break;
      case kLowPlus: of_number = {Across::kPlus, Height::kLow}; break;
      case kHalfMiddle: of_number = {Across::kMiddle, Height::kHalf}; break;
      case kHighMinus: of_number = {Across::kMinus, Height::kHigh}; break;
      case kHalfMinus: of_number = {Across::kMinus, Height::kHalf}; break;
      case kLowMinus: of_number = {Across::kMinus, Height::kLow}; break;
    }
  }
  set_height(of_number.height);
  set_across(of_number.across);

  const uint64_t pad = At<uint64_t>(Main() + kMainPad);
  if (pad != 0) {
    if (const uint64_t buttons = CallFromPesFrame<uint64_t>(s, pes_fn_140A43110, pad)) {
      const place::GoalAim pressed = place::AimOfButtons(buttons);
      set_across(pressed.across);
      set_height(pressed.height);
    }
  }
  s.gpr[RAX] = out;
}

// (the teams, a man, his team's record or 0): al
void AfterTheEvent(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const int man = int32_t(s.gpr[RDX]);
  uint64_t team = s.gpr[R8];
  constexpr uint64_t kMainSheets = 0x180, kSheets = 24, kSheetBytes = 116, kSheetMan = 0x20, kSheetMayByte = 0xD;
  constexpr uint64_t kTeamHasTheBall = 0x255, kTeamPlaceRoles = 0x558, kTeamChances = 0x224, kMatchFrame = 0x1198, kTeamsEvents = 0xE0;
  constexpr uint64_t kAbilityByte = 0x15, kFlags = 0x40;
  constexpr uint32_t kSpecialFlag = 23, kEvent = 12, kNobodysInstruction = 13, kPlaceInstruction = 14;
  const StackRoom room(s, 0x48);
  const auto answer = [&](bool does) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(does); };
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchPlay) != kInPlay) return answer(false);
  const uint64_t sheets = At<uint64_t>(Main() + kMainSheets);
  if (uint32_t(man) <= 21)
    for (uint64_t k = 0; k < kSheets; ++k)
      if (At<int32_t>(sheets + k * kSheetBytes + kSheetMan) == man) {
        if (At<uint8_t>(sheets + k * kSheetBytes + kSheetMayByte) == 0) return answer(false);
        break;
      }
  const int side = place::TeamOfMan(man);
  if (team == 0) team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  if (man == At<int32_t>(team + kTeamChaser) || At<uint8_t>(team + kTeamHasTheBall) != 0) return answer(false);
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side, kNobodysInstruction, 255)) return answer(false);
  const int in_team = uint32_t(man) <= 21 ? man % kTeamSize : 0;
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side, kPlaceInstruction, At<uint32_t>(team + kTeamPlaceRoles + 4 * in_team))) return answer(false);
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E940, At<uint64_t>(teams + kTeamsEvents), kEvent);
  const uint32_t since = At<uint32_t>(match + kMatchFrame) - At<uint32_t>(event + 4);
  const uint32_t window = uint32_t(int64_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * place::kSecondsAfter + 0.5f));
  if (window < since) return answer(false);

  const uint64_t info = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), uint32_t(man));
  float ability = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, info) + kAbilityByte);
  const uint64_t sheet = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, info);
  if ((At<uint32_t>(sheet + kFlags) >> kSpecialFlag & 1) != 0 &&
      CallFromPesFrame<uint32_t>(s, pes_fn_140A62960, teams, side) == uint32_t(man))
    ability = 99.0f;
  const float other = float(uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A58550, info)));
  answer(!(At<float>(team + kTeamChances + 4 * in_team) >= place::ChanceAfterTheEvent(ability, other)));  // no number: yes, as PES
}

// (the slots, a man or 11 and up for nobody in particular, the slot, the sheets): al
void SlotMayBeTaken(PesState& s) {
  const uint64_t slots = s.gpr[RCX], sheets = s.gpr[R9];
  const int what = int32_t(s.gpr[RDX]), n = int32_t(s.gpr[R8]);
  constexpr uint64_t kSlotBytes = 296, kHandle = 0xD8, kBusy = 0x1C8, kState = 0xC0, kByte = 0xA9;
  constexpr uint64_t kOwnerNow = 0x14351AE34, kOwnerTag = 0x14351AE30, kSheetBytes = 116, kSheetHere = 3, kSheetHeld = 6, kSheetMan = 0x24;
  constexpr int kSlots = 40;
  const StackRoom room(s, 0x28);
  const auto answer = [&](bool may) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may); };
  if (n >= kSlots) return answer(false);
  const uint64_t slot = uint32_t(n) < uint32_t(kSlots) ? slots + int64_t(n) * kSlotBytes : slots;
  const uint32_t current = At<uint32_t>(kOwnerNow);
  if (!place::HandleAllows(At<uint64_t>(slot + kHandle), current, At<uint16_t>(kOwnerTag))) return answer(false);
  if (At<uint8_t>(slot + kBusy) != 0) return answer(false);
  if (what < 11) {
    const uint64_t of = CallFromPesFrame<uint64_t>(s, pes_fn_140A3B320, slots, n);
    const uint32_t k = CallFromPesFrame<uint32_t>(s, pes_fn_14043B870, sheets, of);
    if (k >= 24) return answer(true);
    const uint64_t sheet = sheets + k * kSheetBytes;
    if (At<uint8_t>(sheet + kSheetHere) == 0 || At<uint8_t>(sheet + kSheetHeld) != 0) return answer(true);
    return answer(At<uint32_t>(sheet + kSheetMan) > 21);
  }
  if (!CallFromPesFrame<bool>(s, pes_fn_141084130, slot + kHandle)) return answer(false);
  answer(At<int32_t>(slot + kState) == 0 && At<uint8_t>(slot + kByte) == 0);
}

// (what the asker keeps: [0] the teams; a man): al. An event: +0 kind, +4 side (and with it a man's key), +0x10 frame, +0x2C, +0x50 where.
void NeitherShotNorBackPass(PesState& s) {
  const uint64_t asker = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kTeamsEvents = 0xE0, kEventSide = 4, kEventFrame = 0x10, kEventFlag = 0x2C, kEventWhere = 0x50;
  constexpr uint64_t kMatchFrame = 0x1198, kMainPitch = 0x2AA8, kPitchPost = 8, kTeamAttackByte = 0x254, kTeamRoles = 0x4C00;
  constexpr uint64_t kDepth = 0xB8, kOlder = 0x30, kNewer = 0x20, kKey = 0xD8;
  const uint64_t entry = s.gpr[RSP], base = entry - kDepth;
  const auto answer = [&](bool neither) {
    s.gpr[RSP] = entry;
    s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(neither);
  };
  s.gpr[RSP] = base;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t events = At<uint64_t>(At<uint64_t>(asker) + kTeamsEvents);
  const uint32_t side = man >= 11 && man < 22 ? 1 : 0;
  const auto event = [&](int k) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, k); };

  int first = 0;  // the newest event that is this man's matter
  for (;; ++first) {
    if (first == place::kEvents) return answer(true);
    At<uint64_t>(base + kKey) = CallFromPesFrame<uint64_t>(s, pes_fn_140A62FE0, At<uint64_t>(asker), man);
    const uint64_t e = event(first);
    if (CallFromPesFrame<bool>(s, pes_fn_140A60300, e + kEventSide, base + kKey)) break;
  }

  int theirs = -1, struck = -1;  // the newest event of the other side's play, and the one that sent the ball off
  bool back = false;
  for (int k = first; k < place::kEvents; ++k) {
    const uint64_t e = event(k);
    if (At<int32_t>(e) == place::kKindIgnored) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A60530, e + kEventSide)) continue;
    if (At<uint32_t>(e + kEventSide) == side) {
      if (theirs != -1) {
        back = true;
        break;
      }
      const int kind = At<int32_t>(e);
      if (kind < 8 || kind > 13) return answer(true);
      continue;
    }
    const int kind = At<int32_t>(e);
    if (theirs == -1) theirs = k;
    if (kind == place::kKindAfterShot) {
      if (theirs != k) {
        const uint32_t since = At<uint32_t>(match + kMatchFrame) - At<uint32_t>(event(theirs) + kEventFrame);
        if (CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) < since) break;
      }
      struck = k;
      break;
    }
    if (kind == 10 || kind == 13) {
      if (theirs == k) theirs = -1;
      continue;
    }
    if (theirs == k) struck = k;
    break;
  }
  if (theirs == -1) return answer(true);

  if (!back && struck != -1) {
    // Their ball: is it on its way into his goal?
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const uint32_t opponents = side ^ 1;
    const float direction = float(At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), opponents) + kTeamAttackByte));
    const int kind = At<int32_t>(event(first));
    if (kind <= 0) return answer(false);
    if (kind <= 7) return answer(true);
    if (uint32_t(kind - 10) > 3) return answer(false);
    for (int k = struck; first < k; --k) {
      const uint64_t older = event(k);  
      const uint64_t newer = event(k - 1);
      CallFromPesFrame<void>(s, pes_fn_140A6CBD0, older + kEventWhere, base + kOlder);
      CallFromPesFrame<void>(s, pes_fn_140A6CBD0, newer + kEventWhere, base + kNewer);
      if (k != struck) {
        if (At<uint32_t>(newer + kEventFrame) - At<uint32_t>(older + kEventFrame) < 6) continue;
      } else if (At<uint8_t>(older + kEventFlag) != 0)
        continue;
      const Vec3& from = At<Vec3>(base + kOlder);
      const Vec3& to = At<Vec3>(base + kNewer);
      if (place::MissesTheGoal(to.x, to.z, from.x, from.z, direction, At<float>(pitch), At<float>(pitch + kPitchPost))) return answer(true);
    }
    return answer(false);
  }

  // A ball back: only to the goalkeeper, within a second.
  const uint32_t second = CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0);
  const uint64_t of_theirs = event(theirs);
  const uint64_t of_first = event(first);
  if (second < At<uint32_t>(of_first + kEventFrame) - At<uint32_t>(of_theirs + kEventFrame)) return answer(true);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t newest = event(0);
  const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, At<uint64_t>(asker), At<uint64_t>(newest + kEventSide));
  if (holder > 21) return answer(true);
  if (At<int32_t>(team + kTeamRoles + 4 * (holder % kTeamSize)) != 0 || theirs != 1) return answer(true);
  const int kind = At<int32_t>(newest);
  answer(!(kind == 8 || kind == 10));
}

// (the asker: [0] what the choice knows, +0x10 its side; a man; a place, narrowed in z)
void NarrowHisPlace(PesState& s) {
  const uint64_t asker = s.gpr[RCX], at = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kSide = 0x10, kKnows = 0x18, kBallX = 0x2482C, kBallZ = 0x24834, kOfTeam = 0xC48, kPlaceHeld = 0x87D0, kHowMany = 0x8769;
  constexpr uint64_t kTeamAttackByte = 0x254, kMainPitch = 0x2AA8, kPitchWidth = 4, kPitchNarrow = 0x14, kPitchBox = 0x18, kPitchBoxHalfWidth = 0x1C;
  const StackRoom room(s, 0x28);
  const int in_team = man <= 21 ? int(man) % kTeamSize : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asker + kSide));
  if (At<uint32_t>(team + kPlaceHeld + 8 * in_team) != 0) return;
  if (At<uint8_t>(team + kHowMany) > 3 &&
      CallFromPesFrame<bool>(s, pes_fn_1406405C0, At<uint64_t>(asker), team + kOfTeam, man, 0))
    return;
  const uint64_t knows = At<uint64_t>(At<uint64_t>(asker) + kKnows);
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  if (At<float>(pitch + kPitchBoxHalfWidth) > std::fabs(At<float>(knows + kBallZ))) return;
  const float ahead = float(At<int8_t>(team + kTeamAttackByte)) * At<float>(knows + kBallX);
  place::NarrowAtTheBack(ahead, At<float>(pitch + kPitchBox), At<float>(pitch + kPitchWidth), At<float>(pitch + kPitchNarrow), At<float>(at + 8));
}

// (what the choice knows, a side): al
void RoomAhead(PesState& s) {
  const uint64_t knows = s.gpr[RCX];
  const uint32_t side = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kTeamHeadingNow = 0x250, kTeamAttackByte = 0x254, kDepth = 0x98, kSideSlot = 0xA8;
  const uint64_t entry = s.gpr[RSP], base = entry - kDepth;
  At<uint32_t>(base + kSideSlot) = side;  // PES's own slot for the argument
  s.gpr[RSP] = base;
  const auto answer = [&](bool room) {
    s.gpr[RSP] = entry;
    s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(room);
  };
  const uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140A63020, knows, side);
  if (man > 21) return answer(false);
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E250, knows, man, place::kRoomAroundMetres, 0)) return answer(false);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, knows, man, At<float>(team + kTeamHeadingNow), place::kRoomConeDegrees, place::kRoomMetres, 0, 1, 0.0f))
    return answer(false);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const place::RoomBox box = place::BoxAhead(At<float>(body + kBodyPosition), At<float>(body + kBodyPosition + 8),
                                             float(At<int8_t>(team + kTeamAttackByte)));
  const uint32_t others = CallFromPesFrame<uint32_t>(s, pes_fn_140456EA0, base + kSideSlot);
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t other = others * kTeamSize + k;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (other > 21 || At<uint8_t>(match + kMatchOnPitch + other) == 0) continue;
    const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other) + kBodyPosition;
    if (place::InBox(box, At<float>(at), At<float>(at + 8))) return answer(false);
  }
  answer(true);
}

// (the record, a kind): frames
void HowLongToWait(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  const int kind = int32_t(s.gpr[RDX]);
  constexpr uint64_t kOff = 0x78, kNumber = 0x60, kTableTwoAndFive = 0x142BEF098, kTableThree = 0x142BEF0B8;
  const StackRoom room(s, 0x38);
  uint32_t sixtieths = 0;
  if (At<int32_t>(record + kOff) == 0 && (kind == 2 || kind == 5 || kind == 3)) {
    const int step = place::WaitStep(CallFromPesFrame<int32_t>(s, pes_fn_140A60340, record + kNumber));
    sixtieths = uint32_t(int64_t(At<float>((kind == 3 ? kTableThree : kTableTwoAndFive) + 4 * step)));
  }
  s.gpr[RAX] = place::WaitFrames(sixtieths, CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0));
}

// (out: the flag, the asker: +4 his number, +0x38 what the choice knows; a point): al is always 0
void IsThePointFree(PesState& s) {
  const uint64_t flag = s.gpr[RCX], asker = s.gpr[RDX], point_at = s.gpr[R8];
  const int man = At<int32_t>(asker + 4);
  const uint64_t knows = At<uint64_t>(asker + 0x38);
  const StackRoom room(s, 0x38);
  const uint32_t opponents = uint32_t(place::TeamOfMan(man)) ^ 1;
  const bool over = CallFromPesFrame<bool>(s, pes_fn_1405082D0, asker);
  const place::FreeAround free = place::HowFreeMustItBe(over);
  const uint8_t ahead = free.ahead_quarter_seconds ? uint8_t(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) >> 2) : 0;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4F720, knows, point_at, opponents, free.metres, ahead, uint16_t{0})) At<uint8_t>(flag) = 1;
  s.gpr[RAX] = s.gpr[RAX] & ~uint64_t{0xFF};
}

// (the record): al
void ThingIsDue(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  const bool due = place::IsDue({.at = At<float>(record + 0x170),
                                 .now = At<float>(record + 0x184),
                                 .switched = (At<uint32_t>(record + 0x16C) & 1) != 0,
                                 .count_a = At<int32_t>(record + 0x17C),
                                 .count_b = At<int32_t>(record + 0x178)});
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(due);
}

// (-, the asker, his number's address, out: flag, and on the stack: the flag to test, out: a heading, out: which of the two)
void TurningTheOtherWay(PesState& s) {
  const uint64_t self = s.gpr[RDX], man_at = s.gpr[R8], flag_out = s.gpr[R9];
  const uint64_t entry = s.gpr[RSP];
  const uint64_t found = At<uint64_t>(entry + 0x28), heading_out = At<uint64_t>(entry + 0x30), which_out = At<uint64_t>(entry + 0x38);
  constexpr uint64_t kMoveFlags = 8, kFrame = 0x1A, kFrames = 0x1C, kHeadingOfMove = 0x11C, kTurnOfMove = 0x60, kFacing = 0x554;
  constexpr uint64_t kPlay = 0x40, kOfSelf = 8, kNumber = 0x60, kRecords = 0x228D4, kRecordBytes = 88, kByMan = 0x16A8;
  constexpr uint32_t kTurnFlag = 11;
  const uint64_t play = At<uint64_t>(self + kPlay), of_self = At<uint64_t>(self + kOfSelf);
  s.gpr[RSP] = entry - 0xC8;
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(man_at));
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(man_at));
  const auto motion_way = [&] { return CallFromPesFrame<float>(s, pes_fn_140A58310, of_self); };
  if (motion_way() > 0) {
    float heading = 0;
    // The two cases are the same test; they differ in where the heading and the direction of the play come from.
    const auto test = [&](float direction, float body_to_move, uint32_t which) {
      if (!place::TurnsTheOtherWay(place::Wrapped180(heading - direction), body_to_move)) return;
      At<uint8_t>(found) = 1;
      At<uint32_t>(which_out) = which;
    };
    if ((At<uint32_t>(move + kMoveFlags) >> kTurnFlag & 1) != 0) {
      if (int(At<uint16_t>(move + kFrame)) >= int(At<uint16_t>(move + kFrames)) - 8) {
        heading = At<float>(move + kHeadingOfMove);
        const int64_t number = At<int32_t>(self + kNumber);
        const uint64_t record = play + kRecords + (number < 22 ? number * kRecordBytes : 0);
        const uint64_t direction_at = record + kByMan + 4 * int64_t(At<int32_t>(man_at));
        const float direction = place::Heading360(At<float>(direction_at));
        const float raw = At<float>(direction_at);
        const float way = motion_way();
        test(direction, CallFromPesFrame<float>(s, pes_fn_14043A0A0, raw, way), 4);
      }
    } else if (At<uint16_t>(move + kFrame) <= At<uint16_t>(move + kFrames) && 180.0f >= std::fabs(At<float>(move + kTurnOfMove))) {
      heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, body + kFacing, entry + 0x18, At<float>(move + kTurnOfMove)));
      const auto of_play = [&] {
        return CallFromPesFrame<float>(s, pes_fn_140439FE0, play, At<uint32_t>(self + kNumber), At<uint32_t>(man_at));
      };
      const float direction = place::Heading360(of_play());
      const float way = motion_way();
      const float again = of_play();
      test(direction, CallFromPesFrame<float>(s, pes_fn_14043A0A0, again, way), 5);
    }
    if (At<uint8_t>(found) != 0) {
      At<uint8_t>(flag_out) = 1;
      At<float>(heading_out) = heading;
    }
  }
  s.gpr[RSP] = entry;
}

// (the asker: +8 its side, +0x20 the ones already chosen): the place of the defender, or 255
void WhichDefenderToGiveUp(PesState& s) {
  const uint64_t asker = s.gpr[RCX];
  constexpr uint64_t kSide = 8, kTaken = 0x20, kTeamRoles = 0x4C00, kMainSheets = 0x180;
  constexpr int kWhatToRate = 13;
  const StackRoom room(s, 0xC8);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asker + kSide));
  const uint64_t squad = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), At<uint32_t>(asker + kSide));
  const uint64_t sheets = At<uint64_t>(Main() + kMainSheets);
  const int64_t side = At<int32_t>(asker + kSide);
  const auto slot = [&](int in_team) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A3AE30, squad, in_team); };
  s.gpr[RAX] = uint32_t(place::DefenderToGiveUp(
      [&](int in_team) {
        const uint64_t man = uint64_t(side * kTeamSize + in_team);
        return man <= 21 && At<uint8_t>(match + kMatchOnPitch + man) != 0;
      },
      [&](int in_team) { return At<pes::Role>(team + kTeamRoles + 4 * in_team); },
      [&](int in_team) {
        const uint64_t of = slot(in_team);
        if (!CallFromPesFrame<bool>(s, pes_fn_140A3AC20, squad, in_team, of, sheets)) return false;
        return !CallFromPesFrame<bool>(s, pes_fn_140A3F390, asker + kTaken, slot(in_team));
      },
      [&](int in_team) { return uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140520E50, asker, in_team, kWhatToRate, 0)); }));
}

// (first, last, the comparison: a place holding its address)
void SortFew(PesState& s) {
  auto* first = reinterpret_cast<place::SortedRecord*>(s.gpr[RCX]);
  auto* last = reinterpret_cast<place::SortedRecord*>(s.gpr[RDX]);
  const uint64_t comparison = s.gpr[R8];
  const uint64_t entry = s.gpr[RSP], base = entry - 0x68;
  s.gpr[RSP] = base;
  place::InsertionSort(
      first, last, At<place::SortedRecord>(base + 0x20),
      [&](const place::SortedRecord& a, const place::SortedRecord& b) {
        return CallFromPesFrame<bool>(s, pes_dispatch_lookup(At<uint64_t>(comparison)).fn, AddressOf(a), AddressOf(b));
      },
      [&](place::SortedRecord* cur) { CallFromPesFrame<void>(s, pes_fn_14063BF40, AddressOf(*first), AddressOf(*cur), AddressOf(*(cur + 1))); });
  s.gpr[RSP] = entry;
}

// (out: the destination handed back, first run, its end, second run, and on the stack: its end, the destination, the comparison, leave the second's rest)
void MergeRuns(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  auto* a = reinterpret_cast<place::SortedRecord*>(s.gpr[RDX]);
  auto* a_end = reinterpret_cast<place::SortedRecord*>(s.gpr[R8]);
  auto* b = reinterpret_cast<place::SortedRecord*>(s.gpr[R9]);
  const uint64_t entry = s.gpr[RSP], base = entry - 0xA8;
  auto* b_end = reinterpret_cast<place::SortedRecord*>(At<uint64_t>(entry + 0x28));
  const uint64_t to = At<uint64_t>(entry + 0x30), comparison = At<uint64_t>(entry + 0x38);
  const bool leave_seconds_rest = At<uint8_t>(entry + 0x40) != 0;
  constexpr uint64_t kSink = 0x30, kSinkCount = 0x50, kReturned = 0x58, kCount = 0x20;
  s.gpr[RSP] = base;
  place::MergeWhileBoth(
      a, a_end, b, b_end,
      [&](const place::SortedRecord& x, const place::SortedRecord& y) {
        return CallFromPesFrame<bool>(s, pes_dispatch_lookup(At<uint64_t>(comparison)).fn, AddressOf(x), AddressOf(y));
      },
      [&](const place::SortedRecord& record) { CallFromPesFrame<void>(s, pes_fn_14063C5C0, to, AddressOf(record)); });
  const auto release = [&](uint64_t of) {
    if (of != 0) CallFromPesFrame<void>(s, pes_fn_140227930, of);
  };
  const auto copy_rest = [&](place::SortedRecord* from, place::SortedRecord* end) {
    for (int k = 0; k < 4; ++k) At<uint64_t>(base + kSink + 8 * k) = 0;
    At<uint64_t>(base + kSinkCount) = At<uint64_t>(to + kCount);
    const uint64_t got = CallFromPesFrame<uint64_t>(s, pes_fn_14063C0F0, base + kReturned, uint64_t(from), uint64_t(end), base + kSink);
    At<uint64_t>(to + kCount) = At<uint64_t>(got + kCount);
    release(At<uint64_t>(base + kReturned));
  };
  copy_rest(a, a_end);
  if (!leave_seconds_rest) copy_rest(b, b_end);
  for (int k = 0; k < 4; ++k) At<uint64_t>(out + 8 * k) = 0;
  At<uint64_t>(out + kCount) = At<uint64_t>(to + kCount);
  release(At<uint64_t>(to));
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

// (the teams, a man, his record of the match)
void CountHowHeWonIt(PesState& s) {
  const uint64_t teams = s.gpr[RCX], record = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  constexpr uint64_t kTeamsEvents = 0xE0, kCount65C = 0x65C, kCount650 = 0x650;
  const uint64_t entry = s.gpr[RSP], base = entry - 0x38, key = base + 0x40;
  s.gpr[RSP] = base;
  const uint32_t owner = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  const uint64_t events = At<uint64_t>(teams + kTeamsEvents);
  if (owner == man && CallFromPesFrame<uint32_t>(s, pes_fn_140A3E840, events, 0) <= 1) {
    for (int k = 0; k < place::kEventsLookedAt; ++k) {
      const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, k);
      if (place::IsPassedOver(At<int32_t>(event))) continue;
      const uint64_t squad = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), place::TeamOfMan(int32_t(man)));
      At<uint64_t>(key) = CallFromPesFrame<uint64_t>(s, pes_fn_140A62F20, squad, man);
      if (!CallFromPesFrame<bool>(s, pes_fn_140A60320, event + 4, key)) {
        const int kind = At<int32_t>(event);
        if (kind == place::kCountedAt65C) ++At<uint32_t>(record + kCount65C);
        if (kind == place::kCountedAt650) ++At<uint32_t>(record + kCount650);
      }
      break;
    }
  }
  s.gpr[RSP] = entry;
}

// (first, last, a value, the comparison): the first record the value belongs before
void FindTheFirstAfter(PesState& s) {
  auto* first = reinterpret_cast<place::SortedRecord*>(s.gpr[RCX]);
  auto* last = reinterpret_cast<place::SortedRecord*>(s.gpr[RDX]);
  const uint64_t value = s.gpr[R8], comparison = s.gpr[R9];
  const StackRoom room(s, 0x38);
  s.gpr[RAX] = reinterpret_cast<uint64_t>(place::FirstAfter(first, last, [&](const place::SortedRecord& record) {
    return CallFromPesFrame<bool>(s, pes_dispatch_lookup(At<uint64_t>(comparison)).fn, value, AddressOf(record));
  }));
}

// (the record): itself
void SetUpRecord(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  place::ClearRecord(reinterpret_cast<unsigned char*>(record));
  const StackRoom room(s, 0x28);
  CallFromPesFrame<void>(s, pes_fn_14063A490, record, s.gpr[RDX], s.gpr[R8]);
  s.gpr[RAX] = record;
}
void ZeroRecord(PesState& s) { place::ClearRecord(reinterpret_cast<unsigned char*>(s.gpr[RCX])); }

// (the record): itself, its three counts at 1
void ThreeOnes(PesState& s) {
  int32_t* of = &At<int32_t>(s.gpr[RCX]);
  of[1] = of[0] = of[2] = 1;
  s.gpr[RAX] = s.gpr[RCX];
}
// (the record, a number's address): al, is it the record's second
void IsTheSecondOfRecord(PesState& s) {
  const bool same = At<uint32_t>(s.gpr[RCX] + 4) == At<uint32_t>(s.gpr[RDX]);
  s.gpr[RAX] = (At<uint32_t>(s.gpr[RDX]) & ~uint64_t{0xFF}) | uint64_t(same);
}
// (out, the teams, a side): three of the side's switches
void ThreeSwitchesOfSide(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX];
  const int side = int32_t(s.gpr[R8]);
  if (side >= 2) return;
  const StackRoom room(s, 0x28);
  const auto of = [&](int which) { return CallFromPesFrame<uint32_t>(s, pes_fn_140A62180, teams, side, which); };
  At<uint32_t>(out + 4) = of(1);
  At<uint32_t>(out) = of(0);
  At<uint32_t>(out + 8) = of(2);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A716C0, ReadMap)
PES_REPLACE_ANSWERS(1405DFC70, HisLook, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(1405DFE40, HisSpot, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(1405E0010, Wish, 4)
PES_REPLACE_ANSWERS(140698950, InZone, 1)
PES_REPLACE_ANSWERS(1405A5FF0, StrikerForTheCross, 1)
PES_REPLACE_ANSWERS(14061B590, AirTarget, 1)
PES_REPLACE_ANSWERS(14052A080, MarkingLinesCross, 1)
PES_REPLACE_ANSWERS(1405082D0, BallOverHim, 1)
PES_REPLACE_ANSWERS(1406613F0, ShortBallHeFaces, 1)
PES_REPLACE_ANSWERS(1405A5240, WayForwardOpen, 1)
PES_REPLACE_ANSWERS(140644650, OpenWayAhead, 1)
PES_REPLACE_ANSWERS(142134A40, AimInTheGoal, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(140A54220, AfterTheEvent, 1)
PES_REPLACE_ANSWERS(140A3AC20, SlotMayBeTaken, 1)
PES_REPLACE_ANSWERS(14050D8C0, NeitherShotNorBackPass, 1)
PES_REPLACE(140631420, NarrowHisPlace, {s.gpr[R8] + 8, 4})
PES_REPLACE_ANSWERS(1405A5670, RoomAhead, 1)
PES_REPLACE_ANSWERS(142110700, HowLongToWait, 4)
PES_REPLACE_ANSWERS(140587920, IsThePointFree, 1, {s.gpr[RCX], 1})
PES_REPLACE_ANSWERS(140699750, ThingIsDue, 1)
PES_REPLACE(140679D00, TurningTheOtherWay, {s.gpr[R9], 1}, {At<uint64_t>(s.gpr[RSP] + 0x28), 1}, {At<uint64_t>(s.gpr[RSP] + 0x30), 4},
            {At<uint64_t>(s.gpr[RSP] + 0x38), 4})
PES_REPLACE_ANSWERS(140521BB0, WhichDefenderToGiveUp, 4)
PES_REPLACE(14063BD70, SortFew, {s.gpr[RCX], s.gpr[RDX] - s.gpr[RCX]})
PES_REPLACE_ANSWERS(14063B450, MergeRuns, 8, {s.gpr[RCX], 40}, {pes::At<uint64_t>(s.gpr[RSP] + 0x30) + 0x20, 8})
PES_REPLACE(140923B40, CountHowHeWonIt, {s.gpr[R8] + 0x650, 4}, {s.gpr[R8] + 0x65C, 4})
PES_REPLACE_ANSWERS(14063C360, FindTheFirstAfter, 8)
PES_REPLACE_ANSWERS(14063A290, SetUpRecord, 8, {s.gpr[RCX], 0x74})
PES_REPLACE(14063A3B0, ZeroRecord, {s.gpr[RCX], 0x74})
PES_REPLACE_ANSWERS(14063A370, ThreeOnes, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(14063A3A0, IsTheSecondOfRecord, 1)
PES_REPLACE(14063A420, ThreeSwitchesOfSide, {s.gpr[RCX], 12})
