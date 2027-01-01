// Between PES's match and the reach tests of the defenders (asked by defender_tackle).
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(140A48A10) X(140A48A30) X(140A489F0) X(140A48910) X(140A714A0) X(140A4EE40) X(140A4DD60) X(140A62FE0) X(140A3E190)          \
  X(140A60300) X(140A50E00) X(140A6E5E0) X(140A57720) X(140439F50) X(140481B00) X(140A6E3C0) X(140A58320) X(140439EF0)          \
  X(14043A0A0) X(141E532D0) X(140458740) X(1404583B0) X(140A6C6D0) X(14043C430) X(140A92C80) X(140A8F7C0) X(140439FE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;
using pes::defender_reach::kPes;
using pes::defender_reach::kPlaceElse;
using pes::defender_reach::kPlaceWhenFour;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0;
constexpr uint64_t kVelocity = 0x574;  // metres a frame
constexpr uint64_t kAnalysisRanks = 0xB2, kAnalysisDirections = 0x23F7C, kAnalysisManAngles = 0x247D4;

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

uint64_t Main() { return At<uint64_t>(kMatchMain); }

float Wrapped(float degrees) {
  if (0.0f <= degrees) {
    if (!(degrees < 360.0f)) degrees += -360.0f;
  } else {
    degrees += 360.0f;
  }
  return degrees;
}

// Whether `man`, sliding for the loose or carried ball to `point`, gets it without a team-mate or the carrier being there first.
bool SlideGetsThere(PesState& s, uint64_t self, uint64_t point, int32_t daring) {
  const uint32_t man_at_entry = At<uint32_t>(self + 4);
  const uint32_t side = int32_t(man_at_entry) >= 11 && int32_t(man_at_entry) < 22;
  const uint64_t teams = At<uint64_t>(self + 0x38);
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis), events = At<uint64_t>(teams + kTeamsEvents);
  const auto man = [&] { return At<uint32_t>(self + 4); };
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t player = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man());
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man());
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const int64_t mine = int32_t(man());
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const uint64_t records = CallFromPesFrame<uint64_t>(s, pes_fn_140A714A0, analysis, uint32_t(forward));
  float squared = 0.0f;
  if (uint32_t(mine) <= 21) {
    const uint64_t first = mine >= 0 && !(int32_t(mine) < 11) ? 11 : 0;
    squared = At<float>(records + (At<uint8_t>(records + mine + kAnalysisRanks) + first) * 8 + 4);
  }
  if (!(kPes.own_near_m < std::sqrt(squared))) return false;

  const uint32_t mate = CallFromPesFrame<uint32_t>(s, pes_fn_140A4EE40, teams, side, point, 0);
  if (mate <= 21 && kPes.team_mate_soonest_s >= CallFromPesFrame<float>(s, pes_fn_140A4DD60, teams, mate, point)) return false;
  uint64_t key = CallFromPesFrame<uint64_t>(s, pes_fn_140A62FE0, teams, man());
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
  if (CallFromPesFrame<bool>(s, pes_fn_140A60300, event + 4, AddressOf(key))) return false;
  if (At<float>(point + 4) > kPes.ball_height_m) return false;
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A50E00, teams, man());
  if (carrier > 21) return false;
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), carrier);
  const uint64_t his_player = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), carrier);
  const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
  const float his_time = CallFromPesFrame<float>(s, pes_fn_140A4DD60, teams, carrier, point);

  if (daring < 2) {
    if (float(int8_t(forward)) * At<float>(point) > 0.0f) return false;
    if (kPes.carrier_soonest_s >= his_time) return false;
    if (daring < 1 && CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, int32_t(At<int8_t>(move + 1)))) return false;
  }
  const float bold = float(daring);
  float part = 0.0f;
  if (!(0.0f >= bold)) part = !(bold >= kPes.daring_full) ? bold / kPes.daring_full : 1.0f;
  const uint64_t speed = CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball);
  const float kmh = std::sqrt(At<float>(speed) * At<float>(speed) + At<float>(speed + 8) * At<float>(speed + 8)) * kPes.kmh_per_ms;
  if (!(kPes.ball_fast_kmh <= kmh)) {
    part *= kPes.carrier_part;
    part += kPes.carrier_base_s;
    if (his_time > part) return false;
  }
  const float way = CallFromPesFrame<float>(s, pes_fn_140439F50, analysis, carrier);
  if (CallFromPesFrame<float>(s, pes_fn_140481B00, him + kMotionFacing, way) > kPes.carrier_turned_deg) return false;
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E3C0, move)) return false;
  if (At<int8_t>(move + 1) == kPes.move_kind_never) return false;

  const auto place = [&](uint64_t record) {
    return CallFromPesFrame<uint32_t>(s, pes_fn_140A58320, record) == 4 ? kPlaceWhenFour : kPlaceElse;
  };
  Vec3 my_feet = At<const Vec3>(player + place(player));
  Vec3 his_feet = At<const Vec3>(his_player + place(his_player));
  const float mine_s = CallFromPesFrame<float>(s, pes_fn_140A4DD60, teams, man(), AddressOf(my_feet));
  const float his_s = CallFromPesFrame<float>(s, pes_fn_140A4DD60, teams, carrier, AddressOf(his_feet));
  if (std::fabs(mine_s - his_s) > bold * kPes.times_apart_per_daring + kPes.times_apart_s) return false;
  if (daring < 3) {
    const float to_point = CallFromPesFrame<float>(s, pes_fn_140439EF0, him + kMotionPosition, point);
    const float to_me = CallFromPesFrame<float>(s, pes_fn_140439EF0, him + kMotionPosition, me + kMotionPosition);
    if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_point, to_me)) > kPes.reach_deg) return false;
  }
  return true;
}
// (self, point, daring)
void AskSlideGetsThere(PesState& s) {
  constexpr uint64_t kBelow = 0xD8;  // seven registers and 0xA0 bytes
  const uint64_t self = s.gpr[RCX], point = s.gpr[RDX];
  const int32_t daring = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const bool gets = SlideGetsThere(s, self, point, daring);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = gets;
}

// Whether a slide catches the carrier from behind: both running straight, facing alike, and near enough to where he is going.
bool SlideCatches(PesState& s, uint64_t teams, int32_t man, bool longer) {
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A50E00, teams, man);
  if (carrier > 21) return false;
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const float between = At<float>(analysis + uint64_t(int64_t(carrier) * 22 + man) * 4 + kAnalysisDirections);
  if (!(CallFromPesFrame<float>(s, pes_fn_140481B00, him + kMotionFacing, between) > kPes.his_back_deg)) return false;

  const auto limit = [&] { return kPes.limit_handed / CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto turns = [&](uint64_t body) {
    const float heads = CallFromPesFrame<float>(s, pes_fn_140458740, body, limit());
    return !(kPes.runs_straight_deg > CallFromPesFrame<float>(s, pes_fn_140481B00, body + kMotionFacing, heads));
  };
  if (turns(him)) return false;

  float back = Wrapped(Wrapped(At<float>(analysis + uint64_t(carrier) * 4 + kAnalysisManAngles) + 180.0f)) - At<float>(him + kMotionFacing);
  if (std::fabs(back) > 180.0f) back -= (0.0f <= back ? 1.0f : -1.0f) * 360.0f;
  if (!(kPes.runs_straight_deg > std::fabs(back))) {
    // PES answers no both when it is 10 or more and when it is not a number.
    return false;
  }
  if (!(kPes.faces_alike_deg > CallFromPesFrame<float>(s, pes_fn_1404583B0, him + kMotionFacing, me + kMotionFacing))) return false;
  if (turns(me)) return false;

  float room[4];
  const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, me, AddressOf(room), limit());
  const float speed = std::sqrt(At<float>(v) * At<float>(v) + At<float>(v + 4) * At<float>(v + 4) + At<float>(v + 8) * At<float>(v + 8));
  const float low = CallFromPesFrame<float>(s, pes_fn_14043C430, kPes.speed_low);
  const float high = CallFromPesFrame<float>(s, pes_fn_14043C430, kPes.speed_high);
  float fast = 0.0f;
  if (!(high >= speed)) fast = !(speed >= low) ? (speed - high) / (low - high) : 1.0f;
  CallFromPesFrame(s, pes_fn_140A92C80, fast * kPes.angle_span_deg + kPes.angle_base_deg, 1.0f);  // PES does not use the answer

  Vec3 there = At<const Vec3>(him + kMotionPosition);
  float way = CallFromPesFrame<float>(s, pes_fn_140439F50, analysis, carrier);
  way = Wrapped(way);
  CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(there), AddressOf(way), kPes.ahead_m);
  const float dz = there.z - At<float>(me + kMotionPosition + 8), dx = there.x - At<float>(me + kMotionPosition);
  const float distance = std::sqrt(dz * dz + dx * dx);
  const float aside = CallFromPesFrame<float>(s, pes_fn_140439FE0, analysis, carrier, man);
  const float turned = CallFromPesFrame<float>(s, pes_fn_140481B00, him + kMotionFacing, aside);
  float part = 1.0f;
  if (!(kPes.side_from_deg >= turned)) {
    if (!(turned >= kPes.side_to_deg)) part = (turned - kPes.side_from_deg) / kPes.side_span_deg;
  } else {
    part = 0.0f;
  }
  if (0.0f >= part) return false;
  const float by_side = part * kPes.reach_by_side_m;
  float reach = by_side + kPes.reach_base_m;
  if (longer) reach += by_side + kPes.reach_by_side_m;
  reach += kPes.reach_added_m;
  return !(distance > reach);
}
// (teams, man, longer, unused by PES's result)
void AskSlideCatches(PesState& s) {
  constexpr uint64_t kBelow = 0xC8;  // five registers and 0xA0 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const bool longer = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] -= kBelow;
  const bool catches = SlideCatches(s, teams, man, longer);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = catches;
}

}  // namespace

PES_REPLACE_ANSWERS(140973000, AskSlideGetsThere, 1)
PES_REPLACE_ANSWERS(14096F9A0, AskSlideCatches, 1)
