// Where the man on the ball means to dribble: a place and a bearing, one rule for each of eight ways.
#include <cmath>
#include <cstdint>

#include "../bearings/bearings.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "../translated/pes_dispatch.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_14211C610(PesState& s);
void pes_fn_14211CA80(PesState& s);
void pes_fn_14211C380(PesState& s);
void pes_fn_140698930(PesState& s);
void pes_fn_14063C910(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2 };
constexpr uint32_t kLastPlayer = 21;

struct Place {
  float along, up, across;
};
struct Himself {  // as the thoughts see him
  int32_t man;
  uint32_t unknown_04;
  int32_t side;
  uint8_t unknown_0c[8];
  float way;  // 1 or -1
  Place at;
};
static_assert(offsetof(Himself, at) == 0x18);
struct Pitch {
  float half_length, half_width, unknown_08, unknown_0c, box_along, box_across;  // INF, the last two
};
struct Aim {
  Place target{}, one{}, other{}, kept_target{};  // the two places his bearing is taken from (0x14211C380)
  float lean = 0;                                 // how much he leans to one of them
};
uint64_t AddressOf(const auto& x) { return uint64_t(reinterpret_cast<uintptr_t>(&x)); }

// The ways. Names INF, from where each leads.
enum Way { kToHisPoint = 1, kAlongTheWing = 2, kToTheSideLine = 3, kInside = 4, kToOneMan = 5, kToAnother = 6, kToHisPointToo = 7, kToHisMate = 8 };

class Dribble {
 public:
  Dribble(PesState& s, uint64_t dribble, uint64_t knows)
      : s_(s), dribble_(dribble), knows_(knows), him_(At<Himself>(At<uint64_t>(knows + 8))), pitch_(At<Pitch>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainField))) {}

  void Decide() {
    constexpr float kShortOfTheGoalLine_m = 2;
    constexpr uint64_t kTarget = 0xB4, kBearing = 0xC0, kWay = 0xC4;
    const Place at = him_.at;
    Place point{};
    CallFromPesFrame(s_, pes_fn_14211C610, AddressOf(point), knows_, AddressOf(at), 0);
    goal_ = {(pitch_.half_length - kShortOfTheGoalLine_m) * him_.way, 0.0f, 0.0f};
    Aim aim = For(At<int32_t>(dribble_ + kWay), point);
    float bearing = 0;
    CallFromPesFrame(s_, pes_fn_14211C380, AddressOf(bearing), At<uint64_t>(knows_), AddressOf(him_), AddressOf(him_.at), AddressOf(aim.one), AddressOf(aim.other),
                     AddressOf(aim.kept_target), aim.lean, uint8_t{0});
    bearing = 0.0f > bearing ? bearing + 360.0f : bearing >= 360.0f ? bearing - 360.0f : bearing;
    if (!std::isfinite(bearing)) bearing = pes::bearings::Bearing(him_.at.along, him_.at.across, goal_.along, goal_.across);
    At<float>(dribble_ + kBearing) = bearing;
    At<Place>(dribble_ + kTarget) = aim.target;
  }

 private:
  Aim For(int way, const Place& point) {
    switch (way) {
      case kToHisPoint:
      case kToHisPointToo: return {point, {0.0f, 0.0f, him_.at.across}, {point.along, 0.0f, him_.at.across}, point, 0.0f};
      case kAlongTheWing: return AlongTheWing();
      case kToTheSideLine: return ToTheSideLine();
      case kInside: return Inside();
      case kToOneMan:
      case kToAnother: return ToAMan(way);
      case kToHisMate: return ToHisMate();
      default: return {goal_};
    }
  }
  Place AThirdShort() const { return {goal_.along - pitch_.half_length / 3.0f * him_.way, 0.0f, him_.at.across}; }

  // Straight on; the wider he is, from the box outwards, the more he leans in.
  Aim AlongTheWing() const {
    const float wide = std::fabs(him_.at.across);
    const float share = wide <= pitch_.box_across ? 0.0f : wide >= pitch_.half_width ? 1.0f : (wide - pitch_.box_across) / (pitch_.half_width - pitch_.box_across);
    return {goal_, AThirdShort(), {goal_.along, 0.0f, him_.at.across}, goal_, share + share + 0.0f};
  }
  Aim ToTheSideLine() const {
    constexpr float kAhead_m = 20, kFirstPart = 0.1f, kLean = 2;
    const float here = him_.at.along, ahead = him_.way * kAhead_m + here;
    const Place target{ahead, 0.0f, 0.0f};
    return {target, {here, 0.0f, (0.0f > him_.at.across ? -1.0f : 1.0f) * pitch_.half_width}, {(ahead - here) * kFirstPart + here, 0.0f, 0.0f}, target, kLean};
  }
  Aim Inside() const {
    constexpr int kOnePlan = 5;  // OPEN which plan this is
    constexpr float kLean = 0.3f, kLeanOfThePlan = 2;
    const float between = ((pitch_.half_length - pitch_.box_along) * 0.5f + pitch_.box_along) * him_.way;
    const bool is_the_plan = At<int32_t>(dribble_ + kPlan) == kOnePlan && At<uint8_t>(dribble_ + 0x58) == 0;
    return {goal_, AThirdShort(), {between, 0.0f, him_.at.across}, goal_, is_the_plan ? kLeanOfThePlan : kLean};
  }
  // Towards one of two men the scene names; the bearing leans to a side line, by the way he attacks.
  Aim ToAMan(int way) {
    constexpr uint64_t kOne = 632, kAnother = 660;
    constexpr float kLean = 0.5f;
    const uint64_t scene = At<uint64_t>(knows_ + 0x18);
    Place target{};
    CallFromPesFrame(s_, pes_fn_14063C910, CallFromPesFrame<uint64_t>(s_, pes_fn_140698930, scene + (way == kToOneMan ? kOne : kAnother)), AddressOf(target));
    const float side = way == kToOneMan ? (0.0f > him_.way ? -1.0f : 1.0f) : (0.0f > -him_.way ? -1.0f : 1.0f);
    return {target, {him_.at.along, 0.0f, side * pitch_.half_width}, {him_.at.along, 0.0f, target.across}, target, kLean};
  }
  Aim ToHisMate() {
    constexpr uint64_t kWhichMan = 0x38, kMotionPosition = 0x55C;
    const uint64_t plan = CallFromPesFrame<uint64_t>(s_, pes_fn_14211CA80, dribble_, At<uint32_t>(dribble_ + kPlan));
    const uint32_t man = plan ? CallFromPesFrame<uint32_t>(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(plan) + kWhichMan)).fn, plan) : kLastPlayer + 1;
    const Place target = man > kLastPlayer ? goal_ : At<Place>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man) + kMotionPosition);
    return {target, him_.at, {target.along, 0.0f, him_.at.across}, target, 0.0f};
  }

  static constexpr uint64_t kPlan = 0xA0;
  PesState& s_;
  uint64_t dribble_, knows_;
  const Himself& him_;
  const Pitch& pitch_;
  Place goal_{};
};

// (his dribble, what he knows)
void DribbleTarget(PesState& s) { Dribble(s, s.gpr[RCX], s.gpr[RDX]).Decide(); }
void ForgetDribble(PesState& s) {
  const uint64_t d = s.gpr[RCX];
  constexpr int kNobody = 255, kNone = 2;
  for (const uint64_t at : {0xA0, 0xA8, 0xB0, 0xB8}) At<uint64_t>(d + at) = 0;
  for (const uint64_t at : {0xC4, 0xC8, 0x08, 0x3C}) At<int32_t>(d + at) = kNone;
  for (const uint64_t at : {0x4C, 0x68, 0x78, 0x98}) At<int32_t>(d + at) = kNobody;
  At<uint16_t>(d + 0x48) = 0;
  At<uint8_t>(d + 0x58) = 0;
  At<uint64_t>(d + 0xCC) = kNobody;
  At<uint16_t>(d + 0xD8) = 0;
  At<int32_t>(d + 0xD4) = At<int32_t>(d + 0xDC) = 0;
}
// -1 for who attacks upwards, else 1.
void AgainstHisWay(PesState& s) {
  const float way = At<Himself>(s.gpr[RCX]).way;
  s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, 0.0f > -way ? -1.0f : 1.0f);
}
void KeptBearing(PesState& s) {
  At<float>(s.gpr[RCX]) = At<float>(At<uint64_t>(s.gpr[RDX] + 0x38) + 0xC0);
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE(14211E650, DribbleTarget, {s.gpr[RCX] + 0xB4, 16})
PES_REPLACE(14211BF60, ForgetDribble, {s.gpr[RCX], 0xE0})
PES_REPLACE_ANSWERS(14211CA50, AgainstHisWay, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(142124FB0, KeptBearing, 8, {s.gpr[RCX], 4})
