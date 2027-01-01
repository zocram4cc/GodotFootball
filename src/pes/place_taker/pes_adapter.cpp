// Between PES's match and numbers.hpp: 0x14062D9A0, who takes an offered place.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(141E5D4C0) X(14062FF60) X(1406309A0) X(140A4F210) X(140A4F1E0) X(140A62780) X(140630880) X(140630D50) X(140630BA0) X(140630040) \
  X(14043A0A0) X(140630E60) X(140630780) X(140A92D40) X(140A4C720) X(140A4DB20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::place_taker;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x1C8;  // PES's own stack below the return address: eight pushes and 0x188
constexpr uint64_t kPlace = 0x55C, kMotionDoes = 0x5D0, kClipKind = 1;
constexpr uint64_t kCtxSettings = 0x8, kCtxSide = 0x10;
constexpr uint64_t kTeamWay = 0x254, kTeamStay = 0x87D0, kTeamStayRank = 0x87D4, kTeamLineFar = 0x8758, kTeamLineMen = 0x8768, kLineBytes = 20;
constexpr uint64_t kTeamRole = 0x4C00, kTeamSpot = 0x4B4C, kTeamUnknown4B48 = 0x4B48, kMatchPlays = 0x1748;
constexpr uint64_t kManNumber = 0x0, kManForward = 0x4, kManAcross = 0xC, kManLine = 0x10, kManNotA = 0x14, kManNotB = 0x18, kManPlaces = 0x1C,
                   kManSlots = 0x34, kManClosed = 0x37;
constexpr uint64_t kPickedList = 0x14, kPickedHolder = 0x28;
constexpr uint64_t kAnalysisDeepLine = 0x40, kGoalAreaHalfWidth = 0x14, kPitch = 0x2AA8;

class Taker {
 public:
  Taker(PesState& s, uint64_t picked, uint64_t ctx, uint64_t man, int32_t slot) : s_(s), picked_(picked), ctx_(ctx), man_(man), slot_(slot) {}

  uint32_t Who() {
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), At<uint32_t>(ctx_ + kCtxSide));
    match_ = At<uint64_t>(Main() + kMainMatch);
    const uint64_t settings = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(ctx_ + kCtxSettings), kPes.settings);
    const float man_across = At<float>(man_ + kManAcross);
    number_ = At<int32_t>(man_ + kManNumber);
    const float man_forward = At<float>(man_ + kManForward);
    const int8_t way = At<int8_t>(team_ + kTeamWay);
    line_ = At<int32_t>(man_ + kManLine);
    stay_ = At<int32_t>(team_ + number_ * 8 + kTeamStay);
    rank_ = At<uint8_t>(team_ + number_ * 8 + kTeamStayRank);
    men_ = At<uint8_t>(team_ + int64_t(stay_) * kLineBytes + kTeamLineMen);
    way_ = float(way);
    forward_ = man_forward * way_;
    across_ = man_across * way_;
    only_the_line_ = Ask<uint8_t>(pes_fn_14062FF60, ctx_, man_, slot_) != 0;
    at_ = man_ + kManPlaces + int64_t(slot_) * 12;
    may_cross_ = Ask<uint8_t>(pes_fn_1406309A0, ctx_, man_, settings) != 0;
    uint64_t unused = 0;
    Ask(pes_fn_140A4F210, AddressOf(unused), uint8_t(way));
    ball_ = At<uint64_t>(At<uint64_t>(ctx_) + kTeamsAnalysis) + kAnalysisBall;
    ball_of_two_ = Ask<int32_t>(pes_fn_140A4F1E0, ball_, uint8_t(way)) == 2;
    Ask(pes_fn_140A62780, AddressOf(aim_), At<uint64_t>(ctx_), At<uint32_t>(ctx_ + kCtxSide));

    for (int32_t nth = 0; nth < 11; ++nth) {
      const uint32_t him = At<uint32_t>(ctx_ + kCtxSide) * 11 + uint32_t(nth);
      if (him >= kPlayers || At<uint8_t>(match_ + him + kMatchPlays) == 0) continue;
      if (MayTake(nth, him)) Score(nth, him);
    }
    return chosen_;
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  int32_t StayOf(int32_t nth) const { return At<int32_t>(team_ + kTeamStay + nth * 8); }
  bool HadIt(int32_t nth) const { return At<int32_t>(picked_ + int64_t(slot_) * 4 + kPickedHolder) == nth; }

  bool MayTake(int32_t nth, uint32_t him) {
    if (Ask<bool>(pes_fn_140A63950, At<uint64_t>(ctx_), At<uint32_t>(ctx_ + kCtxSide), kPes.instruction, him)) return false;
    if (!HadIt(nth) && At<uint8_t>(man_ + kManClosed) != 0) return false;
    if (!((At<uint8_t>(man_ + kManSlots) >> (slot_ & 31)) & 1) && !Ask<bool>(pes_fn_140630880, ctx_, man_, him, slot_)) return false;
    const int32_t stay = StayOf(nth);
    if (stay == stay_) {  // not past the end of his own line
      if (rank_ == 0 && slot_ == 0) return false;
      if (int(rank_) == int(men_) - 1 && slot_ == 1) return false;
    }
    if (only_the_line_ && stay != line_) return false;
    if (stay == kPes.held_line) return false;
    if (Ask<bool>(pes_fn_140630D50, ctx_, man_, him, slot_)) return false;
    if (At<int32_t>(man_ + kManNotA) == nth || At<int32_t>(man_ + kManNotB) == nth) return false;
    if (int64_t(nth) == int64_t(number_)) return false;
    if (At<int32_t>(team_ + kTeamRole + nth * 4) == 0) return false;  // the keeper
    if (Ask<bool>(pes_fn_140630BA0, ctx_, man_, picked_ + kPickedList, him, slot_)) return false;
    if (Ask<bool>(pes_fn_140630040, ctx_, man_, slot_, him)) {
      const float room = At<int32_t>(Motion(him) + kMotionDoes) == kPes.motion ? kPes.past_line_in_motion : kPes.past_line;
      const float line = At<float>(team_ + int64_t(stay) * kLineBytes + kTeamLineFar);
      const float x = At<float>(at_);
      if (x > line && std::abs(x - line) > room) return false;
    }
    return true;
  }

  void Score(int32_t nth, uint32_t him) {
    const int32_t stay = StayOf(nth);
    const Vec3 pos = At<Vec3>(Motion(him) + kPlace);
    const float way = float(At<int8_t>(team_ + kTeamWay));
    const Vec3& his_spot = At<Vec3>(team_ + kTeamSpot + nth * 12);
    alignas(16) Vec3 spot{his_spot.x * way, his_spot.y * way, his_spot.z * way};
    const float x = pos.x * way, z = pos.z * way;
    const Vec3& place = At<Vec3>(at_);

    if (stay == line_ && (0 > place.z - across_) != (0 > spot.z - across_)) {
      if (!may_cross_) return;
      const Vec3& other = At<Vec3>(man_ + kManPlaces + (slot_ == 0 ? 12 : 0));
      const float dz = z - place.z, dx = x - place.x, oz = z - other.z, ox = x - other.x;
      if (dz * dz + dx * dx > oz * oz + ox * ox) return;
    }
    float most_off = HadIt(nth) ? kPes.facing_of_the_holder : 0.0f;
    const float dx = place.x - x, dz = place.z - z;
    float score = std::sqrt(dx * dx + dz * dz);
    if (stay == 0 && line_ == 1) {
      float bearing = 0;
      const uint64_t out = Ask<uint64_t>(pes_fn_140439E50, AddressOf(bearing), AddressOf(spot), at_);
      const float off = Ask<float>(pes_fn_14043A0A0, At<float>(out), kPes.facing);
      most_off += kPes.facing;
      if (std::abs(off) > most_off) return;
    }
    if (Ask<bool>(pes_fn_140630E60, ctx_, man_, slot_, him, picked_ + kPickedList)) return;
    if (At<uint32_t>(team_ + kTeamUnknown4B48) == him && At<float>(ball_) > way_ * kPes.spot_ball_margin + spot.x) return;
    if (HadIt(nth)) score += kPes.holder_bonus;
    if (forward_ > x) score += kPes.ahead_bonus;
    if (Ask<bool>(pes_fn_140630780, ctx_, man_, slot_, him, picked_ + kPickedList)) score += kPes.other_penalty;
    const int32_t kind = At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), him) + kClipKind);
    if (!(uint32_t(kind - 2) <= 1 || kind == 13)) score += kPes.busy_penalty;
    if (ball_of_two_ && line_ == 0 && IsTurnedAway(him)) score += kPes.turned_penalty;

    if (!(best_ > score)) return;
    const float sz = spot.z - At<Vec3>(at_).z, sx = spot.x - At<Vec3>(at_).x;
    const float spot_away = std::sqrt(sz * sz + sx * sx);
    if (kPes.clearly_better > std::abs(best_ - score) && spot_away > best_spot_ && std::abs(spot_away - best_spot_) > kPes.spot_slack) return;
    chosen_ = uint32_t(nth);
    best_ = score;
    best_spot_ = spot_away;
  }

  // Standing off the ball, his way to the team's aim is turned from his way to the ball.
  bool IsTurnedAway(uint32_t him) {
    const uint64_t my = Motion(him);
    const float to_ball = Ask<float>(pes_fn_140439EF0, ball_, my + kPlace);
    const Vec3& at = At<Vec3>(my + kPlace);
    const Vec3& ball = At<Vec3>(ball_);
    const float z = at.z - ball.z, x = at.x - ball.x, away = z * z + x * x;
    float to_aim = 0;
    if (aim_.z != at.z || aim_.x != at.x) {
      to_aim = Ask<float>(pes_fn_140A92D40, aim_.x - at.x, aim_.z - at.z);
      if (0 > to_aim) to_aim += 6.2831855f;
      to_aim *= 57.295776f;
    }
    if (!(away > kPes.turned_near_squared)) return false;
    return std::abs(Ask<float>(pes_fn_14043A0A0, to_aim, to_ball)) > kPes.turned_from;
  }

  PesState& s_;
  const uint64_t picked_, ctx_, man_;
  const int32_t slot_;
  uint64_t team_ = 0, match_ = 0, at_ = 0, ball_ = 0;
  int32_t number_ = 0, line_ = 0, stay_ = 0;
  uint8_t rank_ = 0, men_ = 0;
  float way_ = 0, forward_ = 0, across_ = 0;
  bool only_the_line_ = false, may_cross_ = false, ball_of_two_ = false;
  alignas(16) Vec3 aim_{};
  uint8_t aim_rest_[0x20] = {};  // PES's record is longer than the three floats read of it
  uint32_t chosen_ = 255;
  float best_ = kPes.worst, best_spot_ = kPes.worst;
};

// 0x140630E60: a man who does not stay back is not to take a place far up that his own spot does not point him to.
bool IsPlaceOutOfHisWay(PesState& s, uint64_t ctx, uint64_t man, int32_t slot, uint32_t him, uint64_t picked_list) {
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(ctx + kCtxSide));
  const uint32_t nth = him < kPlayers ? him % 11 : 0;
  if (At<int32_t>(team + kTeamStay + nth * 8) != 0) return false;
  const bool had = At<uint32_t>(picked_list + int64_t(slot) * 4 + (kPickedHolder - kPickedList)) == nth;
  const float extra = had ? kPes.holder_room : 0.0f, less = had ? kPes.holder_angle : 0.0f;
  const uint8_t way = At<uint8_t>(team + kTeamWay);
  const uint64_t pos = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), him) + kPlace;
  const Vec3& offered = At<Vec3>(man + kManPlaces + int64_t(slot) * 12);
  const float sign = float(int8_t(way));
  alignas(16) Vec3 place{offered.x * sign, offered.y * sign, offered.z * sign};
  const Vec3& at = At<Vec3>(pos);
  const float x = at.x - place.x, z = at.z - place.z;
  const float near = extra + kPes.too_near;
  if (near * near > z * z + x * x) return false;
  if (CallFromPesFrame<int32_t>(s, pes_fn_140A4F1E0, AddressOf(place), way) == 2) return false;

  const float past = extra + kPes.past_deep_line;
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(ctx) + kTeamsAnalysis);
  const float line = At<float>(analysis + int64_t(At<int32_t>(ctx + kCtxSide)) * kLineBytes + kAnalysisDeepLine);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, line, at.x, way, past)) return false;

  float ahead = 0;
  CallFromPesFrame(s, pes_fn_140A4DB20, AddressOf(ahead), way);
  const Vec3& spot = At<Vec3>(team + nth * 12 + kTeamSpot);
  float bearing = CallFromPesFrame<float>(s, pes_fn_140439EF0, pos, team + nth * 12 + kTeamSpot);
  if (!(0 <= bearing)) bearing += 360.0f;
  else if (!(bearing < 360.0f)) bearing -= 360.0f;
  float off = bearing - ahead;
  if (!(std::abs(off) <= 180.0f)) off -= (0 <= off ? 1.0f : -1.0f) * 360.0f;
  if (std::abs(off) > kPes.spot_angle - less) return false;

  if (past > std::abs(spot.x - at.x)) return false;
  if (extra + kPes.across_from_place > std::abs(at.z - place.z)) return false;
  const float from_place = extra + kPes.spot_from_place, dx = spot.x - place.x, dz = spot.z - place.z;
  return !(from_place * from_place > dz * dz + dx * dx);
}

void AskPlaceOutOfHisWay(PesState& s) {
  constexpr uint64_t kFrameOfIt = 0x98;  // five pushes and 0x70
  const uint64_t ctx = s.gpr[1], man = s.gpr[2], stack = s.gpr[4];
  const int32_t slot = int32_t(s.gpr[8]);
  const uint32_t him = uint32_t(s.gpr[9]);
  const uint64_t list = At<uint64_t>(stack + 0x28);
  s.gpr[4] = stack - kFrameOfIt;
  const bool out = IsPlaceOutOfHisWay(s, ctx, man, slot, him, list);
  s.gpr[4] = stack;
  s.gpr[0] = out;
}

// 0x140630880: may a man of another line take a wide place that the man does not open to him: for the first place from one side of it,
// for the second from the other.
bool MayComeAcross(PesState& s, uint64_t ctx, uint64_t man, uint32_t him, int32_t slot) {
  // A place that is not a number goes on (PES's jbe at 0x1406308D2).
  if (std::abs(At<float>(man + kManAcross)) > At<float>(At<uint64_t>(Main() + kPitch) + kGoalAreaHalfWidth) + kPes.wider_than_goal_area) return false;
  const uint32_t nth = him < kPlayers ? him % 11 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(ctx + kCtxSide));
  if (At<int32_t>(team + kTeamStay + nth * 8) == At<int32_t>(man + kManLine)) return false;
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), him);
  const float way = float(At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(ctx + kCtxSide)) + kTeamWay));
  const float place = way * At<float>(man + kManAcross), his = way * At<float>(motion + kPlace + 8);
  return slot != 0 ? !(place > his) : !(his >= place);  // PES's jb at 0x14063095A: yes for a number that is not one
}

void AskMayComeAcross(PesState& s) {
  constexpr uint64_t kFrameOfIt = 0x28;  // one push and 0x20
  const uint64_t ctx = s.gpr[1], man = s.gpr[2], stack = s.gpr[4];
  const uint32_t him = uint32_t(s.gpr[8]);
  const int32_t slot = int32_t(s.gpr[9]);
  s.gpr[4] = stack - kFrameOfIt;
  const bool may = MayComeAcross(s, ctx, man, him, slot);
  s.gpr[4] = stack;
  s.gpr[0] = may;
}

// (what is picked, the thought, the man of a line, which of his two places)
void TakeAPlace(PesState& s) {
  const uint64_t picked = s.gpr[1], ctx = s.gpr[2], man = s.gpr[8], stack = s.gpr[4];
  const int32_t slot = int32_t(s.gpr[9]);
  s.gpr[4] = stack - kFrame;
  const uint32_t who = Taker(s, picked, ctx, man, slot).Who();
  s.gpr[4] = stack;
  s.gpr[0] = who;
}

}  // namespace

PES_REPLACE_ANSWERS(14062D9A0, TakeAPlace, 4, {s.gpr[4] + 8, 0x20, true})
PES_REPLACE_ANSWERS(140630E60, AskPlaceOutOfHisWay, 1, {s.gpr[4] + 8, 0x20, true})
PES_REPLACE_ANSWERS(140630880, AskMayComeAcross, 1, {s.gpr[4] + 8, 0x20, true})
