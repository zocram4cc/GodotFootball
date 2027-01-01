// 0x140664EE0, the list a run's point has to pass: PES's order of checks. Only this file knows PES's calling convention and addresses.
#include <cmath>

#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

// PES's functions this calls.
#define PES_FUNCTIONS(X) \
  X(140591B70) X(140A48A30) X(140A48A10) X(140A4F210) X(141E5D4C0) X(14066F080) X(1406697B0) X(140596470) X(14066CC20) X(140661550) X(1406705D0) \
  X(14066AF40) X(140A3E190) X(140A4FEA0) X(1405A0EC0) X(14066F200) X(1406683A0) X(1406693E0) X(140667B90) X(1406680E0) X(14066CE40) X(140676210) \
  X(1406749C0) X(1406612B0) X(140A63950) X(140A489D0) X(140A64030) X(1405A0A70) X(140A50250) X(14066BDE0) X(140A62180) X(1405A2590) X(1405A0D20) \
  X(140A4C9A0) X(14066D100) X(140668620) X(140643A30) X(140439E50) X(140481B00) X(140593E30) X(140660EA0) X(140660220) X(14065FF20) X(140660CC0) \
  X(140596010) X(14066A5A0) X(14066A200) X(14066DAD0) X(140A62850) X(140439EF0) X(14043A0A0) X(140675DE0) X(140676010) X(140A62960) X(140A53DA0) \
  X(140A53DF0) X(14066D250) X(1406711D0) X(140670E20) X(140663750) X(140663440) X(140664200) X(140664320) X(140664CA0) X(140663970) X(14066B980) \
  X(140667480) X(140667310) X(14066F450) X(140662D60) X(140662A10) X(140663E70) X(140676530) X(14066F6E0) X(140670230) X(14066FD10) X(140667CB0) \
  X(140671440) X(140670CB0) X(140670A10) X(140670B80) X(140663C50) X(140668D00) X(14066E900) X(14066A880) X(140669940) X(14066CA20) X(140661BE0) \
  X(1406622D0) X(140666B20) X(14066C920) X(14066B6E0) X(14066B590) X(140666F20) X(14066E130) X(1406665D0) X(14066CD50) X(14066E470) X(1406679E0) \
  X(140A627E0) X(140A72180) X(14066E5F0) X(14066ED80) X(14066B210) X(1406676C0) X(14066C7F0) X(14066B070) X(14066A130) X(14068AC40) X(140666710) \
  X(140669080) X(1405A1310) X(1405A3080) X(140674F00) X(1405A2190) X(1406615E0) X(1406627C0) X(14066D720) X(14066D980) X(140A63020) X(140A489F0) \
  X(14124DAD0) X(140A48910) X(141E532D0) X(140A6C6D0) X(1404C8DC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace run = pes::run_point;
using namespace pes::shape;
using pes::At;
using pes::CallFromPesFrame;
using pes::ball_flight::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kPitchBoxLength = 0x18, kPitchBoxHalfWidth = 0x1C, kPitchWideLine = 0x14;
constexpr uint64_t kBodyPosition = 0x55C, kMoveHeading = 0x124, kTeamHeadingNow = 0x250, kTeamAttackByte = 0x254;
constexpr uint64_t kTeamRunKind = 0xA2A0, kTeamPhase = 0xA508, kTeamSetUp = 0xB8E8, kTeamSetMan = 0xB8D4, kTeamSetZ = 0xB8E4;
constexpr uint64_t kCtxKnows = 0x18, kCtxE0 = 0xE0, kKnowsBall = 0x2482C, kKnows72180 = 0x24C6A;
// PES's stack here, from its rsp: what the checks are handed lies in it.
constexpr uint64_t kDepth = 0x148, kLook = 0x48, kAttack = 0x6C, kSetOther = 0x80, kBallBearing = 0x84, kBuffer = 0x90;

// What 0x140591B70 says of the run, at kLook.
struct Look {
  int32_t side;
  float heading;          // of the run, degrees
  float unknown_8;        // OPEN
  float heading_to;       // degrees; compared with the passer's facing
  float unknown_10;       // OPEN
  float distance_squared;  // INF
};

class RunPoint {
 public:
  explicit RunPoint(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), ctx_(s.gpr[RCX]), reach_(s.gpr[R8]), man_(uint32_t(s.gpr[R9])), point_at_(At<uint64_t>(entry_ + 0x28)),
        flags_(At<uint64_t>(entry_ + 0x30)), base_(entry_ - kDepth) {}

  bool May(uint64_t second, float seventh);

 private:
  using Function = void (*)(PesState&);
  template <typename Result = bool, typename... A>
  Result Ask(Function f, A... a) {
    return CallFromPesFrame<Result>(s_, f, a...);
  }
  // The shapes the checks are asked in.
  bool Of(Function f) { return Ask(f, ctx_, base_ + kLook, man_, point_at_); }
  bool OfPoint(Function f) { return Ask(f, ctx_, man_, point_at_); }
  bool OfFlags(Function f) { return Ask(f, ctx_, base_ + kLook, man_, point_at_, flags_); }
  bool OfByte(Function f, uint8_t b) { return Ask(f, ctx_, base_ + kLook, man_, point_at_, b); }
  bool PointFirst(Function f) { return Ask(f, ctx_, man_, point_at_, base_ + kLook, flags_); }

  uint8_t Flag(int k) const { return At<uint8_t>(flags_ + k); }
  uint64_t Team(uint32_t side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  const Look& look() const { return At<Look>(base_ + kLook); }
  const Vec3& Point() const { return At<Vec3>(point_at_); }
  uint64_t Pitch() const { return At<uint64_t>(Main() + kMainPitch); }

  int OpponentsInTheLane(uint64_t own_at, float length, uint32_t but);
  bool NoPasserAgainstIt(uint32_t side);

  PesState& s_;
  const uint64_t entry_, ctx_, reach_;
  const uint32_t man_;
  const uint64_t point_at_, flags_, base_;
};

// Opponents no farther than the point (and 1.5 m) within 19 degrees of the run's heading. With 0x1405A0D20 those within 3.2 m do not count.
int RunPoint::OpponentsInTheLane(uint64_t own_at, float length, uint32_t but) {
  uint8_t count = 0;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t theirs = uint32_t(look().side);
    const uint32_t other = (theirs <= 1 ? theirs == 0 : 0) * kTeamSize + k;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (other > 21 || At<uint8_t>(match + kMatchOnPitch + other) == 0 || other == but) continue;
    const uint64_t body = Body(other);
    const Vec3& own = At<Vec3>(own_at);
    const Vec3& stands = At<Vec3>(body + kBodyPosition);
    const float x = own.x - stands.x, z = own.z - stands.z, squared = z * z + x * x;
    if (squared > length * length) continue;
    const float bearing = Ask<float>(pes_fn_140439EF0, own_at, body + kBodyPosition);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, bearing, look().heading)) > run::kLaneDegrees) continue;
    if (Ask(pes_fn_1405A0D20, ctx_, man_) && run::kLaneClose > squared) continue;
    ++count;
  }
  return count;
}

// The last word: the man of 0x140A63020 (INF: who would play the pass), if he is of little ability 38, must be able to see the point.
bool RunPoint::NoPasserAgainstIt(uint32_t side) {
  constexpr uint64_t kAbilityByte = 0x26, kSideOfBodyByte = 0x34;
  constexpr int kEnough = 3;
  const uint32_t passer = Ask<uint32_t>(pes_fn_140A63020, ctx_, side);
  if (passer > 21) return true;
  const auto sheet = [&] { return Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), passer)); };
  const int ability = At<uint8_t>(sheet() + kAbilityByte);
  if (ability >= kEnough) return true;
  const float weight = run::PasserWeight(ability);
  const float far = weight * 8.0f + 20.0f, squared = look().distance_squared;
  if (squared <= far * far) return true;
  if (Flag(1) == 0 && squared <= 1024.0f) return true;

  Body(passer);  // dropped
  const uint64_t move = Ask<uint64_t>(pes_fn_140A48910, Main(), passer);
  const float facing = At<float>(move + kMoveHeading);
  const uint64_t body = Body(passer);
  const float per_frame = 0.6944444179534912f / Ask<float>(pes_fn_141E532D0);
  const Vec3& velocity = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, body, base_ + kBuffer, per_frame));
  const float x = velocity.x, z = velocity.z, speed_squared = z * z + x * x;
  const float fast = Ask<float>(pes_fn_1404C8DC0, 15.0f);
  const float slow = Ask<float>(pes_fn_1404C8DC0, 5.0f);
  const float slowness = run::Slowness(speed_squared, slow, fast);
  const float near = weight * 15.0f + 22.0f;
  const float off = std::fabs(Ask<float>(pes_fn_14043A0A0, facing, look().heading_to));
  const float most = slowness * 15.0f + 10.0f + weight * 10.0f;
  if (!(off > most) && squared <= near * near) return true;

  const bool other_side = At<uint8_t>(sheet() + kSideOfBodyByte) != 0;  // INF: his stronger foot
  const float turn = Ask<float>(pes_fn_14043A0A0, facing, look().heading_to);
  return other_side == (0.0f > turn);
}

bool RunPoint::May(uint64_t second, float seventh) {
  Ask<void>(pes_fn_140591B70, base_ + kLook, ctx_, man_, point_at_, seventh);
  const uint32_t side = man_ >= 11 && man_ < 22 ? 1 : 0;
  const uint32_t attack_byte = At<uint8_t>(Team(side) + kTeamAttackByte);
  const uint64_t own_at = Body(man_) + kBodyPosition;
  Ask<void>(pes_fn_140A4F210, base_ + kAttack, attack_byte);
  const float& attack = At<float>(base_ + kAttack);
  const uint64_t record = Ask<uint64_t>(pes_fn_141E5D4C0, second, 195);

  if (std::fabs(run::Signed(run::Circle(look().heading) - attack)) > run::kMostOffTheAttack) return false;
  const uint64_t ball_at = At<uint64_t>(ctx_ + kCtxKnows) + kKnowsBall;
  const Vec3& ball = At<Vec3>(ball_at);
  if (std::fabs(ball.z - Point().z) > run::kMostAsideOfTheBall) return false;

  if (!Of(pes_fn_14066F080) || !Of(pes_fn_1406697B0) || !OfPoint(pes_fn_140596470) || !Of(pes_fn_14066CC20) ||
      !Ask(pes_fn_140661550, ctx_, base_ + kLook, man_))
    return false;

  // His run's kind in the team's table; 29 to 31 are a class of their own that skips most of the list.
  const int place = man_ <= 21 ? int(man_) % kTeamSize : 0;
  const uint64_t own_team = Team(side);
  const uint32_t kind = At<uint32_t>(own_team + kTeamRunKind + 4 * place);
  const bool special = kind - 29u <= 2u;
  if (!special && !Ask(pes_fn_1406705D0, ctx_, man_, point_at_, base_ + kLook)) return false;
  if (!Of(pes_fn_14066AF40)) return false;
  if (At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(ctx_ + kCtxE0), 0)) == 3 &&
      !(run::kAsideWhenSet3 > std::fabs(At<float>(At<uint64_t>(ctx_ + kCtxKnows) + kKnowsBall + 8) - Point().z)))
    return false;

  // With nobody of theirs about the ball the run is `free`; else it may not be longer than the caller's reach.
  uint8_t free = Flag(3);
  if (free == 0) {
    const uint32_t opposite = side ^ 1;
    if (!Ask(pes_fn_140A4FEA0, ctx_, opposite, ball_at, look().unknown_8, 100.0f, 5.5f, 0.0f, 1))
      free = 1;
    else {
      const float reach = At<float>(reach_ + 4);
      if (look().distance_squared > reach * reach) return false;
    }
  }

  if (Ask(pes_fn_1405A0EC0, ctx_, point_at_)) return false;
  if (!OfPoint(pes_fn_14066F200) || !OfPoint(pes_fn_1406683A0) || !OfPoint(pes_fn_1406693E0) || !OfPoint(pes_fn_140667B90)) return false;
  if (!Ask(pes_fn_1406680E0, ctx_, man_, point_at_, uint8_t{special})) return false;
  if (special && !Of(pes_fn_14066CE40)) return false;

  const int phase = At<int32_t>(Team(side) + kTeamPhase);
  const bool his_676210 = Ask(pes_fn_140676210, ctx_, man_);
  const bool late = (Flag(5) != 0 && OfPoint(pes_fn_1406749C0)) || Flag(8) != 0;
  At<int32_t>(base_ + kSetOther) = 255;

  bool ask_further = true;
  if (phase == 2 && Ask(pes_fn_1406612B0, ctx_, man_) && !his_676210 && !Ask(pes_fn_140A63950, ctx_, side, 6, 255)) {
    const uint64_t team = Team(uint32_t(look().side));
    const uint64_t squad = Ask<uint64_t>(pes_fn_140A489D0, Main(), uint32_t(look().side));
    ask_further = Ask(pes_fn_140A64030, man_, 3, squad, team);
  }
  if (ask_further && !special && !Ask(pes_fn_1405A0A70, ctx_, man_) && Flag(4) == 0 && !late &&
      Ask<int32_t>(pes_fn_140A50250, ctx_, look().side, 1) <= 0 && Ask<int32_t>(pes_fn_140A50250, ctx_, look().side, 2) <= 0 &&
      !Ask(pes_fn_14066BDE0, ctx_, man_, point_at_, base_ + kLook, reach_, flags_))
    return false;

  Ask<uint64_t>(pes_fn_140A62180, ctx_, side, 3);  // dropped
  const float box_half_width = At<float>(Pitch() + kPitchBoxHalfWidth);
  if (std::fabs(Point().z) > box_half_width && OfPoint(pes_fn_1405A2590)) return false;

  // `near`: 0x1405A0D20 and 0x140A4C9A0 of him hold and the first of the look's last two numbers is not the larger.
  const bool near = Ask(pes_fn_1405A0D20, ctx_, man_) && Ask(pes_fn_140A4C9A0, ctx_, man_, -6.5f) &&
                    !(look().unknown_10 > look().distance_squared);
  if (!near && !Of(pes_fn_14066D100)) return false;
  if (!OfByte(pes_fn_140668620, Flag(0))) return false;

  if (std::fabs(ball.z) > box_half_width && Ask(pes_fn_140643A30, ctx_, side, man_)) {
    if (!run::PointBesideAWideBall(Point().z, ball.z, At<Vec3>(own_at).z, At<float>(Pitch() + kPitchWideLine))) return false;
    // A run that bends the other way from where the ball lies has to stay within 22 degrees of straight ahead.
    Ask<void>(pes_fn_140439E50, base_ + kBallBearing, own_at, ball_at);
    const float his = run::Signed(run::Circle(look().heading) - attack);
    const float balls = run::Signed(At<float>(base_ + kBallBearing) - attack);
    if ((0.0f > his) != (0.0f > balls) && Ask<float>(pes_fn_140481B00, base_ + kAttack, look().heading) > 22.0f) return false;
  }
  if (!Of(pes_fn_140593E30)) return false;

  if (!(special && Of(pes_fn_140660EA0)) && Flag(7) == 0) {
    if (!Ask(pes_fn_140660220, ctx_, base_ + kLook, man_, point_at_, Flag(0), free)) return false;
    if (!Ask(pes_fn_14065FF20, ctx_, base_ + kLook, man_, point_at_, Flag(0), free)) return false;
  }
  Ask(pes_fn_140660CC0, ctx_, base_ + kLook, man_, point_at_, Flag(0), free);  // dropped
  if (phase != 2 && !Of(pes_fn_140596010)) return false;
  if (!Of(pes_fn_14066A5A0) || !Of(pes_fn_14066A200)) return false;
  if (!special && !Ask(pes_fn_14066DAD0, ctx_, man_, point_at_, Flag(2), free)) return false;

  const float x = Point().x - At<Vec3>(own_at).x, z = Point().z - At<Vec3>(own_at).z;
  const float length = std::sqrt(z * z + x * x) + run::kLaneBeyondPoint;
  if (At<uint8_t>(Team(uint32_t(look().side)) + kTeamSetUp) != 0) {
    const uint32_t set_man = At<uint32_t>(Team(uint32_t(look().side)) + kTeamSetMan);
    if (set_man <= 21 && 10.0f > std::fabs(Point().z - At<float>(Team(uint32_t(look().side)) + kTeamSetZ)))
      At<uint32_t>(base_ + kSetOther) = Ask<uint32_t>(pes_fn_140A62850, ctx_, set_man);
  }
  const int in_the_lane = OpponentsInTheLane(own_at, length, At<uint32_t>(base_ + kSetOther));

  // One opponent in the lane is let pass with flags 6 or 7; else two checks may excuse them, and one alone has to be beaten to the run.
  if (in_the_lane != 0 && !((Flag(6) != 0 || Flag(7) != 0) && in_the_lane <= 1) &&
      !Ask(pes_fn_140675DE0, ctx_, man_, point_at_, base_ + kLook, flags_, uint8_t(in_the_lane)) &&
      !Ask(pes_fn_140676010, ctx_, man_, point_at_, base_ + kLook, flags_, uint8_t(in_the_lane))) {
    if (in_the_lane > 1 && Flag(9) == 0) return false;
    const uint32_t theirs = Ask<uint32_t>(pes_fn_140A62960, ctx_, side ^ 1);
    if (theirs > 21) return false;
    if (!Ask(pes_fn_140A53DA0, ctx_, theirs, own_at, look().heading, 38.0f, length, 0.0f)) return false;
  }

  if (!near) {
    if (Ask(pes_fn_140A53DF0, ctx_, point_at_, ball_at, attack, 60.0f, 7.0f, 0.0f) &&
        !Ask(pes_fn_140A53DF0, ctx_, own_at, ball_at, attack, 60.0f, 7.0f, 0.0f))
      return false;
    if (!OfFlags(pes_fn_14066D250)) return false;
  }
  if (Flag(7) == 0 && Flag(6) == 0 && (!Of(pes_fn_1406711D0) || !Of(pes_fn_140670E20))) return false;
  if (!OfPoint(pes_fn_140663750) || !OfByte(pes_fn_140663440, Flag(4))) return false;
  if (!near && (!OfPoint(pes_fn_140664200) || !PointFirst(pes_fn_140664320) || !PointFirst(pes_fn_140664CA0))) return false;
  if (!Of(pes_fn_140663970) || !Of(pes_fn_14066B980) || !Of(pes_fn_140667480) || !Of(pes_fn_140667310) || !Of(pes_fn_14066F450)) return false;
  if (!special) {
    if (!Ask(pes_fn_140662D60, ctx_, base_ + kLook, man_, point_at_, Flag(1), record, Flag(4), uint8_t{late})) return false;
    if (!Ask(pes_fn_140662A10, ctx_, base_ + kLook, man_, point_at_, Flag(1), free, Flag(4), uint8_t{late})) return false;
  }
  if (!OfPoint(pes_fn_140663E70)) return false;
  if (Flag(0) != 0 && !OfPoint(pes_fn_140676530)) return false;
  if (!special && !Of(pes_fn_14066F6E0)) return false;
  if (At<uint8_t>(record + 0xE8) != 0 && !special && Flag(8) == 0 && !OfFlags(pes_fn_140670230)) return false;
  if (!near) {
    if (!special && Flag(8) == 0 && !OfFlags(pes_fn_14066FD10)) return false;
    if (!Of(pes_fn_140667CB0)) return false;
  }

  if (!special) {
    if (!OfByte(pes_fn_140671440, Flag(0)) || !Of(pes_fn_140670CB0) || !Of(pes_fn_140670A10) || !Of(pes_fn_140670B80) ||
        !OfByte(pes_fn_140663C50, Flag(0)) || !OfByte(pes_fn_140668D00, Flag(0)) || !Ask(pes_fn_14066E900, ctx_, man_, point_at_, Flag(0)) ||
        !Of(pes_fn_14066A880) || !Ask(pes_fn_140669940, ctx_, base_ + kLook, man_, point_at_, Flag(1), Flag(4)) || !Of(pes_fn_14066CA20))
      return false;
  } else {
    if (!OfFlags(pes_fn_140661BE0)) return false;
    if (Flag(7) == 0 && !Of(pes_fn_1406622D0)) return false;
    if (!Of(pes_fn_140666B20)) return false;
  }
  if (!Of(pes_fn_14066C920)) return false;
  if (!special && phase != 2) {
    if (Flag(8) == 0 && Ask<int32_t>(pes_fn_140A50250, ctx_, side, 2) <= 0 && !Of(pes_fn_14066B6E0)) return false;
    if (!OfFlags(pes_fn_14066B590)) return false;
  }
  if (!Of(pes_fn_140666F20)) return false;
  if (!special && (!OfFlags(pes_fn_14066E130) || !OfFlags(pes_fn_1406665D0) || !Of(pes_fn_14066CD50))) return false;
  if (!Of(pes_fn_14066E470)) return false;
  if (!special) {
    if (!Of(pes_fn_1406679E0)) return false;
    // Nobody on the ball: a run well off the team's heading is only for a look with a small number at +0x10.
    if (Ask<uint32_t>(pes_fn_140A627E0, ctx_, 0) > 21) {
      const float heading_of_team = At<float>(Team(uint32_t(look().side)) + kTeamHeadingNow);
      const float off = std::fabs(Ask<float>(pes_fn_14043A0A0, heading_of_team, look().heading));
      if (!(65.0f > off) && !(9.0f > look().unknown_10)) return false;
    }
  }
  if (!Ask(pes_fn_140A72180, At<uint64_t>(ctx_ + kCtxKnows) + kKnows72180, look().heading_to)) return false;
  if (!special && (!Of(pes_fn_14066E5F0) || !Of(pes_fn_14066ED80) || !Of(pes_fn_14066B210) || !Of(pes_fn_1406676C0))) return false;
  if (!Of(pes_fn_14066C7F0) || !OfFlags(pes_fn_14066B070)) return false;

  // A point wide of the box: he has to be short of the box line by 5 m still.
  if (!(At<float>(Pitch() + kPitchBoxHalfWidth) > std::fabs(Point().z))) {
    const float box = At<float>(Pitch() + kPitchBoxLength);
    const uint64_t body = Body(man_);
    const float direction = float(At<int8_t>(Team(uint32_t(look().side)) + kTeamAttackByte));
    if (!(box - 5.0f > direction * At<float>(body + kBodyPosition))) return false;
  }
  if (!Of(pes_fn_14066A130)) return false;
  if (Ask(pes_fn_14068AC40, ctx_, man_, point_at_, uint8_t{1})) return false;
  if (!special) {
    if (!PointFirst(pes_fn_140666710)) return false;
  } else if (!Of(pes_fn_140669080))
    return false;
  if (Ask(pes_fn_1405A1310, ctx_, man_, point_at_, 0.0f)) return false;
  if (Ask(pes_fn_1405A3080, ctx_, man_, point_at_, uint8_t{1}, uint8_t{1})) return false;
  if (OfPoint(pes_fn_140674F00)) return false;
  if (Ask(pes_fn_1405A2190, ctx_, man_, look().heading)) return false;
  if (special && Flag(6) == 0) {
    if (Flag(7) == 0 && !Of(pes_fn_1406615E0)) return false;
    if (!Of(pes_fn_1406627C0)) return false;
  }
  if (!PointFirst(pes_fn_14066D720) || !PointFirst(pes_fn_14066D980)) return false;
  return NoPasserAgainstIt(side);
}

// (the choice, -, how far he may go (+4), a man, the point, the caller's switches, -): al
void MayRunThere(PesState& s) {
  const uint64_t entry = s.gpr[RSP], second = s.gpr[RDX];
  const float seventh = At<float>(entry + 0x38);
  RunPoint point(s);
  s.gpr[RSP] = entry - kDepth;
  const bool may = point.May(second, seventh);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may);
}

// (the choice, -, a man, the point): al
void WideBallAtTheEnd(PesState& s) {
  const uint64_t ctx = s.gpr[RCX], point_at = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  constexpr uint64_t kPitchGoalHalfWidth = 8, kPitchLine = 0x10;
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - 0x48;
  const Vec3& point = At<Vec3>(point_at);
  const float goal_half_width = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchGoalHalfWidth);
  bool may = true;
  if (goal_half_width <= std::fabs(point.z)) {
    const uint64_t knows = At<uint64_t>(ctx + kCtxKnows);
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(man >= 11 && man < 22));
    const float ahead = float(At<int8_t>(team + kTeamAttackByte)) * At<float>(knows + kKnowsBall);
    const float line = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine);
    const float ball_z = At<float>(knows + kKnowsBall + 8);
    // PES asks for his body only when the ball alone does not settle it.
    float own_z = 0;
    if (!(line - 6.0f > ahead) && !(goal_half_width > std::fabs(ball_z)))
      own_z = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kBodyPosition + 8);
    may = run::NotOutsideAWideBallAtTheEnd(point.z, own_z, ahead, ball_z, goal_half_width, line);
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(may);
}

}  // namespace

PES_REPLACE_ANSWERS(140670A10, WideBallAtTheEnd, 1)
PES_REPLACE_ANSWERS(140664EE0, MayRunThere, 1)
